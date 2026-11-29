/*
 * BootScope - catalogo de tweaks (v0.8)
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 *
 * Cada tweak es una fila de datos: clave, nombre, valor deseado y riesgo.
 * El motor de acciones lo aplica y lo revierte con el mismo respaldo que
 * servicios y autoinicios.
 */
#ifndef BS_TWEAKS_H
#define BS_TWEAKS_H

#include "../app.h"

void tweaks_collect(bs_model *m);

#endif /* BS_TWEAKS_H */
