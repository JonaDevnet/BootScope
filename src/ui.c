/*
 * BootScope - interfaz Nuklear sobre Win32/GDI
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "ui.h"
#include "sys/util.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BS_WIN_W 1280
#define BS_WIN_H 820
#define BS_SIDEBAR 224.0f
#define BS_HEADER  116.0f
#define BS_FOOTER   28.0f

/* ------------------------------------------------------------------ */
static const struct nk_color C_BG        = { 14, 17, 23, 255 };
static const struct nk_color C_BG_2      = { 18, 22, 30, 255 };
static const struct nk_color C_CARD      = { 24, 29, 39, 255 };
static const struct nk_color C_PANEL_2   = { 33, 39, 52, 255 };
static const struct nk_color C_PANEL_3   = { 43, 51, 67, 255 };
static const struct nk_color C_BORDER    = { 48, 57, 74, 255 };
static const struct nk_color C_TEXT      = { 232, 236, 244, 255 };
static const struct nk_color C_TEXT_DIM  = { 148, 158, 178, 255 };
static const struct nk_color C_ACCENT    = { 91, 140, 255, 255 };
static const struct nk_color C_ACCENT_H  = { 116, 160, 255, 255 };
static const struct nk_color C_ACCENT_D  = { 70, 112, 214, 255 };
static const struct nk_color C_ACCENT_BG = { 34, 49, 86, 255 };
static const struct nk_color C_OK        = { 61, 220, 151, 255 };
static const struct nk_color C_WARN      = { 255, 176, 32, 255 };
static const struct nk_color C_BAD       = { 255, 92, 92, 255 };

static const char *TABS[BS_TAB_COUNT] = {
    "Resumen", "Arranque", "Servicios", "Inicio", "Red y remoto",
    "Ajustes", "Limpieza", "Hardware"
};

static const struct nk_user_font *F_MD;
static const struct nk_user_font *F_LG;

static struct nk_style_button BTN_SOFT, BTN_PRIMARY, BTN_GHOST;
static struct nk_style_item CARD_PREV;

/* ------------------------------------------------------------------ */
void ui_set_fonts(const struct nk_user_font *medium, const struct nk_user_font *large)
{
    F_MD = medium;
    F_LG = large;
}

static const char *clip(char *dst, size_t dstsz, const char *src, int maxchars)
{
    size_t n;
    if (!src) src = "";
    n = strlen(src);
    if ((int)n <= maxchars) {
        snprintf(dst, dstsz, "%s", src);
        return dst;
    }
    n = (size_t)maxchars;
    while (n > 0 && ((unsigned char)src[n] & 0xC0) == 0x80) n--;
    if (n + 4 > dstsz) n = dstsz - 4;
    memcpy(dst, src, n);
    memcpy(dst + n, "...", 4);
    return dst;
}

static struct nk_color riesgo_color(bs_riesgo r)
{
    switch (r) {
    case BS_RIESGO_ALTO:     return C_BAD;
    case BS_RIESGO_MODERADO: return C_WARN;
    case BS_RIESGO_SEGURO:   return C_OK;
    default:                 return C_TEXT_DIM;
    }
}

static struct nk_color estado_color(const char *s, bs_riesgo r)
{
    if (!s || !s[0]) return C_TEXT_DIM;
    if (bs_ci_contains(s, "Running") || bs_ci_contains(s, "Healthy") ||
        bs_ci_contains(s, "OK") || bs_ci_contains(s, "Activo") ||
        bs_ci_contains(s, "Habilitad") || bs_ci_contains(s, "Ya configurado"))
        return C_OK;
    if (bs_ci_contains(s, "Stopped") || bs_ci_contains(s, "Deshabilitad") ||
        bs_ci_contains(s, "solo aviso") || bs_ci_contains(s, "Nada"))
        return C_TEXT_DIM;
    return riesgo_color(r);
}

static struct nk_color puntaje_color(int p)
{
    if (p >= 80) return C_OK;
    if (p >= 55) return C_WARN;
    return C_BAD;
}

/* ------------------------------------------------------------------ */
static int push_font(struct nk_context *ctx, const struct nk_user_font *f)
{
    if (!f) return 0;
    nk_style_push_font(ctx, f);
    return 1;
}

static void pop_font(struct nk_context *ctx, int pushed)
{
    if (pushed) nk_style_pop_font(ctx);
}

static void label_lg(struct nk_context *ctx, const char *text, struct nk_color col)
{
    int p = push_font(ctx, F_LG);
    nk_label_colored(ctx, text, NK_TEXT_LEFT, col);
    pop_font(ctx, p);
}

static void label_md(struct nk_context *ctx, const char *text, struct nk_color col)
{
    int p = push_font(ctx, F_MD);
    nk_label_colored(ctx, text, NK_TEXT_LEFT, col);
    pop_font(ctx, p);
}

static void section_label(struct nk_context *ctx, const char *text)
{
    nk_layout_row_dynamic(ctx, 16, 1);
    nk_label_colored(ctx, text, NK_TEXT_LEFT, C_TEXT_DIM);
}

/* ------------------------------------------------------------------ */
void ui_init_style(struct nk_context *ctx)
{
    struct nk_color t[NK_COLOR_COUNT];
    t[NK_COLOR_TEXT]                    = C_TEXT;
    t[NK_COLOR_WINDOW]                  = C_BG;
    t[NK_COLOR_HEADER]                  = C_BG_2;
    t[NK_COLOR_BORDER]                  = C_BORDER;
    t[NK_COLOR_BUTTON]                  = C_PANEL_2;
    t[NK_COLOR_BUTTON_HOVER]            = C_PANEL_3;
    t[NK_COLOR_BUTTON_ACTIVE]           = C_BORDER;
    t[NK_COLOR_TOGGLE]                  = C_PANEL_2;
    t[NK_COLOR_TOGGLE_HOVER]            = C_PANEL_3;
    t[NK_COLOR_TOGGLE_CURSOR]           = C_ACCENT;
    t[NK_COLOR_SELECT]                  = C_PANEL_2;
    t[NK_COLOR_SELECT_ACTIVE]           = C_ACCENT_BG;
    t[NK_COLOR_SLIDER]                  = C_PANEL_2;
    t[NK_COLOR_SLIDER_CURSOR]           = C_ACCENT;
    t[NK_COLOR_SLIDER_CURSOR_HOVER]     = C_ACCENT_H;
    t[NK_COLOR_SLIDER_CURSOR_ACTIVE]    = C_ACCENT_D;
    t[NK_COLOR_PROPERTY]                = C_PANEL_2;
    t[NK_COLOR_EDIT]                    = C_PANEL_2;
    t[NK_COLOR_EDIT_CURSOR]             = C_ACCENT;
    t[NK_COLOR_COMBO]                   = C_PANEL_2;
    t[NK_COLOR_CHART]                   = C_PANEL_2;
    t[NK_COLOR_CHART_COLOR]             = C_ACCENT;
    t[NK_COLOR_CHART_COLOR_HIGHLIGHT]   = C_ACCENT_H;
    t[NK_COLOR_SCROLLBAR]               = C_BG_2;
    t[NK_COLOR_SCROLLBAR_CURSOR]        = C_PANEL_3;
    t[NK_COLOR_SCROLLBAR_CURSOR_HOVER]  = C_BORDER;
    t[NK_COLOR_SCROLLBAR_CURSOR_ACTIVE] = C_ACCENT;
    t[NK_COLOR_TAB_HEADER]              = C_BG_2;
    nk_style_from_table(ctx, t);

    ctx->style.window.padding          = nk_vec2(16, 14);
    ctx->style.window.group_padding    = nk_vec2(14, 12);
    ctx->style.window.spacing          = nk_vec2(8, 7);
    ctx->style.window.scrollbar_size   = nk_vec2(10, 10);
    ctx->style.window.border_color     = C_BORDER;
    ctx->style.window.border           = 0;
    ctx->style.window.rounding         = 10;
    ctx->style.window.group_border     = 1;
    ctx->style.window.group_border_color = C_BORDER;

    ctx->style.text.color              = C_TEXT;
    ctx->style.text.padding            = nk_vec2(0, 0);

    ctx->style.button.rounding         = 8;
    ctx->style.button.border           = 1.0f;
    ctx->style.button.border_color     = C_BORDER;
    ctx->style.button.padding          = nk_vec2(12, 7);
    ctx->style.button.text_normal      = C_TEXT;
    ctx->style.button.text_hover       = C_TEXT;
    ctx->style.button.text_active      = C_TEXT;
    ctx->style.button.text_background  = nk_rgba(0, 0, 0, 0);

    ctx->style.checkbox.border_color   = C_BORDER;
    ctx->style.checkbox.cursor_normal  = nk_style_item_color(C_PANEL_2);
    ctx->style.checkbox.cursor_hover   = nk_style_item_color(C_PANEL_3);
    ctx->style.checkbox.text_normal    = C_TEXT;

    ctx->style.progress.normal         = nk_style_item_color(C_PANEL_2);
    ctx->style.progress.cursor_normal  = nk_style_item_color(C_ACCENT);
    ctx->style.progress.cursor_hover   = nk_style_item_color(C_ACCENT_H);
    ctx->style.progress.cursor_active  = nk_style_item_color(C_ACCENT_D);
    ctx->style.progress.border_color   = C_BORDER;
    ctx->style.progress.rounding       = 6;

    ctx->style.edit.normal             = nk_style_item_color(C_PANEL_2);
    ctx->style.edit.hover              = nk_style_item_color(C_PANEL_3);
    ctx->style.edit.active             = nk_style_item_color(C_PANEL_2);
    ctx->style.edit.border_color       = C_BORDER;
    ctx->style.edit.border             = 1;
    ctx->style.edit.rounding           = 8;
    ctx->style.edit.padding            = nk_vec2(10, 6);
    ctx->style.edit.text_normal        = C_TEXT;
    ctx->style.edit.text_hover         = C_TEXT;
    ctx->style.edit.text_active        = C_TEXT;
    ctx->style.edit.cursor_normal      = C_ACCENT;
    ctx->style.edit.cursor_hover       = C_ACCENT_H;
    ctx->style.edit.selected_normal    = C_ACCENT_BG;
    ctx->style.edit.selected_text_normal = C_TEXT;

    ctx->style.selectable.normal          = nk_style_item_color(C_BG_2);
    ctx->style.selectable.hover           = nk_style_item_color(C_PANEL_2);
    ctx->style.selectable.pressed         = nk_style_item_color(C_PANEL_3);
    ctx->style.selectable.normal_active   = nk_style_item_color(C_ACCENT_BG);
    ctx->style.selectable.hover_active    = nk_style_item_color(C_ACCENT_BG);
    ctx->style.selectable.pressed_active  = nk_style_item_color(C_ACCENT_D);
    ctx->style.selectable.text_normal     = C_TEXT_DIM;
    ctx->style.selectable.text_hover      = C_TEXT;
    ctx->style.selectable.text_pressed    = C_TEXT;
    ctx->style.selectable.text_normal_active  = C_TEXT;
    ctx->style.selectable.text_hover_active   = C_TEXT;
    ctx->style.selectable.text_pressed_active = C_TEXT;
    ctx->style.selectable.rounding        = 8;
    ctx->style.selectable.padding         = nk_vec2(12, 8);

    ctx->style.window.header.normal       = nk_style_item_color(C_PANEL_2);
    ctx->style.window.header.hover        = nk_style_item_color(C_PANEL_3);
    ctx->style.window.header.active       = nk_style_item_color(C_PANEL_3);
    ctx->style.window.header.label_normal = C_TEXT;
    ctx->style.window.header.label_hover  = C_TEXT;
    ctx->style.window.header.label_active = C_TEXT;

    BTN_SOFT = ctx->style.button;
    BTN_SOFT.normal = nk_style_item_color(C_PANEL_2);
    BTN_SOFT.hover = nk_style_item_color(C_PANEL_3);
    BTN_SOFT.active = nk_style_item_color(C_BORDER);
    BTN_SOFT.border_color = C_BORDER;
    BTN_SOFT.text_normal = C_TEXT;
    BTN_SOFT.text_hover = C_TEXT;
    BTN_SOFT.text_active = C_TEXT;

    BTN_PRIMARY = BTN_SOFT;
    BTN_PRIMARY.normal = nk_style_item_color(C_ACCENT);
    BTN_PRIMARY.hover = nk_style_item_color(C_ACCENT_H);
    BTN_PRIMARY.active = nk_style_item_color(C_ACCENT_D);
    BTN_PRIMARY.border_color = C_ACCENT;
    BTN_PRIMARY.text_normal = nk_rgb(255, 255, 255);
    BTN_PRIMARY.text_hover = nk_rgb(255, 255, 255);
    BTN_PRIMARY.text_active = nk_rgb(255, 255, 255);

    BTN_GHOST = BTN_SOFT;
    BTN_GHOST.normal = nk_style_item_color(C_BG_2);
    BTN_GHOST.hover = nk_style_item_color(C_PANEL_2);
    BTN_GHOST.active = nk_style_item_color(C_PANEL_3);
    BTN_GHOST.border_color = C_BORDER;
    BTN_GHOST.text_normal = C_TEXT_DIM;
    BTN_GHOST.text_hover = C_TEXT;
    BTN_GHOST.text_active = C_TEXT;

    ctx->style.button = BTN_SOFT;
}

/* ------------------------------------------------------------------ */
static void window_bg(struct nk_context *ctx, struct nk_color col)
{
    CARD_PREV = ctx->style.window.fixed_background;
    ctx->style.window.fixed_background = nk_style_item_color(col);
}

static void window_bg_restore(struct nk_context *ctx)
{
    ctx->style.window.fixed_background = CARD_PREV;
}

static int card_begin(struct nk_context *ctx, const char *id, nk_flags flags)
{
    CARD_PREV = ctx->style.window.fixed_background;
    ctx->style.window.fixed_background = nk_style_item_color(C_CARD);
    if (!nk_group_begin(ctx, id, flags | NK_WINDOW_BORDER)) {
        ctx->style.window.fixed_background = CARD_PREV;
        return 0;
    }
    return 1;
}

static void card_end(struct nk_context *ctx)
{
    nk_group_end(ctx);
    ctx->style.window.fixed_background = CARD_PREV;
}

static void progress_colored(struct nk_context *ctx, nk_size *v, nk_size max,
                             struct nk_color col)
{
    struct nk_style_item old = ctx->style.progress.cursor_normal;
    ctx->style.progress.cursor_normal = nk_style_item_color(col);
    nk_progress(ctx, v, max, nk_false);
    ctx->style.progress.cursor_normal = old;
}

static void barra(struct nk_context *ctx, const char *nombre, double seg, double total)
{
    char txt[96];
    nk_size v;

    nk_layout_row_begin(ctx, NK_DYNAMIC, 16, 3);
    nk_layout_row_push(ctx, 0.36f);
    nk_label_colored(ctx, nombre, NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.44f);
    v = (nk_size)(total > 0.01 ? (seg / total) * 100.0 : 0);
    progress_colored(ctx, &v, 100, seg > 10.0 ? C_WARN : C_ACCENT);
    nk_layout_row_push(ctx, 0.20f);
    snprintf(txt, sizeof(txt), "%.1f s", seg);
    nk_label_colored(ctx, txt, NK_TEXT_RIGHT, seg > 10.0 ? C_WARN : C_TEXT);
    nk_layout_row_end(ctx);
}

/* ------------------------------------------------------------------ */
static void cabecera_tabla(struct nk_context *ctx)
{
    nk_layout_row_begin(ctx, NK_DYNAMIC, 22, 8);
    nk_layout_row_push(ctx, 0.050f); nk_label_colored(ctx, "", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.300f); nk_label_colored(ctx, "Componente", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.100f); nk_label_colored(ctx, "Estado", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.090f); nk_label_colored(ctx, "Dato", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.080f); nk_label_colored(ctx, "Impacto", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.080f); nk_label_colored(ctx, "Edad", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.100f); nk_label_colored(ctx, "Riesgo", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.200f); nk_label_colored(ctx, "Accion", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_end(ctx);
}

static struct nk_color impacto_color(double s)
{
    if (s >= 8.0) return C_BAD;
    if (s >= 3.0) return C_WARN;
    if (s > 0.0)  return C_ACCENT;
    return C_TEXT_DIM;
}

static void plan_cambio(const bs_item *it, char *out, size_t outsz)
{
    switch (it->accion) {
    case BS_ACT_SERVICIO_MANUAL:
        snprintf(out, outsz, "%s -> manual", it->prev[0] ? it->prev : "auto");
        break;
    case BS_ACT_SERVICIO_DESHABILITAR:
        snprintf(out, outsz, "%s -> deshabilitado", it->prev[0] ? it->prev : "auto");
        break;
    case BS_ACT_AUTOINICIO_DESHABILITAR:
        snprintf(out, outsz, "habilitado -> deshabilitado");
        break;
    case BS_ACT_RDP_DESHABILITAR:
        snprintf(out, outsz, "habilitado -> bloqueado");
        break;
    case BS_ACT_TAREA_DESHABILITAR:
        snprintf(out, outsz, "habilitada -> deshabilitada");
        break;
    case BS_ACT_REG_SET:
        snprintf(out, outsz, "%s -> %s",
                 it->prev[0] ? it->prev : "AUSENTE",
                 it->nuevo[0] ? it->nuevo : "?");
        break;
    case BS_ACT_DNS_SET: {
        const char *p = strrchr(it->target, '|');
        snprintf(out, outsz, "IPv4/IPv6 -> %s", p ? p + 1 : "DNS");
        break;
    }
    case BS_ACT_HOSTS_EDIT:
        snprintf(out, outsz, "copia -> Notepad");
        break;
    case BS_ACT_LIMPIAR:
        snprintf(out, outsz, "borrar (sin vuelta atras)");
        break;
    default:
        snprintf(out, outsz, "%s", bs_accion_texto(it));
        break;
    }
}

static int coincide(const bs_item *it, const char *q)
{
    if (!q || !q[0]) return 1;
    return bs_ci_contains(it->titulo, q) ||
           bs_ci_contains(it->detalle, q) ||
           bs_ci_contains(it->target, q) ||
           bs_ci_contains(it->check_id, q);
}

static void fila_item(struct nk_context *ctx, bs_model *m, bs_ui *ui, bs_item *it)
{
    char b1[240], b2[96], b3[32];
    int accionable = (it->accion != BS_ACT_NINGUNA);
    nk_bool sel = (ui->fila_sel == it->id) ? nk_true : nk_false;

    nk_layout_row_begin(ctx, NK_DYNAMIC, 30, 8);

    nk_layout_row_push(ctx, 0.050f);
    if (accionable) {
        nk_bool chk = it->seleccionado ? nk_true : nk_false;
        if (nk_checkbox_label(ctx, "", &chk)) {
            it->seleccionado = chk ? 1 : 0;
            ui->fila_sel = it->id;
        }
    } else {
        nk_label_colored(ctx, "-", NK_TEXT_CENTERED, C_TEXT_DIM);
    }

    nk_layout_row_push(ctx, 0.300f);
    if (nk_selectable_label(ctx, clip(b1, sizeof(b1), it->titulo, 44), NK_TEXT_LEFT, &sel)) {
        ui->fila_sel = it->id;
        if (accionable)
            it->seleccionado = it->seleccionado ? 0 : 1;
    }

    nk_layout_row_push(ctx, 0.100f);
    nk_label_colored(ctx, clip(b2, sizeof(b2), it->estado, 12), NK_TEXT_LEFT,
                     estado_color(it->estado, it->riesgo));
    nk_layout_row_push(ctx, 0.090f);
    nk_label(ctx, clip(b2, sizeof(b2), it->metrica, 10), NK_TEXT_LEFT);
    nk_layout_row_push(ctx, 0.080f);
    if (it->impacto_s > 0.0) {
        snprintf(b3, sizeof(b3), "%.1f s", it->impacto_s);
        nk_label_colored(ctx, b3, NK_TEXT_LEFT, impacto_color(it->impacto_s));
    } else {
        nk_label_colored(ctx, "-", NK_TEXT_LEFT, C_TEXT_DIM);
    }
    nk_layout_row_push(ctx, 0.080f);
    nk_label(ctx, clip(b2, sizeof(b2), it->edad, 9), NK_TEXT_LEFT);
    nk_layout_row_push(ctx, 0.100f);
    nk_label_colored(ctx, bs_riesgo_nombre(it->riesgo), NK_TEXT_LEFT,
                     riesgo_color(it->riesgo));
    nk_layout_row_push(ctx, 0.200f);
    if (it->aplicado == 1)
        nk_label_colored(ctx, it->resultado[0] ? it->resultado : "aplicado",
                         NK_TEXT_LEFT, C_OK);
    else if (it->aplicado < 0)
        nk_label_colored(ctx, clip(b2, sizeof(b2), it->resultado, 17), NK_TEXT_LEFT, C_BAD);
    else if (!accionable)
        nk_label_colored(ctx, bs_accion_texto(it), NK_TEXT_LEFT, C_TEXT_DIM);
    else if (it->seleccionado)
        nk_label_colored(ctx, bs_accion_texto(it), NK_TEXT_LEFT, C_ACCENT);
    else
        nk_label_colored(ctx, bs_accion_texto(it), NK_TEXT_LEFT, C_TEXT);

    nk_layout_row_end(ctx);
    (void)m;
}

static int cmp_items(const void *a, const void *b)
{
    const bs_item *x = *(const bs_item * const *)a;
    const bs_item *y = *(const bs_item * const *)b;

    if (x->impacto_s != y->impacto_s)
        return (x->impacto_s > y->impacto_s) ? -1 : 1;
    if (x->riesgo != y->riesgo)
        return (int)y->riesgo - (int)x->riesgo;
    return strcmp(x->titulo, y->titulo);
}

/* ------------------------------------------------------------------ */
static void metric_card(struct nk_context *ctx, const char *id, const char *titulo,
                        const char *valor, const char *pie, struct nk_color col)
{
    if (!card_begin(ctx, id, NK_WINDOW_NO_SCROLLBAR)) return;
    nk_layout_row_dynamic(ctx, 14, 1);
    nk_label_colored(ctx, titulo, NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_dynamic(ctx, 30, 1);
    label_lg(ctx, valor, col);
    nk_layout_row_dynamic(ctx, 16, 1);
    nk_label_colored(ctx, pie, NK_TEXT_LEFT, C_TEXT_DIM);
    card_end(ctx);
}

static void panel_score(struct nk_context *ctx, bs_model *m)
{
    char buf[240];
    nk_size v;

    nk_layout_row_dynamic(ctx, 72, 1);
    if (!card_begin(ctx, "score", NK_WINDOW_NO_SCROLLBAR)) return;
    nk_layout_row_begin(ctx, NK_DYNAMIC, 30, 3);
    nk_layout_row_push(ctx, 0.14f);
    if (m->puntaje >= 0) {
        snprintf(buf, sizeof(buf), "%d", m->puntaje);
        label_lg(ctx, buf, puntaje_color(m->puntaje));
    } else {
        label_lg(ctx, "--", C_TEXT_DIM);
    }
    nk_layout_row_push(ctx, 0.08f);
    nk_label_colored(ctx, "/100", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.78f);
    nk_label_colored(ctx,
        clip(buf, sizeof(buf), m->puntaje >= 0 ? m->resumen : "Sin analizar", 90),
        NK_TEXT_LEFT, C_TEXT);
    nk_layout_row_end(ctx);

    nk_layout_row_dynamic(ctx, 8, 1);
    v = m->puntaje > 0 ? (nk_size)m->puntaje : 0;
    progress_colored(ctx, &v, 100, m->puntaje >= 0 ? puntaje_color(m->puntaje) : C_PANEL_3);
    card_end(ctx);
}

static void panel_desglose(struct nk_context *ctx, bs_model *m)
{
    struct { const char *n; double v; } f[9];
    int k = 0;
    double maxv = 0.001;

    f[k].n = "Carga de Windows";           f[k++].v = m->boot.os_loader_s;
    f[k].n = "PnP / enumeracion";          f[k++].v = m->boot.pnp_init_s;
    f[k].n = "Drivers";                    f[k++].v = m->boot.driver_init_s;
    f[k].n = "Dispositivos";               f[k++].v = m->boot.devices_init_s;
    f[k].n = "Sesion (smss)";              f[k++].v = m->boot.smss_init_s;
    f[k].n = "Servicios criticos";         f[k++].v = m->boot.critical_services_s;
    f[k].n = "Perfil (maquina + usuario)"; f[k++].v = m->boot.machine_profile_s + m->boot.user_profile_s;
    f[k].n = "Explorer";                   f[k++].v = m->boot.explorer_init_s;
    f[k].n = "Post-arranque";              f[k++].v = m->boot.post_boot_s;

    for (int i = 0; i < k; i++)
        if (f[i].v > maxv) maxv = f[i].v;

    if (!card_begin(ctx, "desglose", NK_WINDOW_NO_SCROLLBAR)) return;
    nk_layout_row_dynamic(ctx, 20, 1);
    label_md(ctx, "Donde se va el tiempo", C_TEXT);
    nk_layout_row_dynamic(ctx, 12, 1);
    nk_label_colored(ctx, "Fase de Windows medida por el evento 100", NK_TEXT_LEFT, C_TEXT_DIM);
    for (int i = 0; i < k; i++)
        barra(ctx, f[i].n, f[i].v, maxv);
    card_end(ctx);
}

static void panel_historial(struct nk_context *ctx, bs_model *m)
{
    char buf[220];
    double maxv = 0.001;
    int desde;

    if (!card_begin(ctx, "historial", NK_WINDOW_NO_SCROLLBAR)) return;
    nk_layout_row_dynamic(ctx, 22, 1);
    label_md(ctx, "Historial de arranques", C_TEXT);
    if (m->n_hist <= 0) {
        nk_layout_row_dynamic(ctx, 18, 1);
        nk_label_colored(ctx, "Sin arranques medidos todavia.", NK_TEXT_LEFT, C_TEXT_DIM);
        card_end(ctx);
        return;
    }

    for (int i = 0; i < m->n_hist; i++)
        if (m->hist[i].total_s > maxv) maxv = m->hist[i].total_s;

    snprintf(buf, sizeof(buf), "Mediana %.1f s · mejor %.1f s · ultimo %.1f s",
             m->hist_mediana, m->hist_mejor, m->hist_ultimo);
    nk_layout_row_dynamic(ctx, 16, 1);
    nk_label_colored(ctx, buf, NK_TEXT_LEFT, C_TEXT_DIM);

    desde = m->n_hist > 3 ? m->n_hist - 3 : 0;
    for (int i = m->n_hist - 1; i >= desde; i--) {
        nk_size v = (nk_size)((m->hist[i].total_s / maxv) * 100.0);
        nk_layout_row_begin(ctx, NK_DYNAMIC, 20, 3);
        nk_layout_row_push(ctx, 0.34f);
        nk_label(ctx, m->hist[i].fecha, NK_TEXT_LEFT);
        nk_layout_row_push(ctx, 0.44f);
        progress_colored(ctx, &v, 100, C_ACCENT);
        nk_layout_row_push(ctx, 0.22f);
        snprintf(buf, sizeof(buf), "%.1f s", m->hist[i].total_s);
        nk_label_colored(ctx, buf, NK_TEXT_RIGHT, C_TEXT);
        nk_layout_row_end(ctx);
    }
    card_end(ctx);
}

static void panel_detalle(struct nk_context *ctx, bs_model *m, bs_ui *ui)
{
    bs_item *it = NULL;
    char b1[420], b2[460];
    if (ui->fila_sel <= 0) return;
    for (int i = 0; i < m->n_items; i++)
        if (m->items[i].id == ui->fila_sel) { it = &m->items[i]; break; }
    if (!it) return;

    nk_layout_row_dynamic(ctx, 96, 1);
    if (!card_begin(ctx, "detalle", NK_WINDOW_NO_SCROLLBAR)) return;
    nk_layout_row_begin(ctx, NK_DYNAMIC, 22, 3);
    nk_layout_row_push(ctx, 0.62f);
    label_md(ctx, clip(b1, sizeof(b1), it->titulo, 70), C_TEXT);
    nk_layout_row_push(ctx, 0.20f);
    nk_label_colored(ctx, bs_riesgo_nombre(it->riesgo), NK_TEXT_LEFT,
                     riesgo_color(it->riesgo));
    nk_layout_row_push(ctx, 0.18f);
    nk_label_colored(ctx, clip(b2, sizeof(b2), it->estado, 18), NK_TEXT_RIGHT,
                     estado_color(it->estado, it->riesgo));
    nk_layout_row_end(ctx);

    nk_layout_row_dynamic(ctx, 16, 1);
    snprintf(b1, sizeof(b1), "%s  ·  %s", bs_cat_nombre(it->cat), it->check_id);
    nk_label_colored(ctx, b1, NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_dynamic(ctx, 18, 1);
    nk_label_colored(ctx, clip(b2, sizeof(b2), it->detalle, 150), NK_TEXT_LEFT, C_TEXT);
    if (it->target[0]) {
        nk_layout_row_dynamic(ctx, 16, 1);
        snprintf(b1, sizeof(b1), "Objeto: %s", it->target);
        nk_label_colored(ctx, clip(b2, sizeof(b2), b1, 140), NK_TEXT_LEFT, C_TEXT_DIM);
    }
    card_end(ctx);
}

/* ------------------------------------------------------------------ */
static void panel_header(struct nk_context *ctx, bs_model *m, bs_ui *ui)
{
    char buf[220];
    int sel = 0, rec = 0, paso;

    for (int i = 0; i < m->n_items; i++) {
        if (m->items[i].seleccionado && m->items[i].accion != BS_ACT_NINGUNA) sel++;
        if (m->items[i].recomendado && m->items[i].accion != BS_ACT_NINGUNA) rec++;
    }
    /* resalta el siguiente paso del flujo: analizar, elegir o revisar */
    paso = !m->escaneado ? 0 : (sel == 0 ? 1 : 2);

    window_bg(ctx, C_BG_2);
    if (nk_begin(ctx, "header", nk_rect(0, 0, BS_WIN_W, BS_HEADER),
                 NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND)) {
        window_bg_restore(ctx);

        nk_layout_row_begin(ctx, NK_DYNAMIC, 26, 4);
        nk_layout_row_push(ctx, 0.16f);
        label_md(ctx, "BOOTSCOPE", C_ACCENT);
        nk_layout_row_push(ctx, 0.36f);
        snprintf(buf, sizeof(buf), "v%s  ·  %s", bs_version(),
                 m->escaneado ? m->escaneo_hora : "sin escanear");
        nk_label_colored(ctx, buf, NK_TEXT_LEFT, C_TEXT_DIM);
        nk_layout_row_push(ctx, 0.26f);
        if (m->puntaje >= 0) {
            snprintf(buf, sizeof(buf), "Puntaje %d / 100", m->puntaje);
            nk_label_colored(ctx, buf, NK_TEXT_LEFT, puntaje_color(m->puntaje));
        } else {
            nk_label_colored(ctx, "Puntaje -- / 100", NK_TEXT_LEFT, C_TEXT_DIM);
        }
        nk_layout_row_push(ctx, 0.22f);
        nk_label_colored(ctx, m->admin ? "ADMINISTRADOR" : "SIN PRIVILEGIOS",
                         NK_TEXT_RIGHT, m->admin ? C_OK : C_WARN);
        nk_layout_row_end(ctx);

        nk_layout_row_begin(ctx, NK_DYNAMIC, 30, 6);
        nk_layout_row_push(ctx, 0.15f);
        if (nk_button_label_styled(ctx, paso == 0 ? &BTN_PRIMARY : &BTN_SOFT,
                                   "Escanear equipo") &&
            !ui->ver_plan && !ui->ver_respaldos)
            ui->pedir_escaneo = 1;
        nk_layout_row_push(ctx, 0.17f);
        snprintf(buf, sizeof(buf), "Marcar seguros (%d)", rec);
        if (nk_button_label_styled(ctx, paso == 1 ? &BTN_PRIMARY : &BTN_SOFT, buf) &&
            !ui->ver_plan && !ui->ver_respaldos)
            ui->pedir_recomendados = 1;
        nk_layout_row_push(ctx, 0.20f);
        snprintf(buf, sizeof(buf), "Revisar y aplicar (%d)", sel);
        if (nk_button_label_styled(ctx, paso == 2 ? &BTN_PRIMARY : &BTN_SOFT, buf)) {
            if (sel > 0) {
                ui->ver_plan = 1;
                ui->ver_respaldos = 0;
            } else {
                snprintf(ui->mensaje, sizeof(ui->mensaje),
                         "Primero marca cambios o usa Marcar seguros");
                ui->mensaje_error = 1;
            }
        }
        nk_layout_row_push(ctx, 0.15f);
        snprintf(buf, sizeof(buf), "Respaldos (%d)", m->n_backups);
        if (nk_button_label_styled(ctx, &BTN_GHOST, buf) && !ui->ver_plan) {
            ui->ver_respaldos = 1;
            ui->confirmar_restaurar = 0;
        }
        nk_layout_row_push(ctx, 0.15f);
        if (nk_button_label_styled(ctx, &BTN_GHOST, "Deshacer cambio") &&
            !ui->ver_plan && !ui->ver_respaldos)
            ui->pedir_deshacer = 1;
        nk_layout_row_push(ctx, 0.18f);
        if (nk_button_label_styled(ctx, &BTN_GHOST, "Exportar JSON") &&
            !ui->ver_plan && !ui->ver_respaldos)
            ui->pedir_exportar = 1;
        nk_layout_row_end(ctx);

        nk_layout_row_begin(ctx, NK_DYNAMIC, 16, 2);
        nk_layout_row_push(ctx, 0.68f);
        nk_label_colored(ctx,
            "Flujo: 1 Analizar  →  2 Elegir  →  3 Revisar  →  4 Confirmar",
            NK_TEXT_LEFT, C_TEXT_DIM);
        nk_layout_row_push(ctx, 0.32f);
        if (ui->mensaje[0])
            nk_label_colored(ctx, clip(buf, sizeof(buf), ui->mensaje, 48), NK_TEXT_RIGHT,
                             ui->mensaje_error ? C_BAD : C_OK);
        nk_layout_row_end(ctx);

        {
            struct nk_command_buffer *canvas = nk_window_get_canvas(ctx);
            nk_fill_rect(canvas, nk_rect(0, BS_HEADER - 2, BS_WIN_W, 2), 0, C_ACCENT_BG);
        }
    }
    nk_end(ctx);
}

static void panel_sidebar(struct nk_context *ctx, bs_model *m, bs_ui *ui)
{
    char buf[80];

    window_bg(ctx, C_BG_2);
    if (nk_begin(ctx, "nav", nk_rect(0, BS_HEADER, BS_SIDEBAR,
                                     BS_WIN_H - BS_HEADER - BS_FOOTER),
                 NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND)) {
        window_bg_restore(ctx);
        nk_layout_row_dynamic(ctx, 6, 1);
        nk_spacing(ctx, 1);
        section_label(ctx, "NAVEGACION");
        for (int i = 0; i < BS_TAB_COUNT; i++) {
            nk_bool sel = (ui->tab == i) ? nk_true : nk_false;
            nk_layout_row_dynamic(ctx, 26, 1);
            if (nk_selectable_label(ctx, TABS[i], NK_TEXT_LEFT, &sel) && !ui->ver_plan)
                ui->tab = i;
        }

        nk_layout_row_dynamic(ctx, 8, 1);
        nk_spacing(ctx, 1);
        section_label(ctx, "ESTADO");
        for (int c = 0; c < BS_CAT_COUNT; c++) {
            static const char *corto[BS_CAT_COUNT] = {
                "Arranque", "Servicios", "Inicio", "Red", "Ajustes", "Limpieza", "Hardware"
            };
            int n = 0, malos = 0, nivel = 0;
            for (int i = 0; i < m->n_items; i++) {
                if (m->items[i].cat != (bs_cat)c) continue;
                n++;
                if (bs_item_es_revision(&m->items[i])) {
                    malos++;
                    if (m->items[i].riesgo >= BS_RIESGO_ALTO) nivel = 2;
                    else if (nivel < 2) nivel = 1;
                }
            }
            if (!n) continue;
            nk_layout_row_begin(ctx, NK_DYNAMIC, 16, 4);
            nk_layout_row_push(ctx, 0.10f);
            nk_label_colored(ctx, "•", NK_TEXT_LEFT,
                             nivel == 2 ? C_BAD : (nivel == 1 ? C_WARN : C_TEXT_DIM));
            nk_layout_row_push(ctx, 0.54f);
            nk_label_colored(ctx, corto[c], NK_TEXT_LEFT, C_TEXT);
            nk_layout_row_push(ctx, 0.18f);
            snprintf(buf, sizeof(buf), "%d", n);
            nk_label_colored(ctx, buf, NK_TEXT_RIGHT, C_TEXT_DIM);
            nk_layout_row_push(ctx, 0.18f);
            if (malos) snprintf(buf, sizeof(buf), "%d", malos);
            else snprintf(buf, sizeof(buf), "-");
            nk_label_colored(ctx, buf, NK_TEXT_RIGHT, malos ? C_WARN : C_TEXT_DIM);
            nk_layout_row_end(ctx);
        }

        nk_layout_row_dynamic(ctx, 8, 1);
        nk_spacing(ctx, 1);
        section_label(ctx, "PERFIL DE MARCAR SEGUROS");
        {
            static const char *perfiles[3] = { "Conservador", "Balanceado", "Agresivo" };
            for (int p = 0; p < 3; p++) {
                nk_bool ps = (ui->perfil == p) ? nk_true : nk_false;
                nk_layout_row_dynamic(ctx, 20, 1);
                if (nk_selectable_label(ctx, perfiles[p], NK_TEXT_LEFT, &ps) && !ui->ver_plan)
                    ui->perfil = p;
            }
        }
    }
    nk_end(ctx);
}

/* ------------------------------------------------------------------ */
static void tabla_hallazgos(struct nk_context *ctx, bs_model *m, bs_ui *ui)
{
    nk_layout_row_dynamic(ctx, 200, 1);
    if (!card_begin(ctx, "hallazgos", 0)) return;
    nk_layout_row_dynamic(ctx, 20, 1);
    label_md(ctx, "Hallazgos principales", C_TEXT);
    cabecera_tabla(ctx);
    nk_layout_row_dynamic(ctx, 130, 1);
    if (nk_group_begin(ctx, "hallazgos_scroll", 0)) {
        bs_item *lista[BS_MAX_ITEMS];
        int nl = 0;
        for (int i = 0; i < m->n_items && nl < BS_MAX_ITEMS; i++)
            if (bs_item_es_revision(&m->items[i])) lista[nl++] = &m->items[i];
        qsort(lista, (size_t)nl, sizeof(bs_item *), cmp_items);
        for (int i = 0; i < nl && i < 12; i++)
            fila_item(ctx, m, ui, lista[i]);
        if (!nl) {
            nk_layout_row_dynamic(ctx, 24, 1);
            nk_label_colored(ctx, "Nada critico detectado (o sin escanear).",
                             NK_TEXT_LEFT, C_TEXT_DIM);
        }
        nk_group_end(ctx);
    }
    card_end(ctx);
}

static void tab_resumen(struct nk_context *ctx, bs_model *m, bs_ui *ui)
{
    char fw[32], win[32], tot[32];
    double wins = m->boot.main_path_s > 0 ? m->boot.main_path_s : m->boot.kernel_desktop_s;

    section_label(ctx, "PANEL GENERAL");
    panel_score(ctx, m);

    if (m->boot.firmware_s > 0) snprintf(fw, sizeof(fw), "%.1f s", m->boot.firmware_s);
    else snprintf(fw, sizeof(fw), "--");
    if (wins > 0) snprintf(win, sizeof(win), "%.1f s", wins);
    else snprintf(win, sizeof(win), "--");
    if (m->boot.firmware_s > 0 || wins > 0)
        snprintf(tot, sizeof(tot), "%.1f s", m->boot.firmware_s + wins);
    else snprintf(tot, sizeof(tot), "--");

    nk_layout_row_begin(ctx, NK_DYNAMIC, 106, 4);
    nk_layout_row_push(ctx, 0.25f);
    metric_card(ctx, "m_fw", "FIRMWARE", fw, "UEFI / POST",
                m->boot.firmware_s > 8.0 ? C_BAD : (m->boot.valido ? C_OK : C_TEXT_DIM));
    nk_layout_row_push(ctx, 0.25f);
    metric_card(ctx, "m_win", "WINDOWS", win, "kernel a escritorio",
                m->boot.main_path_s > 15.0 ? C_BAD : (m->boot.valido ? C_OK : C_TEXT_DIM));
    nk_layout_row_push(ctx, 0.25f);
    metric_card(ctx, "m_fast", "INICIO RAPIDO",
                !m->boot.valido ? "--" : (m->boot.fast_startup_ok ? "OK" : "ROTO"),
                m->boot.fast_startup_err[0] ? m->boot.fast_startup_err : "sin evento 29",
                !m->boot.valido ? C_TEXT_DIM : (m->boot.fast_startup_ok ? C_OK : C_BAD));
    nk_layout_row_push(ctx, 0.25f);
    metric_card(ctx, "m_total", "TOTAL MEDIDO", tot, "sin el logo de la placa",
                m->boot.valido ? puntaje_color(m->puntaje) : C_TEXT_DIM);
    nk_layout_row_end(ctx);

    nk_layout_row_begin(ctx, NK_DYNAMIC, 210, 2);
    nk_layout_row_push(ctx, 0.58f);
    if (m->boot.valido && m->boot.desglose_valido)
        panel_desglose(ctx, m);
    else {
        if (card_begin(ctx, "timeline", 0)) {
            nk_layout_row_dynamic(ctx, 22, 1);
            label_md(ctx, "Donde se va el tiempo", C_TEXT);
            nk_layout_row_dynamic(ctx, 14, 1);
            nk_label_colored(ctx, "Sin desglose del evento 100; se muestra el total medido.",
                             NK_TEXT_LEFT, C_TEXT_DIM);
            {
                double total = m->boot.firmware_s + wins;
                barra(ctx, "Firmware / BIOS", m->boot.firmware_s, total);
                barra(ctx, "Windows", wins, total);
            }
            card_end(ctx);
        }
    }
    nk_layout_row_push(ctx, 0.42f);
    panel_historial(ctx, m);
    nk_layout_row_end(ctx);

    tabla_hallazgos(ctx, m, ui);
    panel_detalle(ctx, m, ui);
}

/* ------------------------------------------------------------------ */
static void tabla_categoria(struct nk_context *ctx, bs_model *m, bs_ui *ui, bs_cat cat)
{
    bs_item *lista[BS_MAX_ITEMS];
    int nl = 0;

    nk_layout_row_dynamic(ctx, 370, 1);
    if (!card_begin(ctx, "tabla_cat", 0)) return;
    cabecera_tabla(ctx);
    nk_layout_row_dynamic(ctx, 310, 1);
    if (nk_group_begin(ctx, "tabla_cat_scroll", 0)) {
        for (int i = 0; i < m->n_items && nl < BS_MAX_ITEMS; i++) {
            if (m->items[i].cat != cat) continue;
            if (cat == BS_CAT_PRIVACIDAD && ui->filtro > 0 &&
                m->items[i].grupo != ui->filtro - 1) continue;
            if (!coincide(&m->items[i], ui->busqueda)) continue;
            lista[nl++] = &m->items[i];
        }
        qsort(lista, (size_t)nl, sizeof(bs_item *), cmp_items);
        for (int i = 0; i < nl; i++)
            fila_item(ctx, m, ui, lista[i]);
        if (!nl) {
            nk_layout_row_dynamic(ctx, 24, 1);
            nk_label_colored(ctx, "Sin elementos con este filtro.",
                             NK_TEXT_LEFT, C_TEXT_DIM);
        }
        nk_group_end(ctx);
    }
    card_end(ctx);
}

static void tab_categoria(struct nk_context *ctx, bs_model *m, int tab, bs_ui *ui)
{
    char buf[160];
    int n = 0, malos = 0;
    bs_cat cat = (bs_cat)(tab - 1);

    for (int i = 0; i < m->n_items; i++) {
        if (m->items[i].cat != cat) continue;
        if (cat == BS_CAT_PRIVACIDAD && ui->filtro > 0 &&
            m->items[i].grupo != ui->filtro - 1) continue;
        if (!coincide(&m->items[i], ui->busqueda)) continue;
        n++;
        if (bs_item_es_revision(&m->items[i])) malos++;
    }

    nk_layout_row_dynamic(ctx, 24, 1);
    label_md(ctx, TABS[tab], C_TEXT);
    nk_layout_row_dynamic(ctx, 16, 1);
    snprintf(buf, sizeof(buf), "%d componentes · %d a revisar", n, malos);
    nk_label_colored(ctx, buf, NK_TEXT_LEFT, C_TEXT_DIM);

    nk_layout_row_begin(ctx, NK_DYNAMIC, 28, 3);
    nk_layout_row_push(ctx, 0.10f);
    nk_label_colored(ctx, "Buscar", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.74f);
    nk_edit_string_zero_terminated(ctx, NK_EDIT_FIELD | NK_EDIT_SIG_ENTER,
                                   ui->busqueda, (int)sizeof(ui->busqueda),
                                   nk_filter_default);
    nk_layout_row_push(ctx, 0.16f);
    if (nk_button_label_styled(ctx, &BTN_GHOST, "Limpiar"))
        ui->busqueda[0] = 0;
    nk_layout_row_end(ctx);

    if (cat == BS_CAT_PRIVACIDAD) {
        static const char *grupos[6] = { "Todos", "Privacidad", "Sistema",
                                         "Explorador", "Gaming", "Integraciones" };
        nk_layout_row_begin(ctx, NK_DYNAMIC, 26, 6);
        for (int k = 0; k < 6; k++) {
            nk_bool act = (ui->filtro == k) ? nk_true : nk_false;
            nk_layout_row_push(ctx, 0.1666f);
            if (nk_selectable_label(ctx, grupos[k], NK_TEXT_CENTERED, &act))
                ui->filtro = k;
        }
        nk_layout_row_end(ctx);
    }

    tabla_categoria(ctx, m, ui, cat);

    nk_layout_row_begin(ctx, NK_DYNAMIC, 30, 4);
    nk_layout_row_push(ctx, 0.20f);
    if (nk_button_label_styled(ctx, &BTN_SOFT, "Marcar visibles")) {
        for (int i = 0; i < m->n_items; i++) {
            if (m->items[i].cat != cat || m->items[i].accion == BS_ACT_NINGUNA) continue;
            if (cat == BS_CAT_PRIVACIDAD && ui->filtro > 0 &&
                m->items[i].grupo != ui->filtro - 1) continue;
            if (!coincide(&m->items[i], ui->busqueda)) continue;
            m->items[i].seleccionado = 1;
        }
    }
    nk_layout_row_push(ctx, 0.18f);
    if (nk_button_label_styled(ctx, &BTN_GHOST, "Desmarcar")) {
        for (int i = 0; i < m->n_items; i++)
            if (m->items[i].cat == cat)
                m->items[i].seleccionado = 0;
    }
    nk_layout_row_push(ctx, 0.24f);
    {
        int rec = 0;
        for (int i = 0; i < m->n_items; i++)
            if (m->items[i].cat == cat && m->items[i].recomendado &&
                m->items[i].accion != BS_ACT_NINGUNA) rec++;
        snprintf(buf, sizeof(buf), "Recomendados (%d)", rec);
        if (nk_button_label_styled(ctx, &BTN_SOFT, buf))
            ui->pedir_recomendados = 1;
    }
    nk_layout_row_push(ctx, 0.38f);
    {
        int sel_cat = 0;
        for (int i = 0; i < m->n_items; i++)
            if (m->items[i].cat == cat && m->items[i].seleccionado &&
                m->items[i].accion != BS_ACT_NINGUNA) sel_cat++;
        snprintf(buf, sizeof(buf), "Ver plan: %d cambio%s", sel_cat, sel_cat == 1 ? "" : "s");
        if (nk_button_label_styled(ctx, sel_cat > 0 ? &BTN_PRIMARY : &BTN_SOFT, buf)) {
            if (sel_cat > 0) {
                ui->ver_plan = 1;
            } else {
                snprintf(ui->mensaje, sizeof(ui->mensaje), "No hay nada seleccionado");
                ui->mensaje_error = 1;
            }
        }
    }
    nk_layout_row_end(ctx);

    panel_detalle(ctx, m, ui);
}

/* ------------------------------------------------------------------ */
static void panel_plan(struct nk_context *ctx, bs_model *m, bs_ui *ui)
{
    char b1[220], b2[220], cambio[180];
    int n = 0, altos = 0, no_rev = 0;

    for (int i = 0; i < m->n_items; i++) {
        const bs_item *it = &m->items[i];
        if (!it->seleccionado || it->accion == BS_ACT_NINGUNA) continue;
        n++;
        if (it->riesgo >= BS_RIESGO_ALTO) altos++;
        if (it->accion == BS_ACT_LIMPIAR) no_rev++;
    }

    if (!nk_popup_begin(ctx, NK_POPUP_STATIC, "Plan de cambios",
                        NK_WINDOW_TITLE | NK_WINDOW_CLOSABLE | NK_WINDOW_BORDER |
                        NK_WINDOW_NO_SCROLLBAR, nk_rect(26, 18, 980, 540))) {
        ui->ver_plan = 0;
        return;
    }

    nk_layout_row_dynamic(ctx, 18, 1);
    snprintf(b1, sizeof(b1), "Se aplicaran %d cambio%s. Revisalos antes de confirmar.",
             n, n == 1 ? "" : "s");
    nk_label_colored(ctx, b1, NK_TEXT_LEFT, C_TEXT);

    nk_layout_row_dynamic(ctx, 18, 1);
    if (no_rev)
        snprintf(b1, sizeof(b1),
                 "%d accion%s NO reversible%s (limpieza): no se puede%s deshacer.",
                 no_rev, no_rev == 1 ? "" : "es", no_rev == 1 ? "" : "s",
                 no_rev == 1 ? "" : "n");
    else
        snprintf(b1, sizeof(b1), "Se guardara un respaldo y Deshacer podra revertirlo.");
    nk_label_colored(ctx, b1, NK_TEXT_LEFT, no_rev ? C_BAD : C_OK);

    if (altos) {
        nk_layout_row_dynamic(ctx, 18, 1);
        snprintf(b1, sizeof(b1), "%d cambio%s de riesgo alto pedira%s confirmacion extra.",
                 altos, altos == 1 ? "" : "s", altos == 1 ? "" : "n");
        nk_label_colored(ctx, b1, NK_TEXT_LEFT, C_WARN);
    }

    nk_layout_row_begin(ctx, NK_DYNAMIC, 20, 4);
    nk_layout_row_push(ctx, 0.40f); nk_label_colored(ctx, "Componente", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.20f); nk_label_colored(ctx, "Accion", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.12f); nk_label_colored(ctx, "Riesgo", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.28f); nk_label_colored(ctx, "Cambio", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_end(ctx);

    nk_layout_row_dynamic(ctx, 300, 1);
    if (nk_group_begin(ctx, "plan_lista", 0)) {
        int vistos = 0;
        for (int i = 0; i < m->n_items; i++) {
            const bs_item *it = &m->items[i];
            if (!it->seleccionado || it->accion == BS_ACT_NINGUNA) continue;
            vistos++;
            plan_cambio(it, cambio, sizeof(cambio));
            nk_layout_row_begin(ctx, NK_DYNAMIC, 26, 4);
            nk_layout_row_push(ctx, 0.40f);
            nk_label(ctx, clip(b1, sizeof(b1), it->titulo, 46), NK_TEXT_LEFT);
            nk_layout_row_push(ctx, 0.20f);
            nk_label(ctx, bs_accion_texto(it), NK_TEXT_LEFT);
            nk_layout_row_push(ctx, 0.12f);
            nk_label_colored(ctx, bs_riesgo_nombre(it->riesgo), NK_TEXT_LEFT,
                             riesgo_color(it->riesgo));
            nk_layout_row_push(ctx, 0.28f);
            nk_label_colored(ctx, clip(b2, sizeof(b2), cambio, 40), NK_TEXT_LEFT, C_TEXT_DIM);
            nk_layout_row_end(ctx);
        }
        if (!vistos) {
            nk_layout_row_dynamic(ctx, 24, 1);
            nk_label_colored(ctx, "No hay cambios seleccionados.", NK_TEXT_LEFT, C_TEXT_DIM);
        }
        nk_group_end(ctx);
    }

    nk_layout_row_dynamic(ctx, 10, 1);
    nk_spacing(ctx, 1);
    nk_layout_row_begin(ctx, NK_DYNAMIC, 30, 3);
    nk_layout_row_push(ctx, 0.22f);
    if (nk_button_label_styled(ctx, &BTN_GHOST, "Cancelar")) {
        nk_popup_close(ctx);
        ui->ver_plan = 0;
    }
    nk_layout_row_push(ctx, 0.56f);
    snprintf(b1, sizeof(b1), "Confirmar y aplicar %d cambio%s", n, n == 1 ? "" : "s");
    if (n > 0 && nk_button_label_styled(ctx, &BTN_PRIMARY, b1)) {
        nk_popup_close(ctx);
        ui->ver_plan = 0;
        ui->pedir_aplicar = 1;
    }
    nk_layout_row_push(ctx, 0.22f);
    nk_label_colored(ctx, "Esc para cerrar", NK_TEXT_RIGHT, C_TEXT_DIM);
    nk_layout_row_end(ctx);

    nk_popup_end(ctx);
}

/* ------------------------------------------------------------------ */
static void panel_respaldos(struct nk_context *ctx, bs_model *m, bs_ui *ui)
{
    char b1[240];
    const bs_backup *sel = NULL;
    int n = m->n_backups;

    for (int i = 0; i < m->n_backups; i++)
        if (!strcmp(m->backups[i].nombre, ui->respaldo_sel)) {
            sel = &m->backups[i];
            break;
        }

    if (!nk_popup_begin(ctx, NK_POPUP_STATIC, "Respaldos",
                        NK_WINDOW_TITLE | NK_WINDOW_CLOSABLE | NK_WINDOW_BORDER |
                        NK_WINDOW_NO_SCROLLBAR, nk_rect(26, 18, 980, 540))) {
        ui->ver_respaldos = 0;
        ui->confirmar_restaurar = 0;
        return;
    }

    nk_layout_row_dynamic(ctx, 18, 1);
    nk_label_colored(ctx, "Historial de respaldos guardados junto al ejecutable.",
                     NK_TEXT_LEFT, C_TEXT);
    nk_layout_row_dynamic(ctx, 16, 1);
    nk_label_colored(ctx, "Restaurar uno deshace los cambios aplicados despues de ese respaldo.",
                     NK_TEXT_LEFT, C_TEXT_DIM);

    if (ui->confirmar_restaurar && sel) {
        nk_layout_row_dynamic(ctx, 18, 1);
        snprintf(b1, sizeof(b1), "¿Restaurar el respaldo del %s?", sel->fecha);
        nk_label_colored(ctx, b1, NK_TEXT_LEFT, C_WARN);
        nk_layout_row_dynamic(ctx, 16, 1);
        nk_label_colored(ctx, "Se pide confirmacion; requiere administrador.",
                         NK_TEXT_LEFT, C_TEXT_DIM);
    }

    nk_layout_row_begin(ctx, NK_DYNAMIC, 20, 4);
    nk_layout_row_push(ctx, 0.36f); nk_label_colored(ctx, "Fecha", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.16f); nk_label_colored(ctx, "Cambios", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.18f); nk_label_colored(ctx, "Tamano", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_push(ctx, 0.30f); nk_label_colored(ctx, "Accion", NK_TEXT_LEFT, C_TEXT_DIM);
    nk_layout_row_end(ctx);

    nk_layout_row_dynamic(ctx, 280, 1);
    if (nk_group_begin(ctx, "respaldos_lista", 0)) {
        if (!n) {
            nk_layout_row_dynamic(ctx, 24, 1);
            nk_label_colored(ctx, "No hay respaldos todavia. Se crean al aplicar cambios.",
                             NK_TEXT_LEFT, C_TEXT_DIM);
        }
        for (int i = 0; i < n; i++) {
            const bs_backup *bk = &m->backups[i];
            nk_layout_row_begin(ctx, NK_DYNAMIC, 26, 4);
            nk_layout_row_push(ctx, 0.36f);
            nk_label(ctx, bk->fecha[0] ? bk->fecha : bk->nombre, NK_TEXT_LEFT);
            nk_layout_row_push(ctx, 0.16f);
            snprintf(b1, sizeof(b1), "%d%s", bk->cambios, bk->hosts ? " + HOSTS" : "");
            nk_label_colored(ctx, b1, NK_TEXT_LEFT, C_TEXT_DIM);
            nk_layout_row_push(ctx, 0.18f);
            snprintf(b1, sizeof(b1), "%.1f KB", (double)bk->bytes / 1024.0);
            nk_label_colored(ctx, b1, NK_TEXT_LEFT, C_TEXT_DIM);
            nk_layout_row_push(ctx, 0.30f);
            if (nk_button_label_styled(ctx, &BTN_SOFT, "Restaurar")) {
                snprintf(ui->respaldo_sel, sizeof(ui->respaldo_sel), "%s", bk->nombre);
                ui->confirmar_restaurar = 1;
            }
            nk_layout_row_end(ctx);
        }
        nk_group_end(ctx);
    }

    nk_layout_row_dynamic(ctx, 10, 1);
    nk_spacing(ctx, 1);
    nk_layout_row_begin(ctx, NK_DYNAMIC, 30, 3);
    if (ui->confirmar_restaurar && sel) {
        nk_layout_row_push(ctx, 0.32f);
        if (nk_button_label_styled(ctx, &BTN_PRIMARY, "Si, restaurar")) {
            nk_popup_close(ctx);
            ui->ver_respaldos = 0;
            ui->confirmar_restaurar = 0;
            ui->pedir_restaurar = 1;
        }
        nk_layout_row_push(ctx, 0.24f);
        if (nk_button_label_styled(ctx, &BTN_GHOST, "Cancelar"))
            ui->confirmar_restaurar = 0;
        nk_layout_row_push(ctx, 0.44f);
        nk_label_colored(ctx, "Se deshacen los cambios posteriores.",
                         NK_TEXT_RIGHT, C_TEXT_DIM);
    } else {
        nk_layout_row_push(ctx, 0.24f);
        if (nk_button_label_styled(ctx, &BTN_GHOST, "Cerrar")) {
            nk_popup_close(ctx);
            ui->ver_respaldos = 0;
        }
        nk_layout_row_push(ctx, 0.76f);
        nk_label_colored(ctx, "Elegi un respaldo de la lista para restaurarlo.",
                         NK_TEXT_RIGHT, C_TEXT_DIM);
    }
    nk_layout_row_end(ctx);

    nk_popup_end(ctx);
}

static void panel_main(struct nk_context *ctx, bs_model *m, bs_ui *ui)
{
    window_bg(ctx, C_BG);
    if (nk_begin(ctx, "main", nk_rect(BS_SIDEBAR, BS_HEADER, BS_WIN_W - BS_SIDEBAR,
                                      BS_WIN_H - BS_HEADER - BS_FOOTER),
                 NK_WINDOW_BACKGROUND)) {
        window_bg_restore(ctx);
        if (ui->tab == BS_TAB_RESUMEN)
            tab_resumen(ctx, m, ui);
        else
            tab_categoria(ctx, m, ui->tab, ui);
        if (ui->ver_plan)
            panel_plan(ctx, m, ui);
        else if (ui->ver_respaldos)
            panel_respaldos(ctx, m, ui);
    }
    nk_end(ctx);
}

static void panel_estado(struct nk_context *ctx, bs_model *m, bs_ui *ui)
{
    char izq[240], der[140];
    int aplic = 0, sel = 0, malos = 0;

    for (int i = 0; i < m->n_items; i++) {
        if (m->items[i].accion != BS_ACT_NINGUNA) aplic++;
        if (m->items[i].seleccionado) sel++;
        if (bs_item_es_revision(&m->items[i])) malos++;
    }
    snprintf(izq, sizeof(izq),
             "%d componentes  ·  %d a revisar  ·  %d aplicables  ·  %d marcados",
             m->n_items, malos, aplic, sel);
    snprintf(der, sizeof(der), "v%s  ·  %s  ·  MIT", bs_version(),
             ui->perfil == 0 ? "conservador" : (ui->perfil == 1 ? "balanceado" : "agresivo"));

    window_bg(ctx, C_BG_2);
    if (nk_begin(ctx, "estado", nk_rect(BS_SIDEBAR, BS_WIN_H - BS_FOOTER,
                                        BS_WIN_W - BS_SIDEBAR, BS_FOOTER),
                 NK_WINDOW_NO_SCROLLBAR | NK_WINDOW_BACKGROUND)) {
        window_bg_restore(ctx);
        nk_layout_row_begin(ctx, NK_DYNAMIC, 18, 2);
        nk_layout_row_push(ctx, 0.72f);
        nk_label_colored(ctx, izq, NK_TEXT_LEFT, C_TEXT_DIM);
        nk_layout_row_push(ctx, 0.28f);
        nk_label_colored(ctx, der, NK_TEXT_RIGHT, C_TEXT_DIM);
        nk_layout_row_end(ctx);
    }
    nk_end(ctx);
}

void ui_draw(struct nk_context *ctx, bs_model *m, bs_ui *ui)
{
    panel_header(ctx, m, ui);
    panel_sidebar(ctx, m, ui);
    panel_main(ctx, m, ui);
    panel_estado(ctx, m, ui);
}
