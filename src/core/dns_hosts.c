/*
 * BootScope - DNS y editor del archivo HOSTS
 *
 * DNS se modifica por interfaz con SetInterfaceDnsSettings (IPv4 e IPv6).
 * La configuración anterior, incluidos los DNS de perfil Wi-Fi cuando están
 * definidos, se anota en el respaldo habitual del motor.
 *
 * HOSTS se copia byte a byte junto al ejecutable antes de abrir Notepad.
 *
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>
#include <shellapi.h>
#include <objbase.h>

#include "dns_hosts.h"
#include "../sys/util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DNS_SETTING_IPV6             0x0001ULL
#define DNS_SETTING_NAMESERVER       0x0002ULL
#define DNS_SETTING_PROFILE_NAMESERVER 0x0200ULL

/* La estructura v1 de netioapi.h no está en todas las versiones de MinGW. */
typedef struct {
    ULONG   Version;
    ULONG64 Flags;
    PWSTR   Domain;
    PWSTR   NameServer;
    PWSTR   SearchList;
    ULONG   RegistrationEnabled;
    ULONG   RegisterAdapterName;
    ULONG   EnableLLMNR;
    ULONG   QueryAdapterName;
    PWSTR   ProfileNameServer;
} bs_dns_interface_settings;

typedef NETIO_STATUS (WINAPI *bs_set_dns_fn)(
    GUID interface_guid, const bs_dns_interface_settings *settings);

typedef struct {
    const char *id;
    const char *label;
    const wchar_t *v4;
    const wchar_t *v6;
} dns_provider;

static const dns_provider PROVIDERS[] = {
    { "cloudflare", "Cloudflare",
      L"1.1.1.1,1.0.0.1", L"2606:4700:4700::1111,2606:4700:4700::1001" },
    { "google", "Google",
      L"8.8.8.8,8.8.4.4", L"2001:4860:4860::8888,2001:4860:4860::8844" },
    { "quad9", "Quad9",
      L"9.9.9.9,149.112.112.112", L"2620:fe::fe,2620:fe::9" },
    { "auto", "Automático (sin DNS estático)", L"", L"" }
};

static int eq_ci(const char *a, const char *b)
{
    while (*a && *b) {
        char x = *a++, y = *b++;
        if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
        if (x != y) return 0;
    }
    return *a == 0 && *b == 0;
}

static bs_set_dns_fn dns_setter(void)
{
    HMODULE mod = GetModuleHandleW(L"iphlpapi.dll");
    if (!mod) mod = LoadLibraryW(L"iphlpapi.dll");
    if (!mod) return NULL;
    return (bs_set_dns_fn)(void *)GetProcAddress(mod, "SetInterfaceDnsSettings");
}

static const dns_provider *provider_find(const char *id)
{
    for (size_t i = 0; i < sizeof(PROVIDERS) / sizeof(PROVIDERS[0]); i++)
        if (eq_ci(id, PROVIDERS[i].id)) return &PROVIDERS[i];
    return NULL;
}

int dns_target_guid(const char *target, char *guid, size_t guidsz,
                    char *provider, size_t providersz)
{
    char copy[400], *p, *q;
    if (!target || !guid || !provider || !guidsz || !providersz ||
        strlen(target) >= sizeof(copy))
        return 0;
    snprintf(copy, sizeof(copy), "%s", target);
    if (_strnicmp(copy, "DNS|", 4) != 0) return 0;
    p = copy + 4;
    q = strchr(p, '|');
    if (!q) return 0;
    *q++ = 0;
    if (!p[0] || !q[0] || strchr(q, '|')) return 0;
    if (strlen(p) >= guidsz || strlen(q) >= providersz) return 0;
    snprintf(guid, guidsz, "%s", p);
    snprintf(provider, providersz, "%s", q);
    return provider_find(provider) != NULL;
}

static int guid_parse(const char *text, GUID *guid)
{
    wchar_t w[80];
    if (!text || !guid || strlen(text) >= 80) return 0;
    bs_w(text, w, sizeof(w) / sizeof(w[0]));
    return CLSIDFromString(w, guid) == S_OK;
}

static int guid_text(const GUID *guid, wchar_t *out, size_t outsz)
{
    return StringFromGUID2(guid, out, (int)outsz) > 0;
}

static void dns_reg_key(int ipv6, const wchar_t *guid, wchar_t *key, size_t keysz)
{
    swprintf(key, keysz, L"SYSTEM\\CurrentControlSet\\Services\\%ls\\Parameters\\Interfaces\\%ls",
             ipv6 ? L"Tcpip6" : L"Tcpip", guid);
}

static int read_reg_server(const wchar_t *key, const wchar_t *value,
                           wchar_t *out, size_t outsz, int *present)
{
    HKEY h;
    DWORD type = 0, bytes;
    LONG r;

    if (present) *present = 0;
    out[0] = 0;
    r = RegOpenKeyExW(HKEY_LOCAL_MACHINE, key, 0, KEY_QUERY_VALUE, &h);
    if (r == ERROR_FILE_NOT_FOUND || r == ERROR_PATH_NOT_FOUND) return 1;
    if (r != ERROR_SUCCESS) return 0;

    bytes = (DWORD)(outsz * sizeof(wchar_t));
    r = RegQueryValueExW(h, value, NULL, &type, (LPBYTE)out, &bytes);
    RegCloseKey(h);
    if (r == ERROR_FILE_NOT_FOUND) return 1;
    if (r != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) ||
        bytes < sizeof(wchar_t) || bytes > outsz * sizeof(wchar_t))
        return 0;
    out[outsz - 1] = 0;
    for (size_t i = 0; out[i]; i++)
        if (!wcschr(L"0123456789abcdefABCDEF:.,% ", out[i]))
            return 0;
    if (present) *present = 1;
    return 1;
}

static int dns_read_state_w(const wchar_t *guid, wchar_t *out, size_t outsz)
{
    wchar_t k4[300], k6[300], v4[256], p4[256], v6[256], p6[256];
    int has_p4 = 0, has_p6 = 0;
    char a4[256], b4[256], a6[256], b6[256];
    char state[1200];

    dns_reg_key(0, guid, k4, sizeof(k4) / sizeof(k4[0]));
    dns_reg_key(1, guid, k6, sizeof(k6) / sizeof(k6[0]));
    if (!read_reg_server(k4, L"NameServer", v4, 256, NULL) ||
        !read_reg_server(k4, L"ProfileNameServer", p4, 256, &has_p4) ||
        !read_reg_server(k6, L"NameServer", v6, 256, NULL) ||
        !read_reg_server(k6, L"ProfileNameServer", p6, 256, &has_p6))
        return 0;

    bs_u8(v4, a4, sizeof(a4));
    bs_u8(p4, b4, sizeof(b4));
    bs_u8(v6, a6, sizeof(a6));
    bs_u8(p6, b6, sizeof(b6));
    snprintf(state, sizeof(state), "%d|%s|%s|%s|%s",
             (has_p4 ? 1 : 0) | (has_p6 ? 2 : 0), a4, b4, a6, b6);
    bs_w(state, out, outsz);
    return 1;
}

static int state_parse(const char *state, int *flags,
                       char *v4, size_t v4sz, char *p4, size_t p4sz,
                       char *v6, size_t v6sz, char *p6, size_t p6sz)
{
    char copy[1400], *parts[5], *p;
    int n = 0;
    if (!state || strlen(state) >= sizeof(copy)) return 0;
    snprintf(copy, sizeof(copy), "%s", state);
    p = copy;
    while (n < 5) {
        parts[n++] = p;
        p = strchr(p, '|');
        if (!p) break;
        *p++ = 0;
    }
    if (n != 5 || p != NULL) return 0;
    *flags = atoi(parts[0]);
    if (*flags < 0 || *flags > 3 ||
        strlen(parts[1]) >= v4sz || strlen(parts[2]) >= p4sz ||
        strlen(parts[3]) >= v6sz || strlen(parts[4]) >= p6sz)
        return 0;
    snprintf(v4, v4sz, "%s", parts[1]);
    snprintf(p4, p4sz, "%s", parts[2]);
    snprintf(v6, v6sz, "%s", parts[3]);
    snprintf(p6, p6sz, "%s", parts[4]);
    return 1;
}

int dns_read_state(const char *guid_text_value, char *state, size_t statesz)
{
    GUID guid;
    wchar_t wguid[80], wstate[1200];
    char u8[1200];
    if (!guid_text_value || !state || !guid_parse(guid_text_value, &guid) ||
        !guid_text(&guid, wguid, sizeof(wguid) / sizeof(wguid[0])) ||
        !dns_read_state_w(wguid, wstate, sizeof(wstate) / sizeof(wstate[0])))
        return 0;
    bs_u8(wstate, u8, sizeof(u8));
    if (strlen(u8) >= statesz) return 0;
    snprintf(state, statesz, "%s", u8);
    return 1;
}

static NETIO_STATUS set_dns_family(bs_set_dns_fn fn, const GUID *guid, int ipv6,
                                  const wchar_t *adapter, const wchar_t *profile,
                                  int set_profile)
{
    bs_dns_interface_settings s;
    memset(&s, 0, sizeof(s));
    s.Version = 1;
    s.Flags = DNS_SETTING_NAMESERVER | (ipv6 ? DNS_SETTING_IPV6 : 0);
    s.NameServer = (PWSTR)adapter;
    if (set_profile) {
        s.Flags |= DNS_SETTING_PROFILE_NAMESERVER;
        s.ProfileNameServer = (PWSTR)profile;
    }
    return fn(*guid, &s);
}

static int dns_set_state(const char *guid_text_value, const char *state,
                         char *msg, size_t msgsz)
{
    GUID guid;
    wchar_t wguid[80], v4[256], p4[256], v6[256], p6[256];
    char a4[256], b4[256], a6[256], b6[256];
    int flags, r4, r6;
    bs_set_dns_fn fn = dns_setter();

    if (!fn) {
        snprintf(msg, msgsz, "API DNS no disponible (se requiere Windows 10 2004 o posterior)");
        return 0;
    }
    if (!guid_parse(guid_text_value, &guid) ||
        !guid_text(&guid, wguid, sizeof(wguid) / sizeof(wguid[0])) ||
        !state_parse(state, &flags, a4, sizeof(a4), b4, sizeof(b4),
                     a6, sizeof(a6), b6, sizeof(b6))) {
        snprintf(msg, msgsz, "respaldo DNS invalido");
        return 0;
    }
    bs_w(a4, v4, sizeof(v4) / sizeof(v4[0]));
    bs_w(b4, p4, sizeof(p4) / sizeof(p4[0]));
    bs_w(a6, v6, sizeof(v6) / sizeof(v6[0]));
    bs_w(b6, p6, sizeof(p6) / sizeof(p6[0]));

    r4 = (int)set_dns_family(fn, &guid, 0, v4, p4, (flags & 1) != 0);
    if (r4 != NO_ERROR) {
        snprintf(msg, msgsz, "fallo al configurar DNS IPv4 (%d)", r4);
        return 0;
    }
    r6 = (int)set_dns_family(fn, &guid, 1, v6, p6, (flags & 2) != 0);
    if (r6 != NO_ERROR) {
        /* El respaldo queda activo para reintentar la restauracion IPv6. */
        snprintf(msg, msgsz, "fallo al configurar DNS IPv6 (%d)", r6);
        return 0;
    }

    {
        char verificado[1200];
        if (!dns_read_state(guid_text_value, verificado, sizeof(verificado)) ||
            strcmp(verificado, state) != 0) {
            snprintf(msg, msgsz, "cambio DNS no confirmado al releer el registro");
            return 0;
        }
    }
    return 1;
}

int dns_restore(const char *guid, const char *state, char *msg, size_t msgsz)
{
    if (!dns_set_state(guid, state, msg, msgsz)) return 0;
    snprintf(msg, msgsz, "DNS anterior restaurado");
    return 1;
}

int dns_apply_target(const char *target, char *msg, size_t msgsz)
{
    char guid_text_value[96], provider_id[32], old_state[1200];
    char expected[1200], current[1200];
    const dns_provider *provider;
    GUID guid;
    wchar_t v4[256], p4[256], v6[256], p6[256];
    char a4[256], b4[256], a6[256], b6[256];
    int flags, r4, r6;
    bs_set_dns_fn fn;

    if (!dns_target_guid(target, guid_text_value, sizeof(guid_text_value),
                         provider_id, sizeof(provider_id))) {
        snprintf(msg, msgsz, "objetivo DNS invalido");
        return 0;
    }
    provider = provider_find(provider_id);
    if (!provider || !dns_read_state(guid_text_value, old_state, sizeof(old_state)) ||
        !state_parse(old_state, &flags, a4, sizeof(a4), b4, sizeof(b4),
                     a6, sizeof(a6), b6, sizeof(b6))) {
        snprintf(msg, msgsz, "no se pudo leer la configuracion DNS anterior");
        return 0;
    }
    fn = dns_setter();
    if (!fn) {
        snprintf(msg, msgsz, "API DNS no disponible (se requiere Windows 10 2004 o posterior)");
        return 0;
    }
    if (!guid_parse(guid_text_value, &guid)) {
        snprintf(msg, msgsz, "GUID de interfaz invalido");
        return 0;
    }

    wcscpy(v4, provider->v4);
    wcscpy(v6, provider->v6);
    if (flags & 1) wcscpy(p4, provider->v4); else p4[0] = 0;
    if (flags & 2) wcscpy(p6, provider->v6); else p6[0] = 0;
    r4 = (int)set_dns_family(fn, &guid, 0, v4, p4, (flags & 1) != 0);
    if (r4 != NO_ERROR) {
        snprintf(msg, msgsz, "fallo al configurar DNS IPv4 (%d)", r4);
        return 0;
    }
    r6 = (int)set_dns_family(fn, &guid, 1, v6, p6, (flags & 2) != 0);
    if (r6 != NO_ERROR) {
        char rollback_msg[160];
        dns_set_state(guid_text_value, old_state, rollback_msg, sizeof(rollback_msg));
        snprintf(msg, msgsz, "fallo al configurar DNS IPv6 (%d); IPv4 revertido", r6);
        return 0;
    }

    snprintf(expected, sizeof(expected), "%d|", flags);
    {
        char tail[1100];
        bs_u8(provider->v4, a4, sizeof(a4));
        bs_u8((flags & 1) ? provider->v4 : L"", b4, sizeof(b4));
        bs_u8(provider->v6, a6, sizeof(a6));
        bs_u8((flags & 2) ? provider->v6 : L"", b6, sizeof(b6));
        snprintf(tail, sizeof(tail), "%s|%s|%s|%s", a4, b4, a6, b6);
        strncat(expected, tail, sizeof(expected) - strlen(expected) - 1);
    }
    if (!dns_read_state(guid_text_value, current, sizeof(current)) ||
        strcmp(expected, current) != 0) {
        char rollback_msg[160];
        dns_set_state(guid_text_value, old_state, rollback_msg, sizeof(rollback_msg));
        snprintf(msg, msgsz, "cambio DNS no confirmado; se intento restaurar el estado anterior");
        return 0;
    }
    snprintf(msg, msgsz, "%s aplicado en IPv4 e IPv6", provider->label);
    return 1;
}

static int adapters_buffer(PIP_ADAPTER_ADDRESSES *out)
{
    ULONG bytes = 16 * 1024;
    DWORD r;
    PIP_ADAPTER_ADDRESSES p = (PIP_ADAPTER_ADDRESSES)malloc(bytes);
    if (!p) return 0;
    r = GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, NULL, p, &bytes);
    if (r == ERROR_BUFFER_OVERFLOW) {
        PIP_ADAPTER_ADDRESSES bigger = (PIP_ADAPTER_ADDRESSES)realloc(p, bytes);
        if (!bigger) { free(p); return 0; }
        p = bigger;
        r = GetAdaptersAddresses(AF_UNSPEC, GAA_FLAG_INCLUDE_PREFIX, NULL, p, &bytes);
    }
    if (r != NO_ERROR) { free(p); return 0; }
    *out = p;
    return 1;
}

void dns_collect(bs_model *m)
{
    PIP_ADAPTER_ADDRESSES adapters = NULL, a;
    int count = 0;

    if (!dns_setter()) {
        bs_item *it = bs_add_item(m);
        if (it) {
            it->cat = BS_CAT_RED;
            snprintf(it->check_id, sizeof(it->check_id), "dns.unsupported");
            snprintf(it->titulo, sizeof(it->titulo), "Cambiar DNS por interfaz");
            snprintf(it->estado, sizeof(it->estado), "No compatible");
            snprintf(it->detalle, sizeof(it->detalle),
                     "La API de Windows requiere Windows 10 build 19041 (2004) o posterior.");
            snprintf(it->metrica, sizeof(it->metrica), "IPv4 / IPv6");
            it->accion = BS_ACT_NINGUNA;
            it->riesgo = BS_RIESGO_NULO;
        }
        return;
    }
    if (!adapters_buffer(&adapters)) return;

    for (a = adapters; a; a = a->Next) {
        GUID guid;
        wchar_t wguid[80];
        char guid8[80], adapter_name[160], state[1200];
        if (a->OperStatus != IfOperStatusUp || !a->FirstUnicastAddress ||
            a->IfType == IF_TYPE_SOFTWARE_LOOPBACK)
            continue;
        if (ConvertInterfaceLuidToGuid(&a->Luid, &guid) != NO_ERROR ||
            !guid_text(&guid, wguid, sizeof(wguid) / sizeof(wguid[0])))
            continue;
        bs_u8(wguid, guid8, sizeof(guid8));
        if (!dns_read_state(guid8, state, sizeof(state)))
            continue;
        bs_u8(a->FriendlyName, adapter_name, sizeof(adapter_name));
        if (!adapter_name[0]) snprintf(adapter_name, sizeof(adapter_name), "Interfaz %lu",
                                      (unsigned long)a->IfIndex);

        for (size_t p = 0; p < sizeof(PROVIDERS) / sizeof(PROVIDERS[0]); p++) {
            const dns_provider *provider = &PROVIDERS[p];
            char id[48], target[300], metric[48], current4[128], current6[128];
            int matches = 0, flags;
            char old4[256], oldp4[256], old6[256], oldp6[256];
            if (!state_parse(state, &flags, old4, sizeof(old4), oldp4, sizeof(oldp4),
                             old6, sizeof(old6), oldp6, sizeof(oldp6))) continue;
            bs_item *it = bs_add_item(m);
            if (!it) { free(adapters); return; }

            snprintf(id, sizeof(id), "dns.%s.%lu", provider->id, (unsigned long)a->IfIndex);
            snprintf(target, sizeof(target), "DNS|%s|%s", guid8, provider->id);
            if (provider->v4[0]) {
                char *comma;
                bs_u8(provider->v4, metric, sizeof(metric));
                comma = strchr(metric, ',');
                if (comma) *comma = 0;
            } else {
                snprintf(metric, sizeof(metric), "DHCP");
            }
            snprintf(current4, sizeof(current4), "%.120s",
                     old4[0] ? old4 : "DHCP/sin override");
            snprintf(current6, sizeof(current6), "%.120s",
                     old6[0] ? old6 : "DHCP/sin override");
            snprintf(it->check_id, sizeof(it->check_id), "%s", id);
            snprintf(it->titulo, sizeof(it->titulo), "%s · %.120s",
                     provider->label, adapter_name);
            snprintf(it->detalle, sizeof(it->detalle),
                     "DNS actual IPv4: %.110s | IPv6: %.110s. "
                     "Cambia solo esta interfaz. "
                     "La configuracion previa queda en el respaldo para Deshacer. "
                     "VPN, DoH o politicas pueden prevalecer.", current4, current6);
            snprintf(it->target, sizeof(it->target), "%s", target);
            snprintf(it->metrica, sizeof(it->metrica), "%s", metric);
            snprintf(it->edad, sizeof(it->edad), "-");
            it->cat = BS_CAT_RED;

            if (!provider->v4[0]) {
                matches = (old4[0] == 0 && oldp4[0] == 0 &&
                           old6[0] == 0 && oldp6[0] == 0);
            } else {
                char v4[256], v6[256];
                bs_u8(provider->v4, v4, sizeof(v4));
                bs_u8(provider->v6, v6, sizeof(v6));
                matches = strcmp(old4, v4) == 0 && strcmp(old6, v6) == 0;
                if ((flags & 1) && strcmp(oldp4, v4) != 0) matches = 0;
                if ((flags & 2) && strcmp(oldp6, v6) != 0) matches = 0;
            }
            if (matches) {
                snprintf(it->estado, sizeof(it->estado), "Ya configurado");
                it->accion = BS_ACT_NINGUNA;
                it->riesgo = BS_RIESGO_NULO;
                snprintf(it->resultado, sizeof(it->resultado), "ya configurado");
            } else {
                snprintf(it->estado, sizeof(it->estado), "Disponible");
                it->accion = BS_ACT_DNS_SET;
                it->riesgo = BS_RIESGO_MODERADO;
                it->recomendado = 0;
            }
        }
        count++;
    }
    free(adapters);

    if (!count) {
        bs_item *it = bs_add_item(m);
        if (it) {
            it->cat = BS_CAT_RED;
            snprintf(it->check_id, sizeof(it->check_id), "dns.no-active-interface");
            snprintf(it->titulo, sizeof(it->titulo), "Servidores DNS");
            snprintf(it->estado, sizeof(it->estado), "Sin interfaz activa");
            snprintf(it->detalle, sizeof(it->detalle),
                     "Conecta una interfaz de red para mostrar opciones de DNS.");
            snprintf(it->metrica, sizeof(it->metrica), "-");
            it->accion = BS_ACT_NINGUNA;
            it->riesgo = BS_RIESGO_NULO;
        }
    }
}

static int hosts_path(wchar_t *out, size_t outsz)
{
    UINT n = GetSystemDirectoryW(out, (UINT)outsz);
    if (!n || n >= outsz) return 0;
    if ((size_t)n + 25 >= outsz) return 0;
    swprintf(out + n, outsz - n, L"\\drivers\\etc\\hosts");
    return 1;
}

static int module_dir(wchar_t *out, size_t outsz)
{
    wchar_t *slash;
    DWORD n = GetModuleFileNameW(NULL, out, (DWORD)outsz);
    if (!n || n >= outsz) return 0;
    slash = wcsrchr(out, L'\\');
    if (!slash) return 0;
    *slash = 0;
    return 1;
}

static int hosts_backup_path(const char *name, wchar_t *out, size_t outsz)
{
    wchar_t dir[MAX_PATH];
    wchar_t wname[96];
    size_t len = name ? strlen(name) : 0;
    if (!name || strncmp(name, "bootscope-hosts-", 16) != 0 ||
        len < 21 || strcmp(name + len - 4, ".bak") != 0 ||
        strchr(name, '/') || strchr(name, '\\') ||
        strchr(name, ':') || strlen(name) >= sizeof(wname) / sizeof(wname[0]) ||
        !module_dir(dir, MAX_PATH))
        return 0;
    bs_w(name, wname, sizeof(wname) / sizeof(wname[0]));
    if (wcslen(dir) + wcslen(wname) + 2 > outsz) return 0;
    swprintf(out, outsz, L"%ls\\%ls", dir, wname);
    return 1;
}

void hosts_collect(bs_model *m)
{
    wchar_t path[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA data;
    bs_item *it = bs_add_item(m);
    if (!it) return;

    it->cat = BS_CAT_RED;
    snprintf(it->check_id, sizeof(it->check_id), "hosts.edit");
    snprintf(it->titulo, sizeof(it->titulo), "Editar archivo HOSTS");
    snprintf(it->detalle, sizeof(it->detalle),
             "Crea una copia byte a byte junto al ejecutable y abre HOSTS en Notepad. "
             "Deshacer restaura la copia anterior. Las entradas pueden cambiar la resolucion local.");
    snprintf(it->metrica, sizeof(it->metrica), "Editor + respaldo");
    snprintf(it->edad, sizeof(it->edad), "-");
    snprintf(it->estado, sizeof(it->estado), "Listo");
    snprintf(it->target, sizeof(it->target), "hosts.edit");
    it->accion = BS_ACT_HOSTS_EDIT;
    it->riesgo = BS_RIESGO_MODERADO;
    it->recomendado = 0;

    if (!hosts_path(path, MAX_PATH) ||
        !GetFileAttributesExW(path, GetFileExInfoStandard, &data)) {
        snprintf(it->estado, sizeof(it->estado), "No disponible");
        it->accion = BS_ACT_NINGUNA;
        it->riesgo = BS_RIESGO_NULO;
        snprintf(it->resultado, sizeof(it->resultado), "no se encontro el archivo HOSTS");
    } else {
        unsigned long long bytes = ((unsigned long long)data.nFileSizeHigh << 32) |
                                   data.nFileSizeLow;
        snprintf(it->metrica, sizeof(it->metrica), "%llu bytes", bytes);
    }
}

int hosts_snapshot(const char *manifest_path, char *name, size_t namesz,
                   char *msg, size_t msgsz)
{
    SYSTEMTIME st;
    wchar_t src[MAX_PATH], dst[MAX_PATH], wname[96], dir[MAX_PATH];
    (void)manifest_path;
    if (!name || !namesz || !msg || !msgsz) return 0;

    if (!hosts_path(src, MAX_PATH) || !module_dir(dir, MAX_PATH)) {
        snprintf(msg, msgsz, "no se pudo resolver la ruta de HOSTS");
        return 0;
    }
    GetLocalTime(&st);
    snprintf(name, namesz, "bootscope-hosts-%04u%02u%02u-%02u%02u%02u-%08lx.bak",
             st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond,
             (unsigned long)GetCurrentProcessId());
    if (strlen(name) >= sizeof(wname) / sizeof(wname[0])) {
        snprintf(msg, msgsz, "nombre de respaldo demasiado largo");
        return 0;
    }
    bs_w(name, wname, sizeof(wname) / sizeof(wname[0]));
    swprintf(dst, MAX_PATH, L"%ls\\%ls", dir, wname);
    if (!CopyFileW(src, dst, TRUE)) {
        snprintf(msg, msgsz, "no se pudo respaldar HOSTS (error %lu)", GetLastError());
        return 0;
    }
    snprintf(msg, msgsz, "respaldo HOSTS creado: %s", name);
    return 1;
}

int hosts_open_editor(char *msg, size_t msgsz)
{
    wchar_t path[MAX_PATH];
    HINSTANCE r;
    if (!hosts_path(path, MAX_PATH)) {
        snprintf(msg, msgsz, "no se pudo resolver la ruta de HOSTS");
        return 0;
    }
    r = ShellExecuteW(NULL, L"open", L"notepad.exe", path, NULL, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) {
        snprintf(msg, msgsz, "no se pudo abrir Notepad (error %ld)", (long)(INT_PTR)r);
        return 0;
    }
    snprintf(msg, msgsz, "HOSTS respaldado y abierto en Notepad");
    return 1;
}

int hosts_restore(const char *name, char *msg, size_t msgsz)
{
    wchar_t src[MAX_PATH], dst[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA a, b;
    if (!hosts_backup_path(name, src, MAX_PATH) || !hosts_path(dst, MAX_PATH)) {
        snprintf(msg, msgsz, "nombre o ruta de respaldo HOSTS invalido");
        return 0;
    }
    if (!CopyFileW(src, dst, FALSE)) {
        snprintf(msg, msgsz, "no se pudo restaurar HOSTS (error %lu)", GetLastError());
        return 0;
    }
    if (!GetFileAttributesExW(src, GetFileExInfoStandard, &a) ||
        !GetFileAttributesExW(dst, GetFileExInfoStandard, &b) ||
        a.nFileSizeHigh != b.nFileSizeHigh || a.nFileSizeLow != b.nFileSizeLow) {
        snprintf(msg, msgsz, "HOSTS restaurado, pero la verificacion de tamaño fallo");
        return 0;
    }
    snprintf(msg, msgsz, "archivo HOSTS restaurado");
    return 1;
}

void hosts_delete_snapshot(const char *name)
{
    wchar_t path[MAX_PATH];
    if (hosts_backup_path(name, path, MAX_PATH)) DeleteFileW(path);
}
