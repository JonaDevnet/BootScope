/*
 * BootScope - catalogo de tweaks de privacidad (v0.8)
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "tweaks.h"
#include "../sys/util.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char    *id;
    const char    *titulo;
    const char    *detalle;
    int            hkcu;
    const wchar_t *sub;
    const wchar_t *nombre;
    int            tipo;        /* 0 = DWORD, 1 = SZ */
    DWORD          dword;
    const wchar_t *texto;
    bs_riesgo      riesgo;
    int            recomendado;
} tweak_reg;

static const tweak_reg CATALOGO[] = {
    { "priv.cortana", "Desactivar Cortana",
      "Politica oficial que apaga el asistente. Reversible.",
      0, L"SOFTWARE\\Policies\\Microsoft\\Windows\\Windows Search", L"AllowCortana",
      0, 0, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.copilot", "Desactivar Copilot",
      "Quita el boton de Copilot de la barra de tareas.",
      1, L"Software\\Policies\\Microsoft\\Windows\\WindowsCopilot", L"TurnOffWindowsCopilot",
      0, 1, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.widgets", "Desactivar Widgets",
      "Politica oficial AllowNewsAndInterests: apaga el panel de widgets.",
      0, L"SOFTWARE\\Policies\\Microsoft\\Dsh", L"AllowNewsAndInterests",
      0, 0, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.recomendaciones", "Quitar recomendaciones del Inicio",
      "El menu Inicio deja de sugerir apps y sitios.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"Start_IrisRecommendations",
      0, 0, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.consejos", "Desactivar consejos de Windows",
      "Evita las notificaciones de sugerencias del sistema.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SoftLandingEnabled",
      0, 0, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.apps.sugeridas", "Desactivar apps sugeridas",
      "No descarga ni sugiere aplicaciones automaticamente.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-338388Enabled",
      0, 0, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.historial", "Desactivar historial de actividad",
      "Deja de registrar que apps y documentos abriste.",
      0, L"SOFTWARE\\Policies\\Microsoft\\Windows\\System", L"EnableActivityFeed",
      0, 0, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.historial.subida", "No subir historial a la nube",
      "Complemento del anterior: no sincroniza actividades.",
      0, L"SOFTWARE\\Policies\\Microsoft\\Windows\\System", L"UploadUserActivities",
      0, 0, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.portapapeles", "Desactivar portapapeles en la nube",
      "El portapapeles no se sincroniza entre dispositivos.",
      0, L"SOFTWARE\\Policies\\Microsoft\\Windows\\System", L"AllowCrossDeviceClipboard",
      0, 0, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.busqueda.web", "Quitar resultados web de la busqueda",
      "El cuadro de busqueda solo muestra archivos locales.",
      1, L"Software\\Policies\\Microsoft\\Windows\\Explorer", L"DisableSearchBoxSuggestions",
      0, 1, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.edge.metricas", "Desactivar telemetria de Edge",
      "Politica de Edge: no envia metricas de uso.",
      0, L"SOFTWARE\\Policies\\Microsoft\\Edge", L"MetricsReportingEnabled",
      0, 0, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.office.telemetria", "Desactivar telemetria de Office",
      "Office 2016 o superior deja de enviar datos de diagnostico.",
      0, L"SOFTWARE\\Policies\\Microsoft\\Office\\16.0\\Common\\ClientTelemetry", L"SendTelemetry",
      0, 3, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.publicidad", "Desactivar ID de publicidad",
      "Las apps no pueden usar un identificador para anunciarte.",
      0, L"SOFTWARE\\Policies\\Microsoft\\Windows\\AdvertisingInfo", L"DisabledByGroupPolicy",
      0, 1, NULL, BS_RIESGO_SEGURO, 1 },

    { "priv.errores", "Desactivar informes de errores",
      "Windows deja de enviar reportes de fallos a Microsoft.",
      0, L"SOFTWARE\\Microsoft\\Windows\\Windows Error Reporting", L"Disabled",
      0, 1, NULL, BS_RIESGO_SEGURO, 1 }
};

static const char *texto_inicio(DWORD t)
{
    switch (t) {
    case SERVICE_AUTO_START:   return "auto";
    case SERVICE_DEMAND_START: return "manual";
    case SERVICE_DISABLED:     return "disabled";
    default:                   return "manual";
    }
}

static DWORD servicio_inicio(const wchar_t *nombre)
{
    SC_HANDLE scm, h;
    LPQUERY_SERVICE_CONFIGW cfg;
    DWORD need = 0, tipo = 0xFFFFFFFF;

    scm = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!scm) return 0xFFFFFFFF;
    h = OpenServiceW(scm, nombre, SERVICE_QUERY_CONFIG);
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

static void tweak_servicio(bs_model *m, const wchar_t *nombre, const char *check,
                           const char *titulo, const char *detalle, bs_riesgo riesgo)
{
    DWORD tipo = servicio_inicio(nombre);
    bs_item *it;
    char u8[120];

    if (tipo == 0xFFFFFFFF) return;

    it = bs_add_item(m);
    if (!it) return;
    it->cat = BS_CAT_PRIVACIDAD;
    snprintf(it->check_id, sizeof(it->check_id), "%s", check);
    snprintf(it->titulo, sizeof(it->titulo), "%s", titulo);
    snprintf(it->detalle, sizeof(it->detalle), "%s", detalle);
    bs_u8(nombre, u8, sizeof(u8));
    snprintf(it->target, sizeof(it->target), "%s", u8);
    snprintf(it->metrica, sizeof(it->metrica), "servicio");
    snprintf(it->edad, sizeof(it->edad), "-");

    if (tipo == SERVICE_DISABLED) {
        snprintf(it->estado, sizeof(it->estado), "Aplicado");
        it->accion = BS_ACT_NINGUNA;
        it->riesgo = BS_RIESGO_NULO;
        snprintf(it->resultado, sizeof(it->resultado), "ya aplicado");
    } else {
        snprintf(it->estado, sizeof(it->estado), "Sin aplicar");
        it->accion = BS_ACT_SERVICIO_DESHABILITAR;
        it->riesgo = riesgo;
        it->recomendado = 1;
        snprintf(it->prev, sizeof(it->prev), "%s", texto_inicio(tipo));
    }
}

void tweaks_collect(bs_model *m)
{
    for (size_t i = 0; i < sizeof(CATALOGO) / sizeof(CATALOGO[0]); i++) {
        const tweak_reg *t = &CATALOGO[i];
        HKEY root = t->hkcu ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE;
        HKEY raiz_leer = root;
        char actual[300], deseado[300];
        char sub_u8[400], nom_u8[200], target[700];
        bs_item *it;

        bs_reg_encoded(raiz_leer, t->sub, t->nombre, actual, sizeof(actual));

        if (t->tipo == 0) {
            snprintf(deseado, sizeof(deseado), "DWORD|%lu", (unsigned long)t->dword);
        } else {
            char u8[200];
            bs_u8(t->texto ? t->texto : L"", u8, sizeof(u8));
            snprintf(deseado, sizeof(deseado), "SZ|%s", u8);
        }

        bs_u8(t->sub, sub_u8, sizeof(sub_u8));
        bs_u8(t->nombre, nom_u8, sizeof(nom_u8));
        snprintf(target, sizeof(target), "%s|%s|%s",
                 t->hkcu ? "HKCU" : "HKLM", sub_u8, nom_u8);

        it = bs_add_item(m);
        if (!it) return;
        it->cat = BS_CAT_PRIVACIDAD;
        snprintf(it->check_id, sizeof(it->check_id), "%s", t->id);
        snprintf(it->titulo, sizeof(it->titulo), "%s", t->titulo);
        snprintf(it->detalle, sizeof(it->detalle), "%s", t->detalle);
        snprintf(it->target, sizeof(it->target), "%s", target);
        snprintf(it->metrica, sizeof(it->metrica), "%s", t->hkcu ? "HKCU" : "HKLM");
        snprintf(it->edad, sizeof(it->edad), "-");

        if (strcmp(actual, deseado) == 0) {
            snprintf(it->estado, sizeof(it->estado), "Aplicado");
            it->accion = BS_ACT_NINGUNA;
            it->riesgo = BS_RIESGO_NULO;
            snprintf(it->resultado, sizeof(it->resultado), "ya aplicado");
        } else {
            snprintf(it->estado, sizeof(it->estado), "Sin aplicar");
            it->accion = BS_ACT_REG_SET;
            it->riesgo = t->riesgo;
            it->recomendado = t->recomendado;
            snprintf(it->prev, sizeof(it->prev), "%s", actual);
            snprintf(it->nuevo, sizeof(it->nuevo), "%s", deseado);
        }
    }

    tweak_servicio(m, L"DiagTrack", "priv.svc.diagtrack",
                   "Desactivar telemetria (DiagTrack)",
                   "Servicio de telemetria de Windows. Deshabilitarlo reduce actividad en segundo plano; "
                   "algunas funciones de comentarios y diagnosticos dejan de funcionar.",
                   BS_RIESGO_MODERADO);

    tweak_servicio(m, L"dmwappushservice", "priv.svc.dmwappush",
                   "Desactivar WAP push (telemetria)",
                   "Servicio de gestion de dispositivos usado por el diagnostico. Reversible.",
                   BS_RIESGO_MODERADO);
}
