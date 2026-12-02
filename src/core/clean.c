/*
 * BootScope - limpieza de archivos (v0.10)
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "clean.h"
#include "../sys/util.h"
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char    *id;
    const char    *titulo;
    const char    *detalle;
    const wchar_t *ruta;      /* NULL = papelera */
    int            reciclador;
    int            servicio_wu; /* detener wuauserv mientras se borra */
} clean_target;

static const clean_target TARGETS[] = {
    { "clean.temp", "Temporales del usuario",
      "Archivos de %TEMP%. Se pueden borrar sin riesgo; algunos se regeneran.",
      NULL, 0, 0 },
    { "clean.wintemp", "Temporales de Windows",
      "Archivos de C:\\Windows\\Temp usados por instaladores.",
      L"C:\\Windows\\Temp", 0, 0 },
    { "clean.update", "Cache de Windows Update",
      "Descargas ya instaladas en SoftwareDistribution\\Download. Libera mucho espacio.",
      L"C:\\Windows\\SoftwareDistribution\\Download", 0, 1 },
    { "clean.dumps", "Volcados de fallos",
      "Minivolcados de C:\\Windows\\Minidump. No afecta al sistema.",
      L"C:\\Windows\\Minidump", 0, 0 },
    { "clean.reciclador", "Papelera de reciclaje",
      "Vacia la papelera de todos los discos.",
      NULL, 1, 0 }
};

/* ------------------------------------------------------------------ */
static unsigned long long tam_dir(const wchar_t *dir)
{
    WIN32_FIND_DATAW fd;
    wchar_t patron[MAX_PATH * 2];
    unsigned long long total = 0;
    HANDLE h;

    swprintf(patron, MAX_PATH * 2, L"%ls\\*", dir);
    h = FindFirstFileW(patron, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            wchar_t sub[MAX_PATH * 2];
            swprintf(sub, MAX_PATH * 2, L"%ls\\%ls", dir, fd.cFileName);
            total += tam_dir(sub);
        } else {
            total += ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return total;
}

static void borrar_contenido(const wchar_t *dir, unsigned long long *bytes)
{
    WIN32_FIND_DATAW fd;
    wchar_t patron[MAX_PATH * 2];
    HANDLE h;

    swprintf(patron, MAX_PATH * 2, L"%ls\\*", dir);
    h = FindFirstFileW(patron, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        wchar_t full[MAX_PATH * 2];
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L"..")) continue;
        swprintf(full, MAX_PATH * 2, L"%ls\\%ls", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            borrar_contenido(full, bytes);
            RemoveDirectoryW(full);
        } else {
            if (DeleteFileW(full))
                *bytes += ((unsigned long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        }
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static unsigned long long tam_papelera(void)
{
    SHQUERYRBINFO info;
    memset(&info, 0, sizeof(info));
    info.cbSize = sizeof(info);
    if (SHQueryRecycleBinW(NULL, &info) == S_OK)
        return (unsigned long long)(info.i64Size > 0 ? info.i64Size : 0);
    return 0;
}

static void fmt_bytes(unsigned long long b, char *dst, size_t n)
{
    if (b >= 1024ULL * 1024ULL * 1024ULL)
        snprintf(dst, n, "%.2f GB", (double)b / (1024.0 * 1024.0 * 1024.0));
    else if (b >= 1024ULL * 1024ULL)
        snprintf(dst, n, "%.1f MB", (double)b / (1024.0 * 1024.0));
    else
        snprintf(dst, n, "%.0f KB", (double)b / 1024.0);
}

static int wu_servicio(int parar)
{
    SC_HANDLE scm, h;
    SERVICE_STATUS st;
    int ok = 0;

    scm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!scm) return 0;
    h = OpenServiceW(scm, L"wuauserv",
                     parar ? (SERVICE_STOP | SERVICE_QUERY_STATUS)
                           : (SERVICE_START | SERVICE_QUERY_STATUS));
    if (h) {
        if (parar) {
            ok = ControlService(h, SERVICE_CONTROL_STOP, &st) ? 1 : 0;
            Sleep(800);
        } else {
            ok = StartServiceW(h, 0, NULL) ? 1 : 1;   /* ya iniciado tambien vale */
        }
        CloseServiceHandle(h);
    }
    CloseServiceHandle(scm);
    return ok;
}

/* ------------------------------------------------------------------ */
void clean_collect(bs_model *m)
{
    for (size_t i = 0; i < sizeof(TARGETS) / sizeof(TARGETS[0]); i++) {
        const clean_target *t = &TARGETS[i];
        wchar_t ruta[MAX_PATH * 2];
        unsigned long long bytes;
        char tam[48];
        bs_item *it;

        if (t->reciclador) {
            bytes = tam_papelera();
        } else if (t->ruta) {
            swprintf(ruta, MAX_PATH * 2, L"%ls", t->ruta);
            bytes = tam_dir(ruta);
        } else {
            wchar_t tmp[MAX_PATH];
            DWORD n = GetTempPathW(MAX_PATH, tmp);
            if (!n) continue;
            bytes = tam_dir(tmp);
        }

        fmt_bytes(bytes, tam, sizeof(tam));

        it = bs_add_item(m);
        if (!it) return;
        it->cat = BS_CAT_LIMPIEZA;
        snprintf(it->check_id, sizeof(it->check_id), "%s", t->id);
        snprintf(it->titulo, sizeof(it->titulo), "%s", t->titulo);
        snprintf(it->detalle, sizeof(it->detalle), "%s", t->detalle);
        snprintf(it->metrica, sizeof(it->metrica), "%s", tam);
        snprintf(it->edad, sizeof(it->edad), "-");
        snprintf(it->target, sizeof(it->target), "%s", t->id);

        if (bytes == 0) {
            snprintf(it->estado, sizeof(it->estado), "Vacio");
            it->accion = BS_ACT_NINGUNA;
            it->riesgo = BS_RIESGO_NULO;
        } else {
            snprintf(it->estado, sizeof(it->estado), "Por limpiar");
            it->accion = BS_ACT_LIMPIAR;
            it->riesgo = BS_RIESGO_ALTO;   /* fuerza confirmacion */
            it->recomendado = 0;
        }
    }
}

int clean_ejecutar(const char *id, char *msg, size_t msgsz)
{
    const clean_target *t = NULL;

    for (size_t i = 0; i < sizeof(TARGETS) / sizeof(TARGETS[0]); i++)
        if (!strcmp(TARGETS[i].id, id)) { t = &TARGETS[i]; break; }

    if (!t) {
        snprintf(msg, msgsz, "objetivo de limpieza desconocido");
        return 0;
    }

    if (t->reciclador) {
        HRESULT hr = SHEmptyRecycleBinW(NULL, NULL,
                                        SHERB_NOCONFIRMATION | SHERB_NOPROGRESSUI);
        if (hr == S_OK || hr == S_FALSE) {
            snprintf(msg, msgsz, "papelera vaciada");
            return 1;
        }
        snprintf(msg, msgsz, "no se pudo vaciar la papelera (0x%08lX)", (unsigned long)hr);
        return 0;
    }

    {
        wchar_t ruta[MAX_PATH * 2];
        unsigned long long bytes = 0, antes;

        if (t->ruta) {
            swprintf(ruta, MAX_PATH * 2, L"%ls", t->ruta);
        } else {
            DWORD n = GetTempPathW(MAX_PATH, ruta);
            if (!n) {
                snprintf(msg, msgsz, "no se pudo obtener %%TEMP%%");
                return 0;
            }
        }

        antes = tam_dir(ruta);
        if (t->servicio_wu) wu_servicio(1);
        borrar_contenido(ruta, &bytes);
        if (t->servicio_wu) wu_servicio(0);

        {
            char tam[48];
            if (bytes == 0) bytes = antes;
            fmt_bytes(bytes, tam, sizeof(tam));
            snprintf(msg, msgsz, "%s liberados", tam);
        }
        return 1;
    }
}
