/*
 * BootScope - integraciones del menu contextual (v0.11)
 *
 * "Tomar posesión" y "Abrir con CMD" via verbos de shell en HKLM\SOFTWARE\Classes.
 * Se pueden quitar con el mismo motor (RegDeleteTree).
 *
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "integrations.h"
#include "../sys/util.h"
#include <windows.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char    *id;
    const char    *titulo;
    const char    *detalle;
    const wchar_t *clave1;   /* ruta relativa a HKLM\SOFTWARE\Classes (obligatoria) */
    const wchar_t *clave2;   /* opcional (carpetas / archivos) */
    const wchar_t *verbo;
    const wchar_t *comando;
} integracion;

static const integracion ITEMS[] = {
    { "int.takeown",
      "Tomar posesión (clic derecho)",
      "Agrega 'Tomar posesion' al menu contextual de archivos y carpetas: " \
      "toma propiedad y da control total a Administradores.",
      L"*\\shell\\BootScopeTakeOwn",
      L"Directory\\shell\\BootScopeTakeOwn",
      L"Tomar posesion",
      L"cmd.exe /c takeown /f \"%1\" && icacls \"%1\" /grant *S-1-5-32-544:F" },

    { "int.cmd",
      "Abrir carpeta con CMD",
      "Agrega 'Abrir con CMD' al menu de carpetas, abriendo la consola en esa ruta.",
      L"Directory\\shell\\BootScopeCmd",
      NULL,
      L"Abrir con CMD",
      L"cmd.exe /k cd /d \"%1\"" }
};

#define CLASES L"SOFTWARE\\Classes\\"

/* ------------------------------------------------------------------ */
static int crear_verbo(const wchar_t *clave, const wchar_t *verbo, const wchar_t *cmd)
{
    wchar_t ruta[800], sub[900];
    HKEY k, kc;
    LONG r;
    DWORD uno = 1;

    swprintf(ruta, 800, L"%ls%ls", CLASES, clave);
    r = RegCreateKeyExW(HKEY_LOCAL_MACHINE, ruta, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL);
    if (r != ERROR_SUCCESS) return 0;

    RegSetValueExW(k, L"MUIVerb", 0, REG_SZ, (const BYTE *)verbo,
                   (DWORD)((wcslen(verbo) + 1) * sizeof(wchar_t)));
    RegSetValueExW(k, L"HasLUAShield", 0, REG_SZ, (const BYTE *)L"",
                   (DWORD)(sizeof(wchar_t)));
    RegCloseKey(k);

    swprintf(sub, 900, L"%ls\\command", ruta);
    r = RegCreateKeyExW(HKEY_LOCAL_MACHINE, sub, 0, NULL, 0, KEY_WRITE, NULL, &kc, NULL);
    if (r != ERROR_SUCCESS) return 0;
    RegSetValueExW(kc, NULL, 0, REG_SZ, (const BYTE *)cmd,
                   (DWORD)((wcslen(cmd) + 1) * sizeof(wchar_t)));
    RegCloseKey(kc);
    (void)uno;
    return 1;
}

static int borrar_verbo(const wchar_t *clave)
{
    wchar_t ruta[800];
    swprintf(ruta, 800, L"%ls%ls", CLASES, clave);
    return RegDeleteTreeW(HKEY_LOCAL_MACHINE, ruta) == ERROR_SUCCESS;
}

static int verbo_ok(const wchar_t *clave, const wchar_t *cmd)
{
    wchar_t ruta[900], leido[600];
    HKEY k;
    DWORD tipo = 0, sz = sizeof(leido);

    swprintf(ruta, 900, L"%ls%ls\\command", CLASES, clave);
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, ruta, 0, KEY_READ, &k) != ERROR_SUCCESS)
        return 0;
    if (RegQueryValueExW(k, NULL, NULL, &tipo, (LPBYTE)leido, &sz) != ERROR_SUCCESS) {
        RegCloseKey(k);
        return 0;
    }
    RegCloseKey(k);
    return tipo == REG_SZ && wcscmp(leido, cmd) == 0;
}

static const integracion *buscar(const char *id)
{
    for (size_t i = 0; i < sizeof(ITEMS) / sizeof(ITEMS[0]); i++)
        if (!strcmp(ITEMS[i].id, id)) return &ITEMS[i];
    return NULL;
}

int integracion_existe(const char *id)
{
    const integracion *t = buscar(id);
    wchar_t ruta[900];
    HKEY k;
    int ok;

    if (!t) return 0;
    swprintf(ruta, 900, L"%ls%ls", CLASES, t->clave1);
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, ruta, 0, KEY_READ, &k) != ERROR_SUCCESS)
        return 0;
    RegCloseKey(k);
    ok = verbo_ok(t->clave1, t->comando);
    return ok;
}

int integracion_aplicar(const char *id, char *msg, size_t msgsz)
{
    const integracion *t = buscar(id);
    int ok = 1;

    if (!t) {
        snprintf(msg, msgsz, "integracion desconocida");
        return 0;
    }
    if (integracion_existe(id)) {
        snprintf(msg, msgsz, "ya aplicado");
        return 1;
    }

    if (!crear_verbo(t->clave1, t->verbo, t->comando)) ok = 0;
    if (ok && t->clave2 && !crear_verbo(t->clave2, t->verbo, t->comando)) ok = 0;

    if (ok && verbo_ok(t->clave1, t->comando)) {
        snprintf(msg, msgsz, "agregado al menu contextual");
        return 1;
    }
    snprintf(msg, msgsz, "no se pudo crear el verbo");
    return 0;
}

int integracion_quitar(const char *id, char *msg, size_t msgsz)
{
    const integracion *t = buscar(id);
    int ok = 1;

    if (!t) {
        snprintf(msg, msgsz, "integracion desconocida");
        return 0;
    }
    if (!borrar_verbo(t->clave1)) ok = 0;
    if (t->clave2) borrar_verbo(t->clave2);

    if (integracion_existe(id)) {
        snprintf(msg, msgsz, "no se pudo quitar");
        return 0;
    }
    snprintf(msg, msgsz, "%s", ok ? "quitado del menu" : "quitado parcialmente");
    return 1;
}

void integrations_collect(bs_model *m)
{
    for (size_t i = 0; i < sizeof(ITEMS) / sizeof(ITEMS[0]); i++) {
        const integracion *t = &ITEMS[i];
        int existe = integracion_existe(t->id);
        bs_item *it = bs_add_item(m);

        if (!it) return;
        it->cat = BS_CAT_PRIVACIDAD;
        it->grupo = 4;
        snprintf(it->check_id, sizeof(it->check_id), "%s", t->id);
        snprintf(it->titulo, sizeof(it->titulo), "%s", t->titulo);
        snprintf(it->detalle, sizeof(it->detalle), "%s", t->detalle);
        snprintf(it->target, sizeof(it->target), "%s", t->id);
        snprintf(it->metrica, sizeof(it->metrica), "menu");
        snprintf(it->edad, sizeof(it->edad), "-");

        if (existe) {
            snprintf(it->estado, sizeof(it->estado), "Aplicada");
            it->accion = BS_ACT_NINGUNA;
            it->riesgo = BS_RIESGO_NULO;
            snprintf(it->resultado, sizeof(it->resultado), "ya aplicado");
        } else {
            snprintf(it->estado, sizeof(it->estado), "Sin aplicar");
            it->accion = BS_ACT_VERBO_SHELL;
            it->riesgo = BS_RIESGO_SEGURO;
            it->recomendado = 0;
        }
    }
}
