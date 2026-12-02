/*
 * BootScope - tareas programadas (v0.9)
 *
 * Enumera con "schtasks /Query" (funciona sin administrador) y lee el XML de
 * cada tarea en C:\Windows\System32\Tasks para conocer estado y disparadores.
 * Habilitar/deshabilitar se hace con "schtasks /Change" y se verifica releyendo.
 *
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "sys.h"
#include "util.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAREAS_DIR L"C:\\Windows\\System32\\Tasks"

/* ------------------------------------------------------------------ */
static char *leer_archivo(const wchar_t *ruta)
{
    FILE *f;
    long n;
    unsigned char *buf;

    f = _wfopen(ruta, L"rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0 || n > 4 * 1024 * 1024) { fclose(f); return NULL; }

    buf = (unsigned char *)malloc((size_t)n + 2);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); fclose(f); return NULL; }
    fclose(f);
    buf[n] = 0;
    buf[n + 1] = 0;

    if (n > 2 && buf[0] == 0xFF && buf[1] == 0xFE) {
        int wl = (int)((n - 2) / 2);
        int cap = wl * 3 + 8;
        char *out = (char *)malloc((size_t)cap);
        if (!out) { free(buf); return NULL; }
        {
            int r = WideCharToMultiByte(CP_UTF8, 0, (const wchar_t *)(buf + 2), wl,
                                        out, cap - 1, NULL, NULL);
            out[r > 0 ? r : 0] = 0;
        }
        free(buf);
        return out;
    }
    return (char *)buf;
}

static int xml_bool(const char *xml, const char *tag, int def)
{
    char pat[48];
    const char *p;
    if (!xml) return def;
    snprintf(pat, sizeof(pat), "<%s>", tag);
    p = strstr(xml, pat);
    if (!p) return def;
    p += strlen(pat);
    if (!strncmp(p, "false", 5)) return 0;
    if (!strncmp(p, "true", 4)) return 1;
    return def;
}

static void xml_texto(const char *xml, const char *tag, char *dst, size_t n)
{
    char open[48], close[48];
    const char *p, *e;

    if (dst && n) dst[0] = 0;
    if (!xml || !dst) return;
    snprintf(open, sizeof(open), "<%s>", tag);
    snprintf(close, sizeof(close), "</%s>", tag);
    p = strstr(xml, open);
    if (!p) return;
    p += strlen(open);
    e = strstr(p, close);
    if (!e) return;
    {
        size_t len = (size_t)(e - p);
        if (len >= n) len = n - 1;
        memcpy(dst, p, len);
        dst[len] = 0;
        bs_trim(dst);
    }
}

static void ruta_de_tarea(const char *nombre, wchar_t *dst, size_t n)
{
    wchar_t w[600];
    bs_w(nombre, w, 600);
    swprintf(dst, n, L"%ls%ls", TAREAS_DIR, w);
}

/* 1 habilitada, 0 deshabilitada, -1 desconocida */
int bs_tarea_estado(const char *nombre)
{
    wchar_t ruta[MAX_PATH * 2];
    char *xml;
    int r;

    if (!nombre || nombre[0] != '\\') return -1;
    ruta_de_tarea(nombre, ruta, MAX_PATH * 2);
    xml = leer_archivo(ruta);
    if (!xml) return -1;
    r = xml_bool(xml, "Enabled", 1) ? 1 : 0;
    free(xml);
    return r;
}

int bs_tarea_cambiar(const char *nombre, int habilitar, char *msg, size_t msgsz)
{
    wchar_t wname[600], cmd[1400], sys[MAX_PATH];
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD code = 1;

    if (!nombre || nombre[0] != '\\') {
        snprintf(msg, msgsz, "nombre de tarea invalido");
        return 0;
    }
    bs_w(nombre, wname, 600);
    GetSystemDirectoryW(sys, MAX_PATH);
    swprintf(cmd, 1400, L"\"%ls\\schtasks.exe\" /Change /TN \"%ls\" %ls",
             sys, wname, habilitar ? L"/ENABLE" : L"/DISABLE");

    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    if (!CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW,
                        NULL, NULL, &si, &pi)) {
        snprintf(msg, msgsz, "no se pudo ejecutar schtasks (%lu)", GetLastError());
        return 0;
    }
    WaitForSingleObject(pi.hProcess, 20000);
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    if (code != 0) {
        snprintf(msg, msgsz, "schtasks devolvio %lu", code);
        return 0;
    }
    {
        int est = bs_tarea_estado(nombre);
        if (est == habilitar) {
            snprintf(msg, msgsz, "%s", habilitar ? "habilitada" : "deshabilitada");
            return 1;
        }
    }
    snprintf(msg, msgsz, "cambio no confirmado");
    return 0;
}

/* ------------------------------------------------------------------ */
static int es_telemetria(const char *nombre)
{
    static const char *lista[] = {
        "Application Experience\\ProgramDataUpdater",
        "Application Experience\\Microsoft Compatibility Appraiser",
        "Autochk\\Proxy",
        "Customer Experience Improvement Program\\Consolidator",
        "Feedback\\Siuf\\DmClient",
        "Windows Error Reporting\\QueueReporting",
        "Application Experience\\StartupAppTask"
    };
    for (size_t i = 0; i < sizeof(lista) / sizeof(lista[0]); i++)
        if (bs_ci_contains(nombre, lista[i])) return 1;
    return 0;
}

/* agrega el item solo si la tarea arranca en boot, logon o registro */
static void agregar_si_inicia(bs_model *m, const char *nombre)
{
    wchar_t ruta[MAX_PATH * 2];
    char *xml;
    int habilitada, boot, logon, reg;
    char cmd[300];
    bs_item *it;

    ruta_de_tarea(nombre, ruta, MAX_PATH * 2);

    /* schtasks puede listar la misma tarea varias veces: deduplicar */
    for (int i = 0; i < m->n_items; i++)
        if (m->items[i].cat == BS_CAT_INICIO && strcmp(m->items[i].target, nombre) == 0)
            return;

    xml = leer_archivo(ruta);
    if (!xml) return;

    habilitada = xml_bool(xml, "Enabled", 1);
    boot  = strstr(xml, "<BootTrigger") != NULL;
    logon = strstr(xml, "<LogonTrigger") != NULL;
    reg   = strstr(xml, "<RegistrationTrigger") != NULL;
    if (!boot && !logon && !reg) { free(xml); return; }

    xml_texto(xml, "Command", cmd, sizeof(cmd));
    free(xml);

    {
        const char *barra = strrchr(nombre, '\\');
        it = bs_add_item(m);
        if (!it) return;
        it->cat = BS_CAT_INICIO;
        snprintf(it->check_id, sizeof(it->check_id), "inicio.tarea");
        snprintf(it->titulo, sizeof(it->titulo), "%s", barra ? barra + 1 : nombre);
        snprintf(it->target, sizeof(it->target), "%s", nombre);
        snprintf(it->estado, sizeof(it->estado), "%s",
                 habilitada ? "Habilitada" : "Deshabilitada");
        snprintf(it->metrica, sizeof(it->metrica), "%s",
                 boot ? "boot" : (logon ? "logon" : "registro"));
        snprintf(it->edad, sizeof(it->edad), "-");
        snprintf(it->detalle, sizeof(it->detalle), "%s  (%s)",
                 cmd[0] ? cmd : "tarea programada", nombre);
        snprintf(it->prev, sizeof(it->prev), "%s", habilitada ? "enabled" : "disabled");
        if (habilitada) {
            it->accion = BS_ACT_TAREA_DESHABILITAR;
            it->riesgo = BS_RIESGO_SEGURO;
            it->recomendado = es_telemetria(nombre) ? 1 : 0;
        } else {
            it->accion = BS_ACT_NINGUNA;
            it->riesgo = BS_RIESGO_NULO;
        }
    }
}

void tasks_collect(bs_model *m)
{
    FILE *f;
    char linea[2048];

    f = _popen("schtasks.exe /Query /FO CSV /NH", "r");
    if (!f) return;

    while (fgets(linea, sizeof(linea), f)) {
        char nombre[600];
        char *fin;
        size_t n;

        if (linea[0] != '"') continue;
        fin = strchr(linea + 1, '"');
        if (!fin) continue;
        n = (size_t)(fin - (linea + 1));
        if (n >= sizeof(nombre)) n = sizeof(nombre) - 1;
        memcpy(nombre, linea + 1, n);
        nombre[n] = 0;

        if (nombre[0] != '\\') continue;
        agregar_si_inicia(m, nombre);
    }
    _pclose(f);
}
