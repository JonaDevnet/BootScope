/*
 * BootScope - prueba del motor de acciones para el laboratorio
 *
 * Crea objetos de prueba, aplica un cambio con el mismo motor que usa la app,
 * verifica el resultado y lo deshace. Pensado para correr dentro de Windows
 * Sandbox o una VM: no debe usarse en un equipo de produccion.
 *
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "../src/core/actions.h"
#include "../src/core/backups.h"
#include "../src/core/dns_hosts.h"
#include "../src/sys/util.h"
#include "../src/sys/sys.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define SVC_NOMBRE L"BootScopeLabSvc"
#define RUN_VALOR  L"BootScopeLabRun"
#define RUN_CLAVE  L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define APROB_CLAVE L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run"

static int pruebas, fallos;
/* bs_model es grande; las pruebas DNS necesitan dos inventarios a la vez. */
static bs_model g_dns_inventario;
static bs_model g_dns_cambio;

static void ok(const char *nombre)
{
    pruebas++;
    printf("OK    %s\n", nombre);
}

static void fallo(const char *nombre, const char *detalle)
{
    pruebas++;
    fallos++;
    printf("FALLO %s   (%s)\n", nombre, detalle);
}

/* ---------------- servicio ---------------- */
static DWORD servicio_inicio(void)
{
    SC_HANDLE scm, h;
    LPQUERY_SERVICE_CONFIGW cfg;
    DWORD need = 0, tipo = 0;

    scm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!scm) return 0xFFFFFFFF;
    h = OpenServiceW(scm, SVC_NOMBRE, SERVICE_QUERY_CONFIG);
    if (!h) { CloseServiceHandle(scm); return 0xFFFFFFFF; }
    QueryServiceConfigW(h, NULL, 0, &need);
    cfg = (LPQUERY_SERVICE_CONFIGW)calloc(need ? need : 1, 1);
    if (cfg && QueryServiceConfigW(h, cfg, need, &need))
        tipo = cfg->dwStartType;
    free(cfg);
    CloseServiceHandle(h);
    CloseServiceHandle(scm);
    return tipo;
}

static int servicio_crear(void)
{
    SC_HANDLE scm, h;
    int okk = 0;

    scm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CREATE_SERVICE);
    if (!scm) return 0;
    h = CreateServiceW(scm, SVC_NOMBRE, SVC_NOMBRE, SERVICE_ALL_ACCESS,
                       SERVICE_WIN32_OWN_PROCESS, SERVICE_AUTO_START,
                       SERVICE_ERROR_IGNORE,
                       L"C:\\Windows\\System32\\cmd.exe /c exit",
                       NULL, NULL, NULL, NULL, NULL);
    if (h) {
        okk = 1;
        CloseServiceHandle(h);
    }
    CloseServiceHandle(scm);
    return okk;
}

static void servicio_borrar(void)
{
    SC_HANDLE scm, h;
    scm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!scm) return;
    h = OpenServiceW(scm, SVC_NOMBRE, DELETE);
    if (h) {
        DeleteService(h);
        CloseServiceHandle(h);
    }
    CloseServiceHandle(scm);
}

/* ---------------- autoinicio ---------------- */
static int run_crear(void)
{
    HKEY k;
    LONG r = RegCreateKeyExW(HKEY_CURRENT_USER, RUN_CLAVE, 0, NULL, 0,
                             KEY_SET_VALUE, NULL, &k, NULL);
    if (r != ERROR_SUCCESS) return 0;
    r = RegSetValueExW(k, RUN_VALOR, 0, REG_SZ,
                       (const BYTE *)L"cmd.exe /c exit", (DWORD)((wcslen(L"cmd.exe /c exit") + 1) * sizeof(wchar_t)));
    RegCloseKey(k);
    return r == ERROR_SUCCESS;
}

static void run_borrar(void)
{
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUN_CLAVE, 0, KEY_SET_VALUE, &k) == ERROR_SUCCESS) {
        RegDeleteValueW(k, RUN_VALOR);
        RegCloseKey(k);
    }
    if (RegOpenKeyExW(HKEY_CURRENT_USER, APROB_CLAVE, 0, KEY_SET_VALUE, &k) == ERROR_SUCCESS) {
        RegDeleteValueW(k, RUN_VALOR);
        RegCloseKey(k);
    }
}

static int aprob_primer_byte(void)
{
    HKEY k;
    DWORD tipo = 0, sz = 16;
    unsigned char buf[16];
    int v = -1;

    if (RegOpenKeyExW(HKEY_CURRENT_USER, APROB_CLAVE, 0, KEY_READ, &k) != ERROR_SUCCESS)
        return -1;
    if (RegQueryValueExW(k, RUN_VALOR, NULL, &tipo, buf, &sz) == ERROR_SUCCESS &&
        tipo == REG_BINARY && sz >= 1)
        v = buf[0];
    RegCloseKey(k);
    return v;
}

/* ---------------- RDP ---------------- */
static DWORD rdp_leer(void)
{
    DWORD v = 1;
    bs_reg_dword(HKEY_LOCAL_MACHINE,
                 L"SYSTEM\\CurrentControlSet\\Control\\Terminal Server",
                 L"fDenyTSConnections", &v);
    return v;
}

static void rdp_escribir(DWORD v)
{
    HKEY k;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                      L"SYSTEM\\CurrentControlSet\\Control\\Terminal Server",
                      0, KEY_SET_VALUE, &k) == ERROR_SUCCESS) {
        RegSetValueExW(k, L"fDenyTSConnections", 0, REG_DWORD, (const BYTE *)&v, sizeof(v));
        RegCloseKey(k);
    }
}

/* ---------------- items ---------------- */
static bs_item *item_nuevo(bs_model *m, bs_accion accion, bs_riesgo riesgo,
                           const char *target, const char *prev)
{
    bs_item *it = bs_add_item(m);
    if (!it) return NULL;
    it->cat = BS_CAT_SERVICIOS;
    it->accion = accion;
    it->riesgo = riesgo;
    it->seleccionado = 1;
    snprintf(it->target, sizeof(it->target), "%s", target);
    snprintf(it->prev, sizeof(it->prev), "%s", prev);
    return it;
}

/* ---------------- pruebas ---------------- */
static void probar_servicio(void)
{
    bs_model m;
    bs_item *it;
    char msg[256];

    printf("\n[1/9] Servicio: Auto -> Manual -> Auto\n");
    if (!servicio_crear()) {
        fallo("crear servicio de prueba", "CreateService fallo (hace falta administrador)");
        return;
    }
    if (servicio_inicio() == SERVICE_AUTO_START) ok("servicio creado en Automatico");
    else fallo("servicio creado en Automatico", "estado inesperado");

    bs_model_init(&m);
    it = item_nuevo(&m, BS_ACT_SERVICIO_MANUAL, BS_RIESGO_SEGURO, "BootScopeLabSvc", "auto");
    if (!it) { fallo("item de servicio", "sin memoria"); servicio_borrar(); return; }

    if (actions_apply(&m, msg, sizeof(msg)) == 1) ok("aplicar servicio a Manual");
    else fallo("aplicar servicio a Manual", msg);

    if (servicio_inicio() == SERVICE_DEMAND_START) ok("verificado: Manual");
    else fallo("verificado: Manual", "sigue en Automatico");

    if (actions_undo(msg, sizeof(msg)) == 1) ok("deshacer servicio");
    else fallo("deshacer servicio", msg);

    if (servicio_inicio() == SERVICE_AUTO_START) ok("verificado: volvio a Automatico");
    else fallo("verificado: volvio a Automatico", "no revirtio");

    servicio_borrar();
}

static void probar_autoinicio(void)
{
    bs_model m;
    char target[400];
    char msg[256];
    int byte;

    printf("\n[2/9] Autoinicio: deshabilitar -> habilitar\n");
    if (!run_crear()) {
        fallo("crear valor Run de prueba", "no se pudo escribir HKCU");
        return;
    }
    ok("valor Run creado");

    bs_model_init(&m);
    snprintf(target, sizeof(target), "HKCU|%s|%s",
             "Software\\Microsoft\\Windows\\CurrentVersion\\Run", "BootScopeLabRun");
    if (!item_nuevo(&m, BS_ACT_AUTOINICIO_DESHABILITAR, BS_RIESGO_SEGURO, target, "02")) {
        fallo("item de autoinicio", "sin memoria");
        run_borrar();
        return;
    }

    if (actions_apply(&m, msg, sizeof(msg)) == 1) ok("aplicar deshabilitar autoinicio");
    else fallo("aplicar deshabilitar autoinicio", msg);

    byte = aprob_primer_byte();
    if (byte == 0x03) ok("verificado: StartupApproved = 0x03");
    else fallo("verificado: StartupApproved = 0x03", "byte distinto");

    if (actions_undo(msg, sizeof(msg)) == 1) ok("deshacer autoinicio");
    else fallo("deshacer autoinicio", msg);

    byte = aprob_primer_byte();
    if (byte == 0x02) ok("verificado: StartupApproved = 0x02");
    else fallo("verificado: StartupApproved = 0x02", "byte distinto");

    run_borrar();
}

static void probar_rdp(void)
{
    bs_model m;
    DWORD original = rdp_leer();
    char prev[8], msg[256];

    printf("\n[3/9] RDP: habilitado -> bloqueado -> restaurado\n");
    rdp_escribir(0);
    if (rdp_leer() == 0) ok("RDP habilitado como base");
    else fallo("RDP habilitado como base", "no se pudo poner en 0");

    snprintf(prev, sizeof(prev), "%lu", (unsigned long)original);
    bs_model_init(&m);
    /* riesgo moderado: evita el dialogo de confirmacion en modo headless */
    if (!item_nuevo(&m, BS_ACT_RDP_DESHABILITAR, BS_RIESGO_MODERADO, "rdp", prev)) {
        fallo("item RDP", "sin memoria");
        rdp_escribir(original);
        return;
    }

    if (actions_apply(&m, msg, sizeof(msg)) == 1) ok("aplicar bloqueo de RDP");
    else fallo("aplicar bloqueo de RDP", msg);

    if (rdp_leer() == 1) ok("verificado: fDenyTSConnections = 1");
    else fallo("verificado: fDenyTSConnections = 1", "sigue en 0");

    if (actions_undo(msg, sizeof(msg)) == 1) ok("deshacer bloqueo de RDP");
    else fallo("deshacer bloqueo de RDP", msg);

    if (rdp_leer() == original) ok("verificado: valor original restaurado");
    else fallo("verificado: valor original restaurado", "no coincide");

    rdp_escribir(original);
}

static void probar_respaldo(void)
{
    const char *ruta = actions_last_backup();

    printf("\n[8/9] Respaldo consumido tras deshacer\n");
    if (ruta && ruta[0]) {
        fallo("respaldo consumido al deshacer", "todavia queda una ruta activa");
    } else {
        ok("el respaldo se consumio al deshacer");
    }
}

static DWORD leer_dword_historial(const wchar_t *sub, const wchar_t *nombre)
{
    HKEY k;
    DWORD v = 0xFFFFFFFF, tipo = 0, sz = sizeof(v);
    if (RegOpenKeyExW(HKEY_CURRENT_USER, sub, 0, KEY_READ, &k) != ERROR_SUCCESS)
        return 0xFFFFFFFF;
    if (RegQueryValueExW(k, nombre, NULL, &tipo, (LPBYTE)&v, &sz) != ERROR_SUCCESS)
        v = 0xFFFFFFFF;
    RegCloseKey(k);
    return v;
}

static void probar_historial_respaldos(void)
{
    const wchar_t *sub = L"Software\\BootScopeLabHist";
    bs_model m;
    bs_item *it;
    HKEY k;
    DWORD v = 0, valor;
    char msg[256];
    char backup1[MAX_PATH] = "", backup2[MAX_PATH] = "";

    printf("\n[9/9] Historial: restaurar un respaldo anterior\n");
    if (RegCreateKeyExW(HKEY_CURRENT_USER, sub, 0, NULL, 0, KEY_SET_VALUE, NULL, &k, NULL)
            != ERROR_SUCCESS) {
        fallo("crear clave de historial", "RegCreateKeyEx fallo");
        return;
    }
    RegSetValueExW(k, L"TestValue", 0, REG_DWORD, (const BYTE *)&v, sizeof(v));
    RegCloseKey(k);

    bs_model_init(&m);
    it = item_nuevo(&m, BS_ACT_REG_SET, BS_RIESGO_SEGURO,
                    "HKCU|Software\\BootScopeLabHist|TestValue", "DWORD|0");
    if (!it) { fallo("item historial 1", "sin memoria"); return; }
    snprintf(it->nuevo, sizeof(it->nuevo), "DWORD|1");
    if (actions_apply(&m, msg, sizeof(msg)) == 1)
        ok("aplicar primer cambio");
    else {
        fallo("aplicar primer cambio", msg);
        RegDeleteKeyW(HKEY_CURRENT_USER, sub);
        return;
    }
    snprintf(backup1, sizeof(backup1), "%s", actions_last_backup());

    bs_model_init(&m);
    it = item_nuevo(&m, BS_ACT_REG_SET, BS_RIESGO_SEGURO,
                    "HKCU|Software\\BootScopeLabHist|TestValue", "DWORD|1");
    if (!it) { fallo("item historial 2", "sin memoria"); return; }
    snprintf(it->nuevo, sizeof(it->nuevo), "DWORD|2");
    if (actions_apply(&m, msg, sizeof(msg)) == 1)
        ok("aplicar segundo cambio");
    else {
        fallo("aplicar segundo cambio", msg);
        RegDeleteKeyW(HKEY_CURRENT_USER, sub);
        return;
    }
    snprintf(backup2, sizeof(backup2), "%s", actions_last_backup());

    valor = leer_dword_historial(sub, L"TestValue");
    if (valor == 2) ok("estado actual: valor 2");
    else fallo("estado actual: valor 2", "no coincide");

    bs_model_init(&m);
    backups_collect(&m);
    if (m.n_backups >= 2) {
        char buf[96];
        snprintf(buf, sizeof(buf), "historial lista %d respaldos", m.n_backups);
        ok(buf);
    } else {
        fallo("historial lista respaldos", "menos de 2 archivos");
    }

    if (backup1[0] && actions_undo_file(backup1, msg, sizeof(msg)) == 1)
        ok("restaurar respaldo anterior");
    else
        fallo("restaurar respaldo anterior", msg);

    valor = leer_dword_historial(sub, L"TestValue");
    if (valor == 0) ok("verificado: volvio al valor 0 del respaldo");
    else fallo("verificado: volvio al valor 0 del respaldo", "no revirtio");

    RegDeleteKeyW(HKEY_CURRENT_USER, sub);
    if (backup2[0]) DeleteFileA(backup2);
}

static void probar_registro(void)
{
    HKEY k;
    DWORD v = 0, leido = 0;
    DWORD tipo = 0, sz = sizeof(DWORD);
    bs_model m;
    bs_item *it;
    char msg[256];
    int okk = 0;

    printf("\n[4/9] Tweak de registro: DWORD 0 -> 1 -> 0\n");

    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\BootScopeLab", 0, NULL, 0,
                        KEY_SET_VALUE, NULL, &k, NULL) != ERROR_SUCCESS) {
        fallo("crear clave de prueba", "RegCreateKeyEx fallo");
        return;
    }
    RegSetValueExW(k, L"TestValue", 0, REG_DWORD, (const BYTE *)&v, sizeof(v));
    RegCloseKey(k);
    ok("clave de prueba creada");

    bs_model_init(&m);
    it = item_nuevo(&m, BS_ACT_REG_SET, BS_RIESGO_SEGURO,
                    "HKCU|Software\\BootScopeLab|TestValue", "DWORD|0");
    if (!it) { fallo("item de registro", "sin memoria"); return; }
    snprintf(it->nuevo, sizeof(it->nuevo), "DWORD|1");

    if (actions_apply(&m, msg, sizeof(msg)) == 1) ok("aplicar tweak de registro");
    else fallo("aplicar tweak de registro", msg);

    {
        const char *ruta = actions_last_backup();
        FILE *fb = (ruta && ruta[0]) ? fopen(ruta, "rb") : NULL;
        if (fb) {
            fclose(fb);
            ok("respaldo creado para el tweak");
        } else {
            fallo("respaldo creado para el tweak", "no existe el archivo");
        }
    }

    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\BootScopeLab", 0, KEY_READ, &k) == ERROR_SUCCESS) {
        if (RegQueryValueExW(k, L"TestValue", NULL, &tipo, (LPBYTE)&leido, &sz) == ERROR_SUCCESS)
            okk = (leido == 1);
        RegCloseKey(k);
    }
    if (okk) ok("verificado: valor = 1");
    else fallo("verificado: valor = 1", "no cambio");

    if (actions_undo(msg, sizeof(msg)) == 1) ok("deshacer tweak de registro");
    else fallo("deshacer tweak de registro", msg);

    leido = 0;
    sz = sizeof(DWORD);
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\BootScopeLab", 0, KEY_READ, &k) == ERROR_SUCCESS) {
        if (RegQueryValueExW(k, L"TestValue", NULL, &tipo, (LPBYTE)&leido, &sz) == ERROR_SUCCESS)
            okk = (leido == 0);
        RegCloseKey(k);
    }
    if (okk) ok("verificado: volvio a 0");
    else fallo("verificado: volvio a 0", "no revirtio");

    RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\BootScopeLab");
}

/* ---------------- tarea programada ---------------- */
static int tarea_crear(void)
{
    wchar_t cmd[800], sys[MAX_PATH];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD code = 1;

    GetSystemDirectoryW(sys, MAX_PATH);
    swprintf(cmd, 800,
             L"\"%ls\\schtasks.exe\" /Create /TN \"\\BootScopeLabTask\" /SC ONLOGON "
             L"/TR \"cmd.exe /c exit\" /F", sys);
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
        return 0;
    WaitForSingleObject(pi.hProcess, 15000);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return code == 0;
}

static void tarea_borrar(void)
{
    wchar_t cmd[800], sys[MAX_PATH];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;

    GetSystemDirectoryW(sys, MAX_PATH);
    swprintf(cmd, 800, L"\"%ls\\schtasks.exe\" /Delete /TN \"\\BootScopeLabTask\" /F", sys);
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
        return;
    WaitForSingleObject(pi.hProcess, 15000);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
}

static void probar_tarea(void)
{
    bs_model m;
    bs_item *it;
    char msg[256];

    printf("\n[5/9] Tarea programada: deshabilitar -> habilitar\n");
    if (!tarea_crear()) {
        fallo("crear tarea de prueba", "schtasks /Create fallo");
        return;
    }
    ok("tarea creada");

    if (bs_tarea_estado("\\BootScopeLabTask") == 1) ok("estado inicial: habilitada");
    else fallo("estado inicial: habilitada", "no coincide");

    bs_model_init(&m);
    it = item_nuevo(&m, BS_ACT_TAREA_DESHABILITAR, BS_RIESGO_SEGURO,
                    "\\BootScopeLabTask", "enabled");
    if (!it) { fallo("item de tarea", "sin memoria"); tarea_borrar(); return; }

    if (actions_apply(&m, msg, sizeof(msg)) == 1) ok("aplicar deshabilitar tarea");
    else fallo("aplicar deshabilitar tarea", msg);

    if (bs_tarea_estado("\\BootScopeLabTask") == 0) ok("verificado: deshabilitada");
    else fallo("verificado: deshabilitada", "sigue habilitada");

    if (actions_undo(msg, sizeof(msg)) == 1) ok("deshacer tarea");
    else fallo("deshacer tarea", msg);

    if (bs_tarea_estado("\\BootScopeLabTask") == 1) ok("verificado: volvio a habilitada");
    else fallo("verificado: volvio a habilitada", "no revirtio");

    tarea_borrar();
}

static unsigned long long hosts_hash(const wchar_t *path)
{
    FILE *f = _wfopen(path, L"rb");
    unsigned long long h = 1469598103934665603ULL;
    int c;
    if (!f) return 0;
    while ((c = fgetc(f)) != EOF) {
        h ^= (unsigned char)c;
        h *= 1099511628211ULL;
    }
    fclose(f);
    return h;
}

static void probar_dns(void)
{
    bs_item *src = NULL, *alternativa = NULL, *it;
    char guid[96], provider[32], antes[1200], despues[1200], msg[256];

    printf("\n[6/9] DNS: cambiar proveedor y restaurar por interfaz\n");
    bs_model_init(&g_dns_inventario);
    dns_collect(&g_dns_inventario);
    for (int i = 0; i < g_dns_inventario.n_items; i++) {
        if (g_dns_inventario.items[i].accion == BS_ACT_DNS_SET) {
            src = &g_dns_inventario.items[i];
            break;
        }
    }
    if (!src) {
        printf("SKIP  no hay adaptador DNS activo o la API no está disponible\n");
        return;
    }
    if (!dns_target_guid(src->target, guid, sizeof(guid), provider, sizeof(provider)) ||
        !dns_read_state(guid, antes, sizeof(antes))) {
        fallo("leer estado DNS de prueba", "no se pudo leer la configuración original");
        return;
    }
    for (int i = 0; i < g_dns_inventario.n_items; i++) {
        char otro_guid[96], otro_provider[32];
        if (&g_dns_inventario.items[i] != src &&
            g_dns_inventario.items[i].accion == BS_ACT_DNS_SET &&
            dns_target_guid(g_dns_inventario.items[i].target, otro_guid, sizeof(otro_guid),
                            otro_provider, sizeof(otro_provider)) &&
            _stricmp(guid, otro_guid) == 0) {
            alternativa = &g_dns_inventario.items[i];
            break;
        }
    }
    if (alternativa) {
        bs_model conflicto;
        int r;
        bs_model_init(&conflicto);
        item_nuevo(&conflicto, BS_ACT_DNS_SET, BS_RIESGO_MODERADO, src->target, antes);
        item_nuevo(&conflicto, BS_ACT_DNS_SET, BS_RIESGO_MODERADO,
                   alternativa->target, antes);
        r = actions_apply(&conflicto, msg, sizeof(msg));
        if (r == 0 && strstr(msg, "un solo proveedor")) {
            ok("rechaza seleccionar dos proveedores para la misma interfaz");
        } else {
            fallo("rechaza seleccionar dos proveedores para la misma interfaz", msg);
        }
    }

    bs_model_init(&g_dns_cambio);
    it = item_nuevo(&g_dns_cambio, BS_ACT_DNS_SET, BS_RIESGO_MODERADO, src->target, antes);
    if (!it) {
        fallo("crear item DNS", "sin memoria");
        return;
    }
    if (actions_apply(&g_dns_cambio, msg, sizeof(msg)) != 1) {
        fallo("aplicar DNS de prueba", msg);
        if (actions_last_backup()[0]) actions_undo(msg, sizeof(msg));
        return;
    }
    if (dns_read_state(guid, despues, sizeof(despues)) && strcmp(antes, despues) != 0)
        ok("configuración DNS cambió y fue verificada");
    else
        fallo("configuración DNS cambió y fue verificada", "no se observó el cambio");

    if (actions_undo(msg, sizeof(msg)) != 1)
        fallo("restaurar DNS original", msg);
    else if (dns_read_state(guid, despues, sizeof(despues)) && strcmp(antes, despues) == 0)
        ok("restauración DNS coincide con el estado previo");
    else
        fallo("restauración DNS coincide con el estado previo", "el respaldo no coincide");
}

static void probar_hosts(void)
{
    wchar_t path[MAX_PATH];
    UINT n;
    char name[96], msg[256];
    HANDLE h;
    const char marker[] = "\r\n# BootScope sandbox restore test\r\n";
    DWORD written = 0;
    unsigned long long antes, despues;

    printf("\n[7/9] HOSTS: copia byte a byte y restauración\n");
    n = GetSystemDirectoryW(path, MAX_PATH);
    if (!n || n + 25 >= MAX_PATH) {
        fallo("resolver archivo HOSTS", "ruta no disponible");
        return;
    }
    swprintf(path + n, MAX_PATH - n, L"\\drivers\\etc\\hosts");
    antes = hosts_hash(path);
    if (!antes) {
        fallo("leer HOSTS original", "el archivo no existe o no se pudo leer");
        return;
    }
    if (!hosts_snapshot("test-lab", name, sizeof(name), msg, sizeof(msg))) {
        fallo("crear copia HOSTS", msg);
        return;
    }
    h = CreateFileW(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE ||
        !WriteFile(h, marker, (DWORD)(sizeof(marker) - 1), &written, NULL) ||
        written != sizeof(marker) - 1) {
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        hosts_delete_snapshot(name);
        fallo("escribir marcador de prueba", "no se pudo modificar HOSTS en Sandbox");
        return;
    }
    CloseHandle(h);
    if (hosts_hash(path) == antes) {
        hosts_delete_snapshot(name);
        fallo("marcador de prueba", "el archivo no cambió");
        return;
    }
    if (!hosts_restore(name, msg, sizeof(msg))) {
        fallo("restaurar HOSTS", msg);
        return;
    }
    despues = hosts_hash(path);
    if (despues == antes) {
        ok("HOSTS volvió byte a byte al contenido original");
        hosts_delete_snapshot(name);
    } else {
        fallo("HOSTS volvió byte a byte al contenido original", "hash diferente; se conserva el respaldo");
    }
}

int main(void)
{
    const char *lab = getenv("BS_LAB");
    const char *usuario = getenv("USERNAME");

    printf("BootScope lab - motor de acciones\n");

    /* doble candado: solo corre en Windows Sandbox o con BS_LAB=1 explicito */
    if ((!lab || strcmp(lab, "1") != 0) &&
        (!usuario || _stricmp(usuario, "WDAGUtilityAccount") != 0)) {
        printf("\n  Este binario crea y borra servicios, toca autoinicios y RDP.\n");
        printf("  Solo debe correr dentro de Windows Sandbox o una VM.\n");
        printf("  Si es a proposito: defini la variable BS_LAB=1\n\n");
        return 3;
    }

    printf("admin=%d\n", bs_is_admin());
    if (!bs_is_admin()) {
        printf("RESULTADO: FALLO (se necesita administrador)\n");
        return 2;
    }

    probar_servicio();
    probar_autoinicio();
    probar_rdp();
    probar_registro();
    probar_tarea();
    probar_dns();
    probar_hosts();
    probar_respaldo();
    probar_historial_respaldos();

    printf("\nRESULTADO: %s (%d pruebas, %d fallos)\n",
           fallos ? "FALLO" : "PASS", pruebas, fallos);
    return fallos;
}


