/*
 * BootScope - estado en memoria
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "app.h"
#include "sys/util.h"
#include <string.h>
#include <stdio.h>

const char *bs_version(void)
{
    static char v[32];
    if (!v[0])
        snprintf(v, sizeof(v), "%s", BS_VERSION);
    return v;
}

const char *bs_cat_nombre(bs_cat c)
{
    switch (c) {
    case BS_CAT_ARRANQUE:  return "Arranque";
    case BS_CAT_SERVICIOS: return "Servicios";
    case BS_CAT_INICIO:    return "Inicio";
    case BS_CAT_RED:       return "Red y remoto";
    case BS_CAT_PRIVACIDAD:return "Privacidad";
    case BS_CAT_LIMPIEZA:  return "Limpieza";
    case BS_CAT_HARDWARE:  return "Hardware";
    default:               return "?";
    }
}

const char *bs_riesgo_nombre(bs_riesgo r)
{
    switch (r) {
    case BS_RIESGO_NULO:     return "informativo";
    case BS_RIESGO_SEGURO:   return "seguro";
    case BS_RIESGO_MODERADO: return "moderado";
    case BS_RIESGO_ALTO:     return "alto";
    default:                 return "?";
    }
}

const char *bs_accion_texto(const bs_item *it)
{
    if (!it) return "?";
    switch (it->accion) {
    case BS_ACT_SERVICIO_MANUAL:        return "pasar a Manual";
    case BS_ACT_SERVICIO_DESHABILITAR:  return "deshabilitar";
    case BS_ACT_SERVICIO_DETENER:       return "detener";
    case BS_ACT_AUTOINICIO_DESHABILITAR:return "quitar del inicio";
    case BS_ACT_RDP_DESHABILITAR:       return "bloquear RDP";
    case BS_ACT_PROCESO_TERMINAR:       return "terminar proceso";
    case BS_ACT_REG_SET:                return "aplicar ajuste";
    case BS_ACT_TAREA_DESHABILITAR:     return "deshabilitar tarea";
    case BS_ACT_LIMPIAR:                return "limpiar (no reversible)";
    case BS_ACT_VERBO_SHELL:            return "agregar al menu";
    case BS_ACT_DNS_SET:                return "cambiar DNS (reversible)";
    case BS_ACT_HOSTS_EDIT:             return "respaldar y editar HOSTS";
    default:
        if (bs_ci_contains(it->resultado, "ya aplicado")) return "ya aplicado";
        return bs_ci_contains(it->resultado, "protegido") ? "protegido" : "solo aviso";
    }
}

int bs_item_es_revision(const bs_item *it)
{
    if (!it || it->accion == BS_ACT_DNS_SET || it->accion == BS_ACT_HOSTS_EDIT)
        return 0;
    return it->riesgo >= BS_RIESGO_MODERADO;
}

void bs_model_init(bs_model *m)
{
    memset(m, 0, sizeof(*m));
    m->puntaje = -1;
    snprintf(m->resumen, sizeof(m->resumen), "Sin escanear");
    for (int i = 0; i < BS_CAT_COUNT; i++)
        m->puntaje_cat[i] = -1;
}

bs_item *bs_add_item(bs_model *m)
{
    if (m->n_items >= BS_MAX_ITEMS)
        return NULL;
    bs_item *it = &m->items[m->n_items++];
    memset(it, 0, sizeof(*it));
    it->id = m->n_items;
    return it;
}
