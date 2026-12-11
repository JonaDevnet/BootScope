/*
 * BootScope - orquestador de escaneo
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "scan.h"
#include "checks.h"
#include "history.h"
#include "tweaks.h"
#include "clean.h"
#include "integrations.h"
#include "dns_hosts.h"
#include "backups.h"
#include "../sys/sys.h"
#include "../sys/util.h"
#include <string.h>

/* cruza los impactos medidos (eventos 101/102/103) con los items del inventario */
static void asignar_impactos(bs_model *m)
{
    for (int i = 0; i < m->n_items; i++) {
        bs_item *it = &m->items[i];
        double mejor = 0.0;

        for (int k = 0; k < m->n_impactos; k++) {
            const bs_impacto *im = &m->impactos[k];
            int match = 0;

            if (im->ruta[0] &&
                (bs_ci_contains(it->detalle, im->ruta) ||
                 bs_ci_contains(it->target, im->ruta)))
                match = 1;
            else if (im->nombre[0] &&
                     (bs_ci_contains(it->detalle, im->nombre) ||
                      bs_ci_contains(it->target, im->nombre) ||
                      bs_ci_contains(it->titulo, im->nombre)))
                match = 1;

            if (match) {
                double s = (im->total_ms > 0 ? im->total_ms : im->degrad_ms) / 1000.0;
                if (im->total_ms > 0 && im->degrad_ms > 0)
                    s = im->degrad_ms / 1000.0;   /* lo que aporta de mas */
                if (s > mejor) mejor = s;
            }
        }
        it->impacto_s = mejor;
    }
}

void bs_scan(bs_model *m)
{
    bs_model_init(m);

    osinfo_collect(m);
    boot_collect(m);
    scm_collect(m);
    startup_collect(m);
    tasks_collect(m);
    net_collect(m);
    dns_collect(m);
    hosts_collect(m);
    remote_collect(m);
    tweaks_collect(m);
    clean_collect(m);
    integrations_collect(m);
    hw_collect(m);

    asignar_impactos(m);
    checks_analyze(m);
    boot_history_actualizar(m);
    backups_collect(m);
    score_compute(m);

    m->escaneado = 1;
    bs_now(m->escaneo_hora, sizeof(m->escaneo_hora));
}
