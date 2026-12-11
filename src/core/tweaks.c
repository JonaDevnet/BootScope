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
    int            grupo;       /* 0 privacidad, 1 sistema, 2 explorador, 3 gaming */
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
      0, 1, NULL, BS_RIESGO_SEGURO, 1, 0 },

    { "priv.recall", "Desactivar Windows Recall",
      "Politica oficial DisableAIDataAnalysis: no guarda capturas para Recall. "
      "Si ya habia capturas, Windows las elimina. Reversible.",
      0, L"SOFTWARE\\Policies\\Microsoft\\Windows\\WindowsAI", L"DisableAIDataAnalysis",
      0, 1, NULL, BS_RIESGO_MODERADO, 1, 0 },

    { "priv.bing.start", "Quitar busqueda web del Inicio",
      "El menu Inicio busca solo en el equipo, sin resultados de Bing.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Search", L"BingSearchEnabled",
      0, 0, NULL, BS_RIESGO_SEGURO, 1, 0 },

    { "priv.search.highlights", "Quitar destacados de la busqueda",
      "La caja de busqueda deja de mostrar imagenes y sugerencias diarias.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\SearchSettings", L"IsDynamicSearchBoxEnabled",
      0, 0, NULL, BS_RIESGO_SEGURO, 1, 0 },

    { "priv.ads.settings", "Quitar sugerencias de Configuracion",
      "Configuracion deja de mostrar contenido y apps sugeridas.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\ContentDeliveryManager", L"SubscribedContent-338393Enabled",
      0, 0, NULL, BS_RIESGO_SEGURO, 1, 0 },

    { "priv.feedback", "Silenciar pedidos de opinion",
      "Windows deja de pedir comentarios con frecuencia.",
      1, L"Software\\Microsoft\\Siuf\\Rules", L"NumberOfSIUFInPeriod",
      0, 0, NULL, BS_RIESGO_SEGURO, 0, 0 },

    /* ---------- sistema ---------- */
    { "sys.backup.registro", "Activar respaldo del registro",
      "Windows guarda una copia del registro cada 10 dias. Viene desactivado desde 1803.",
      0, L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Configuration Manager",
      L"EnablePeriodicBackup",
      0, 1, NULL, BS_RIESGO_SEGURO, 1, 1 },

    /* ---------- explorador ---------- */
    { "exp.extensiones", "Mostrar extensiones de archivo",
      "El Explorador muestra .exe, .pdf, etc. Ayuda a detectar archivos disfrazados.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"HideFileExt",
      0, 0, NULL, BS_RIESGO_SEGURO, 1, 2 },

    { "exp.menus", "Menus mas rapidos",
      "Reduce la demora de los menus de 400 ms a 100 ms.",
      1, L"Control Panel\\Desktop", L"MenuShowDelay",
      1, 0, L"100", BS_RIESGO_SEGURO, 1, 2 },

    { "exp.acceso.recientes", "Quitar recientes del Acceso rapido",
      "El Explorador deja de listar archivos recientes.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", L"ShowRecent",
      0, 0, NULL, BS_RIESGO_SEGURO, 1, 2 },

    { "exp.acceso.frecuentes", "Quitar frecuentes del Acceso rapido",
      "El Explorador deja de listar carpetas frecuentes.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer", L"ShowFrequent",
      0, 0, NULL, BS_RIESGO_SEGURO, 1, 2 },

    { "exp.transparencia", "Desactivar transparencia",
      "Quita el efecto translucido del menu Inicio y la barra de tareas.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"EnableTransparency",
      0, 0, NULL, BS_RIESGO_SEGURO, 0, 2 },

    { "exp.reloj.segundos", "Reloj con segundos",
      "La barra de tareas muestra horas:minutos:segundos.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"ShowSecondsInSystemClock",
      0, 1, NULL, BS_RIESGO_SEGURO, 0, 2 },

    { "exp.compacto", "Modo compacto del Explorador",
      "Reduce el espacio entre elementos para ver mas filas.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"UseCompactMode",
      0, 1, NULL, BS_RIESGO_SEGURO, 0, 2 },

    { "exp.ads.explorer", "Quitar anuncios del Explorador",
      "El Explorador deja de mostrar avisos y sugerencias de sincronizacion.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"ShowSyncProviderNotifications",
      0, 0, NULL, BS_RIESGO_SEGURO, 1, 2 },

    { "exp.widgets.taskbar", "Ocultar icono de Widgets",
      "Quita el boton de Widgets de la barra de tareas. Reversible.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarDa",
      0, 0, NULL, BS_RIESGO_SEGURO, 0, 2 },

    { "exp.chat.taskbar", "Ocultar icono de Chat",
      "Quita el boton de Chat/Teams de la barra de tareas. Reversible.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Advanced", L"TaskbarMn",
      0, 0, NULL, BS_RIESGO_SEGURO, 0, 2 },

    /* ---------- gaming ---------- */
    { "game.dvr", "Desactivar Game DVR",
      "Apaga la grabacion en segundo plano de la Xbox Game Bar.",
      1, L"System\\GameConfigStore", L"GameDVR_Enabled",
      0, 0, NULL, BS_RIESGO_SEGURO, 1, 3 },

    { "game.captura", "Desactivar captura en segundo plano",
      "Complemento del anterior: no captura clips automaticamente.",
      1, L"Software\\Microsoft\\Windows\\CurrentVersion\\GameDVR", L"AppCaptureEnabled",
      0, 0, NULL, BS_RIESGO_SEGURO, 1, 3 },

    { "game.modo", "Desactivar modo juego",
      "Quita la prioridad automatica de juegos; algunos equipos rinden mejor asi.",
      1, L"Software\\Microsoft\\GameBar", L"AutoGameModeEnabled",
      0, 0, NULL, BS_RIESGO_SEGURO, 0, 3 }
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
                           const char *titulo, const char *detalle, bs_riesgo riesgo,
                           int grupo)
{
    DWORD tipo = servicio_inicio(nombre);
    bs_item *it;
    char u8[120];

    if (tipo == 0xFFFFFFFF) return;

    it = bs_add_item(m);
    if (!it) return;
    it->cat = BS_CAT_PRIVACIDAD;
    it->grupo = grupo;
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
        it->grupo = t->grupo;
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
                   BS_RIESGO_MODERADO, 0);

    tweak_servicio(m, L"dmwappushservice", "priv.svc.dmwappush",
                   "Desactivar WAP push (telemetria)",
                   "Servicio de gestion de dispositivos usado por el diagnostico. Reversible.",
                   BS_RIESGO_MODERADO, 0);

    tweak_servicio(m, L"SysMain", "sys.svc.sysmain",
                   "Desactivar SysMain (Superfetch)",
                   "Libera memoria y disco en algunos equipos; en HDD suele empeorar el arranque. "
                   "Medi antes y despues de aplicarlo.",
                   BS_RIESGO_MODERADO, 1);

    tweak_servicio(m, L"Spooler", "sys.svc.print",
                   "Desactivar cola de impresion",
                   "Apaga el servicio de impresion. No lo apliques si usas impresoras.",
                   BS_RIESGO_MODERADO, 1);

    tweak_servicio(m, L"Fax", "sys.svc.fax",
                   "Desactivar servicio Fax",
                   "Servicio de fax heredado. Seguro de deshabilitar en equipos sin modem.",
                   BS_RIESGO_SEGURO, 1);

    tweak_servicio(m, L"XboxGipSvc", "game.svc.xboxgip",
                   "Desactivar Xbox Input (XboxGipSvc)",
                   "Solo necesario para mandos Xbox. Reversible.",
                   BS_RIESGO_MODERADO, 3);

    tweak_servicio(m, L"XblAuthManager", "game.svc.xblauth",
                   "Desactivar autenticacion Xbox Live",
                   "Solo necesario para juegos de Xbox/Game Pass. Reversible.",
                   BS_RIESGO_MODERADO, 3);
}
