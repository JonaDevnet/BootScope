/*
 * BootScope - historial de arranques (v0.7)
 *
 * Guarda un registro por arranque en %LOCALAPPDATA%\BootScope\history.tsv
 * para poder mostrar tendencia y comparar antes/despues de un cambio.
 *
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "history.h"
#include "../sys/util.h"
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void ruta_historial(char *dst, size_t dstsz)
{
    const char *local = getenv("LOCALAPPDATA");
    if (local && local[0]) {
        snprintf(dst, dstsz, "%s\\BootScope\\history.tsv", local);
    } else {
        snprintf(dst, dstsz, "bootscope-history.tsv");
    }
}

static void crear_carpeta(void)
{
    const char *local = getenv("LOCALAPPDATA");
    wchar_t w[512];
    if (!local || !local[0]) return;
    bs_w(local, w, 512);
    {
        wchar_t sub[600];
        swprintf(sub, 600, L"%ls\\BootScope", w);
        CreateDirectoryW(sub, NULL);
    }
}

static long long epoch_arranque(void)
{
    FILETIME ft;
    ULARGE_INTEGER u;
    GetSystemTimeAsFileTime(&ft);
    u.LowPart = ft.dwLowDateTime;
    u.HighPart = ft.dwHighDateTime;
    /* 100ns desde 1601 -> segundos unix */
    return (long long)(u.QuadPart / 10000000ULL) - 11644473600LL -
           (long long)bs_uptime_s();
}

int boot_history_cargar(bs_boot_reg *v, int max)
{
    char ruta[MAX_PATH * 2];
    FILE *f;
    char linea[256];
    int n = 0;

    ruta_historial(ruta, sizeof(ruta));
    f = fopen(ruta, "rb");
    if (!f) return 0;
    while (n < max && fgets(linea, sizeof(linea), f)) {
        long long id;
        char fecha[24];
        double fi, wi, to;
        if (linea[0] == '#') continue;
        if (sscanf(linea, "%lld\t%23[^\t]\t%lf\t%lf\t%lf", &id, fecha, &fi, &wi, &to) != 5)
            continue;
        v[n].boot_id = id;
        snprintf(v[n].fecha, sizeof(v[n].fecha), "%s", fecha);
        v[n].firmware_s = fi;
        v[n].windows_s = wi;
        v[n].total_s = to;
        n++;
    }
    fclose(f);
    return n;
}

int boot_history_guardar(const bs_boot_reg *v, int n)
{
    char ruta[MAX_PATH * 2];
    FILE *f;

    ruta_historial(ruta, sizeof(ruta));
    crear_carpeta();
    f = fopen(ruta, "wb");
    if (!f) return 0;
    fprintf(f, "# bootscope history 1\n");
    for (int i = 0; i < n; i++) {
        fprintf(f, "%lld\t%s\t%.2f\t%.2f\t%.2f\n",
                v[i].boot_id, v[i].fecha, v[i].firmware_s, v[i].windows_s, v[i].total_s);
    }
    fclose(f);
    return 1;
}

static int cmp_double(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x < y) ? -1 : (x > y) ? 1 : 0;
}

void boot_history_actualizar(bs_model *m)
{
    long long id;
    double total;
    int encontrado = -1;

    m->n_hist = boot_history_cargar(m->hist, BS_MAX_HIST);

    if (!m->boot.valido) return;
    total = m->boot.firmware_s + m->boot.kernel_desktop_s;
    if (total < 5.0) return;   /* medicion incompleta */

    id = epoch_arranque();

    /* el mismo arranque reescaneado: actualizar en vez de duplicar */
    for (int i = 0; i < m->n_hist; i++) {
        if (llabs(m->hist[i].boot_id - id) < 180) {
            encontrado = i;
            break;
        }
    }

    if (encontrado >= 0) {
        m->hist[encontrado].firmware_s = m->boot.firmware_s;
        m->hist[encontrado].windows_s = m->boot.kernel_desktop_s;
        m->hist[encontrado].total_s = total;
        if (m->boot.medido_fecha[0])
            snprintf(m->hist[encontrado].fecha, sizeof(m->hist[encontrado].fecha),
                     "%s", m->boot.medido_fecha);
    } else {
        if (m->n_hist >= BS_MAX_HIST) {
            memmove(&m->hist[0], &m->hist[1], (size_t)(BS_MAX_HIST - 1) * sizeof(bs_boot_reg));
            m->n_hist = BS_MAX_HIST - 1;
        }
        m->hist[m->n_hist].boot_id = id;
        m->hist[m->n_hist].firmware_s = m->boot.firmware_s;
        m->hist[m->n_hist].windows_s = m->boot.kernel_desktop_s;
        m->hist[m->n_hist].total_s = total;
        if (m->boot.medido_fecha[0])
            snprintf(m->hist[m->n_hist].fecha, sizeof(m->hist[m->n_hist].fecha),
                     "%s", m->boot.medido_fecha);
        else
            bs_now(m->hist[m->n_hist].fecha, sizeof(m->hist[m->n_hist].fecha));
        m->n_hist++;
        encontrado = m->n_hist - 1;
    }

    boot_history_guardar(m->hist, m->n_hist);

    /* estadisticas */
    if (m->n_hist > 0) {
        double *v = (double *)malloc((size_t)m->n_hist * sizeof(double));
        if (v) {
            for (int i = 0; i < m->n_hist; i++) v[i] = m->hist[i].total_s;
            qsort(v, (size_t)m->n_hist, sizeof(double), cmp_double);
            m->hist_mejor = v[0];
            m->hist_mediana = v[m->n_hist / 2];
            free(v);
        }
        m->hist_ultimo = m->hist[encontrado].total_s;
        if (encontrado > 0)
            m->hist_delta = m->hist_ultimo - m->hist[encontrado - 1].total_s;
        else
            m->hist_delta = 0.0;
    }
}
