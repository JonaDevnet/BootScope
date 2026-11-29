/*
 * BootScope - medicion del ultimo arranque (registro de eventos)
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "sys.h"
#include "util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winevt.h>
#include <tlhelp32.h>

/* ------------------------------------------------------------------ */
static int xml_time(const char *xml, FILETIME *ft);

static long long parse_num(const char *s)
{
    long long v = 0;
    if (!s) return -1;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    if (*s < '0' || *s > '9') return -1;
    while (*s >= '0' && *s <= '9') {
        v = v * 10 + (*s - '0');
        s++;
    }
    return v;
}

/* busca <Data Name="nombre">valor</Data> y devuelve el numero */
static long long xml_num(const char *xml, const char *nombre)
{
    char pat[96];
    const char *p;

    snprintf(pat, sizeof(pat), "Name='%s'", nombre);
    p = strstr(xml, pat);
    if (!p) {
        snprintf(pat, sizeof(pat), "Name=\"%s\"", nombre);
        p = strstr(xml, pat);
    }
    if (!p) return -1;
    p = strchr(p, '>');
    if (!p) return -1;
    return parse_num(p + 1);
}

/*
 * Devuelve el XML del evento mas reciente que cumpla el XPath.
 * 1 = encontrado, 0 = no hay / sin acceso.
 */
static int evt_first(const wchar_t *canal, const wchar_t *xpath,
                     char *xml, size_t xmlsz, FILETIME *cuando)
{
    EVT_HANDLE q, ev = NULL;
    DWORD leidos = 0;
    int ok = 0;

    if (xml && xmlsz) xml[0] = 0;
    q = EvtQuery(NULL, canal, xpath,
                 EvtQueryChannelPath | EvtQueryReverseDirection);
    if (!q) return 0;

    if (EvtNext(q, 1, &ev, 0, 0, &leidos) && leidos == 1) {
        DWORD need = 0, props = 0;
        EvtRender(NULL, ev, EvtRenderEventXml, 0, NULL, &need, &props);
        if (need > 0) {
            wchar_t *wbuf = (wchar_t *)calloc(need / sizeof(wchar_t) + 2, sizeof(wchar_t));
            if (wbuf) {
                if (EvtRender(NULL, ev, EvtRenderEventXml, need, wbuf, &need, &props)) {
                    bs_u8(wbuf, xml, xmlsz);
                    ok = 1;
                }
                free(wbuf);
            }
        }
        if (ok && cuando) {
            if (!xml_time(xml, cuando))
                memset(cuando, 0, sizeof(*cuando));
        }
    }
    EvtClose(ev);
    EvtClose(q);
    return ok;
}

static int xml_time(const char *xml, FILETIME *ft)
{
    const char *p = strstr(xml, "SystemTime=");
    int Y = 0, M = 0, D = 0, h = 0, m = 0, s = 0;
    if (!p) return 0;
    {
        char q = p[11];
        if (q != '\'' && q != '"') return 0;
        if (sscanf(p + 12, "%d-%d-%dT%d:%d:%d", &Y, &M, &D, &h, &m, &s) != 6)
            return 0;
    }
    {
        SYSTEMTIME st;
        memset(&st, 0, sizeof(st));
        st.wYear = (WORD)Y; st.wMonth = (WORD)M; st.wDay = (WORD)D;
        st.wHour = (WORD)h; st.wMinute = (WORD)m; st.wSecond = (WORD)s;
        return SystemTimeToFileTime(&st, ft);
    }
}

static ULONGLONG ft_ull(const FILETIME *ft)
{
    ULARGE_INTEGER u;
    u.LowPart = ft->dwLowDateTime;
    u.HighPart = ft->dwHighDateTime;
    return u.QuadPart;
}

static ULONGLONG ahora_ull(void)
{
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    return ft_ull(&ft);
}

static ULONGLONG xml_time_ull(const char *xml)
{
    FILETIME ft;
    if (!xml_time(xml, &ft)) return 0;
    return ft_ull(&ft);
}

static const char *xml_str(const char *xml, const char *nombre, char *dst, size_t dstsz)
{
    char pat[96];
    const char *p, *e;
    if (dst && dstsz) dst[0] = 0;
    snprintf(pat, sizeof(pat), "Name='%s'", nombre);
    p = strstr(xml, pat);
    if (!p) {
        snprintf(pat, sizeof(pat), "Name=\"%s\"", nombre);
        p = strstr(xml, pat);
    }
    if (!p || !dst) return dst;
    p = strchr(p, '>');
    if (!p) return dst;
    p++;
    e = strstr(p, "</Data>");
    if (!e) return dst;
    {
        size_t n = (size_t)(e - p);
        if (n >= dstsz) n = dstsz - 1;
        memcpy(dst, p, n);
        dst[n] = 0;
        bs_trim(dst);
    }
    return dst;
}

static double ms_field(const char *xml, const char *nombre)
{
    long long v = xml_num(xml, nombre);
    return v > 0 ? (double)v / 1000.0 : 0.0;
}

typedef void (*evt_cb_t)(const char *xml, ULONGLONG cuando, void *ud);

/* recorre hasta 'max' eventos y llama al callback con el XML y su hora */
static void evt_each(const wchar_t *canal, const wchar_t *xpath, int max,
                     evt_cb_t cb, void *ud)
{
    EVT_HANDLE q;
    int i;

    q = EvtQuery(NULL, canal, xpath, EvtQueryChannelPath | EvtQueryReverseDirection);
    if (!q) return;
    for (i = 0; i < max; i++) {
        EVT_HANDLE ev = NULL;
        DWORD leidos = 0, need = 0, props = 0;
        if (!EvtNext(q, 1, &ev, 0, 0, &leidos) || leidos != 1) break;
        EvtRender(NULL, ev, EvtRenderEventXml, 0, NULL, &need, &props);
        if (need > 0) {
            wchar_t *wbuf = (wchar_t *)calloc(need / sizeof(wchar_t) + 2, sizeof(wchar_t));
            if (wbuf) {
                if (EvtRender(NULL, ev, EvtRenderEventXml, need, wbuf, &need, &props)) {
                    size_t cap = (size_t)need * 4 + 16;
                    char *xml = (char *)malloc(cap);
                    if (xml) {
                        bs_u8(wbuf, xml, cap);
                        cb(xml, xml_time_ull(xml), ud);
                        free(xml);
                    }
                }
                free(wbuf);
            }
        }
        EvtClose(ev);
    }
    EvtClose(q);
}

typedef struct {
    bs_model *m;
    ULONGLONG inicio;
    int tipo;
} impacto_ctx;

static void cb_impacto(const char *xml, ULONGLONG cuando, void *ud)
{
    impacto_ctx *ctx = (impacto_ctx *)ud;
    bs_model *m = ctx->m;
    char nombre[96] = "", ruta[300] = "";
    long long total, degrad;
    bs_impacto *im;

    if (ctx->inicio && cuando && cuando + 1200000000ULL < ctx->inicio &&
        !getenv("BS_BOOT_ANY"))
        return;                        /* de un arranque viejo */
    if (m->n_impactos >= BS_MAX_IMPACTOS) return;

    xml_str(xml, "Name", nombre, sizeof(nombre));
    if (!nombre[0]) xml_str(xml, "FriendlyName", nombre, sizeof(nombre));
    xml_str(xml, "Path", ruta, sizeof(ruta));
    if (!nombre[0] && !ruta[0]) return;

    total = xml_num(xml, "TotalTime");
    degrad = xml_num(xml, "DegradationTime");

    im = &m->impactos[m->n_impactos++];
    memset(im, 0, sizeof(*im));
    im->tipo = ctx->tipo;
    snprintf(im->nombre, sizeof(im->nombre), "%s", nombre);
    snprintf(im->ruta, sizeof(im->ruta), "%s", ruta);
    im->total_ms = total > 0 ? (double)total : 0;
    im->degrad_ms = degrad > 0 ? (double)degrad : 0;
}

/* Fallback sin admin: tiempo desde el arranque hasta que aparecio explorer.exe */
static double medir_escritorio(void)
{
    HANDLE snap, hp;
    PROCESSENTRY32W pe;
    FILETIME c, e, k, u;
    ULONGLONG creacion = 0, boot;
    double seg;

    snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0.0;
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (wcscmp(pe.szExeFile, L"explorer.exe") != 0) continue;
            hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
            if (hp) {
                if (GetProcessTimes(hp, &c, &e, &k, &u)) {
                    ULARGE_INTEGER ci;
                    ci.LowPart = c.dwLowDateTime;
                    ci.HighPart = c.dwHighDateTime;
                    if (creacion == 0 || ci.QuadPart < creacion) creacion = ci.QuadPart;
                }
                CloseHandle(hp);
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    if (!creacion) return 0.0;

    boot = ahora_ull() - bs_uptime_s() * 10000000ULL;
    seg = (double)(creacion - boot) / 10000000.0;
    if (seg <= 0.0 || seg > 900.0) return 0.0;
    return seg;
}

/* ------------------------------------------------------------------ */
void boot_collect(bs_model *m)
{
    char xml[32768];
    FILETIME cuando;
    ULONGLONG boot_inicio;

    memset(&m->boot, 0, sizeof(m->boot));
    m->boot.fast_startup_ok = 1;

    boot_inicio = ahora_ull() - bs_uptime_s() * 10000000ULL;

    /* 1) metricas de firmware: Kernel-Boot 30 */
    if (evt_first(L"System",
                  L"*[System[Provider[@Name='Microsoft-Windows-Kernel-Boot'] and EventID=30]]",
                  xml, sizeof(xml), &cuando)) {
        bs_debug("evt30", xml);
        long long load = xml_num(xml, "LoadOSImageStart");
        long long exit_boot = xml_num(xml, "ExitBootServicesEntry");
        if (load > 0 && ft_ull(&cuando) >= boot_inicio - 3000000000ULL) {
            m->boot.firmware_s = (double)load / 1000.0;
            m->boot.valido = 1;
        }
        (void)exit_boot;
    }

    /* 2) estado del inicio rapido: Kernel-Boot 29 */
    if (evt_first(L"System",
                  L"*[System[Provider[@Name='Microsoft-Windows-Kernel-Boot'] and EventID=29]]",
                  xml, sizeof(xml), &cuando)) {
        m->boot.fast_startup_known = 1;
        if (ft_ull(&cuando) >= boot_inicio - 600000000ULL) {
            long long st = xml_num(xml, "FailureStatus");
            m->boot.fast_startup_ok = 0;
            if (st > 0)
                snprintf(m->boot.fast_startup_err, sizeof(m->boot.fast_startup_err),
                         "0x%08llX", (unsigned long long)st);
            else
                snprintf(m->boot.fast_startup_err, sizeof(m->boot.fast_startup_err),
                         "error");
        }
    }

    /* 3) fase critica: Diagnostics-Performance 100 (solo si es de este arranque) */
    if (evt_first(L"Microsoft-Windows-Diagnostics-Performance/Operational",
                  L"*[System[EventID=100]]", xml, sizeof(xml), &cuando)) {
        long long mainp = xml_num(xml, "MainPathBootTime");
        if (mainp > 0 && (ft_ull(&cuando) >= boot_inicio - 900000000ULL ||
                          getenv("BS_BOOT_ANY"))) {
            FILETIME local;
            SYSTEMTIME st;
            m->boot.main_path_s = (double)mainp / 1000.0;
            m->boot.valido = 1;
            m->boot.desglose_valido = 1;
            m->boot.os_loader_s         = ms_field(xml, "OSLoaderDuration");
            m->boot.pnp_init_s          = ms_field(xml, "BootPNPInitDuration");
            m->boot.driver_init_s       = ms_field(xml, "BootDriverInitTime");
            m->boot.devices_init_s      = ms_field(xml, "BootDevicesInitTime");
            m->boot.smss_init_s         = ms_field(xml, "BootSmssInitTime");
            m->boot.critical_services_s = ms_field(xml, "BootCriticalServicesInitTime");
            m->boot.machine_profile_s   = ms_field(xml, "BootMachineProfileProcessingTime");
            m->boot.user_profile_s      = ms_field(xml, "BootUserProfileProcessingTime");
            m->boot.explorer_init_s     = ms_field(xml, "BootExplorerInitTime");
            m->boot.post_boot_s         = ms_field(xml, "BootPostBootTime");
            m->boot.logon_wait_s        = ms_field(xml, "UserLogonWaitDuration");
            if (FileTimeToLocalFileTime(&cuando, &local) &&
                FileTimeToSystemTime(&local, &st))
                snprintf(m->boot.medido_fecha, sizeof(m->boot.medido_fecha),
                         "%02d/%02d/%04d %02d:%02d",
                         st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute);
        }
    }

    /* 4) apagado sucio de este arranque: 6008 / 41 */
    if (evt_first(L"System", L"*[System[EventID=6008]]", xml, sizeof(xml), &cuando)) {
        if (ft_ull(&cuando) >= boot_inicio - 1200000000ULL)
            m->boot.apagado_sucio = 1;
    }
    if (!m->boot.apagado_sucio &&
        evt_first(L"System", L"*[System[EventID=41]]", xml, sizeof(xml), &cuando)) {
        if (ft_ull(&cuando) >= boot_inicio - 1200000000ULL)
            m->boot.apagado_sucio = 1;
    }

    /* 5) controladores de arranque que no cargaron: 7026 */
    if (evt_first(L"System", L"*[System[EventID=7026]]", xml, sizeof(xml), &cuando)) {
        if (ft_ull(&cuando) >= boot_inicio - 1800000000ULL) {
            const char *p = strstr(xml, "<Data>");
            const char *e;
            if (p) {
                p += 6;
                e = strstr(p, "</Data>");
                if (e) {
                    size_t n = (size_t)(e - p);
                    if (n >= sizeof(m->boot.drivers_fallidos))
                        n = sizeof(m->boot.drivers_fallidos) - 1;
                    memcpy(m->boot.drivers_fallidos, p, n);
                    m->boot.drivers_fallidos[n] = 0;
                    bs_trim(m->boot.drivers_fallidos);
                }
            }
        }
    }

    /* la fase de Windows: evento 100 si es reciente, si no medimos explorer.exe */
    if (m->boot.main_path_s > 0.0)
        m->boot.kernel_desktop_s = m->boot.main_path_s;
    else
        m->boot.kernel_desktop_s = medir_escritorio();
    if (m->boot.kernel_desktop_s > 0.0 || m->boot.firmware_s > 0.0)
        m->boot.valido = 1;

    /* impacto medido por app / driver / servicio (eventos 101, 102 y 103) */
    {
        impacto_ctx ctx;
        ctx.m = m;
        ctx.inicio = boot_inicio;
        ctx.tipo = 1;
        evt_each(L"Microsoft-Windows-Diagnostics-Performance/Operational",
                 L"*[System[EventID=101]]", 8, cb_impacto, &ctx);
        ctx.tipo = 2;
        evt_each(L"Microsoft-Windows-Diagnostics-Performance/Operational",
                 L"*[System[EventID=102]]", 6, cb_impacto, &ctx);
        ctx.tipo = 3;
        evt_each(L"Microsoft-Windows-Diagnostics-Performance/Operational",
                 L"*[System[EventID=103]]", 8, cb_impacto, &ctx);
    }

    /* si no hay evento 100 de este arranque y somos admin, el registro no mide */
    if (!m->boot.desglose_valido && bs_is_admin() && bs_uptime_s() > 300)
        m->boot.log_sin_datos = 1;
}



