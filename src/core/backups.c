/*
 * BootScope - historial de respaldos
 *
 * Lee los archivos bootscope-backup-*.txt junto al ejecutable. Solo cuenta
 * lineas utiles y hosts; no interpreta ni aplica nada.
 *
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "backups.h"
#include "../sys/util.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int cmp_backup(const void *a, const void *b)
{
    const bs_backup *x = (const bs_backup *)a;
    const bs_backup *y = (const bs_backup *)b;
    return strcmp(y->nombre, x->nombre);   /* mas nuevo primero */
}

static void fecha_desde_nombre(const char *nombre, char *out, size_t outsz)
{
    const char *p = nombre + 17;   /* bootscope-backup- */
    if (!out || !outsz) return;
    out[0] = 0;
    if (strlen(p) < 15) return;
    snprintf(out, outsz, "%.4s-%.2s-%.2s %.2s:%.2s:%.2s",
             p, p + 4, p + 6, p + 9, p + 11, p + 13);
}

static void contar_lineas(const wchar_t *ruta, bs_backup *b)
{
    FILE *f = _wfopen(ruta, L"rb");
    char linea[600];

    if (!f) return;
    while (fgets(linea, sizeof(linea), f)) {
        char *p = linea;
        while (*p == ' ' || *p == '\t') p++;
        if (!*p || *p == '\n' || *p == '\r' || *p == '#') continue;
        b->cambios++;
        if (!strncmp(p, "hosts\t", 6)) b->hosts++;
    }
    fclose(f);
}

void backups_collect(bs_model *m)
{
    wchar_t exe[MAX_PATH], patron[MAX_PATH + 32], *barra;
    WIN32_FIND_DATAW fd;
    HANDLE h;
    bs_backup tmp[BS_MAX_BACKUPS];
    int n = 0;

    if (!m) return;
    m->n_backups = 0;
    if (!GetModuleFileNameW(NULL, exe, MAX_PATH)) return;
    barra = wcsrchr(exe, L'\\');
    if (!barra) return;
    *barra = 0;
    swprintf(patron, MAX_PATH + 32, L"%ls\\bootscope-backup-*.txt", exe);
    h = FindFirstFileW(patron, &fd);
    if (h == INVALID_HANDLE_VALUE) return;

    memset(tmp, 0, sizeof(tmp));
    do {
        wchar_t full[MAX_PATH * 2];
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (n >= BS_MAX_BACKUPS) break;

        bs_u8(fd.cFileName, tmp[n].nombre, sizeof(tmp[n].nombre));
        fecha_desde_nombre(tmp[n].nombre, tmp[n].fecha, sizeof(tmp[n].fecha));
        tmp[n].bytes = ((long long)fd.nFileSizeHigh << 32) | fd.nFileSizeLow;
        swprintf(full, MAX_PATH * 2, L"%ls\\%ls", exe, fd.cFileName);
        contar_lineas(full, &tmp[n]);
        n++;
    } while (FindNextFileW(h, &fd));
    FindClose(h);

    qsort(tmp, (size_t)n, sizeof(tmp[0]), cmp_backup);
    memcpy(m->backups, tmp, (size_t)n * sizeof(tmp[0]));
    m->n_backups = n;
}
