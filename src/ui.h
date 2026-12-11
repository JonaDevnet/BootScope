/*
 * BootScope - interfaz
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#ifndef BS_UI_H
#define BS_UI_H

#include "nuklear.h"
#include "app.h"

#define BS_TAB_RESUMEN  0
#define BS_TAB_COUNT    (BS_CAT_COUNT + 1)

typedef struct {
    int  tab;
    int  fila_sel;          /* id del item cuyo detalle se muestra */
    int  pedir_escaneo;
    int  pedir_aplicar;
    int  pedir_exportar;
    int  pedir_recomendados;
    int  pedir_deshacer;
    int  ver_plan;          /* muestra el plan antes de aplicar */
    int  ver_respaldos;     /* muestra el historial de respaldos */
    int  confirmar_restaurar;
    int  pedir_restaurar;
    char respaldo_sel[96];
    int  perfil;            /* 0 conservador, 1 balanceado, 2 agresivo */
    int  filtro;            /* 0 todos, 1 privacidad, 2 sistema, 3 explorador, 4 gaming, 5 integraciones */
    char busqueda[64];      /* filtro de texto de la tabla */
    char mensaje[256];
    int  mensaje_error;
} bs_ui;

void ui_init_style(struct nk_context *ctx);
void ui_set_fonts(const struct nk_user_font *medium, const struct nk_user_font *large);
void ui_draw(struct nk_context *ctx, bs_model *m, bs_ui *ui);

#endif /* BS_UI_H */

