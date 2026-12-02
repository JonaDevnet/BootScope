/*
 * BootScope - limpieza de archivos (v0.10)
 *
 * Calcula el tamano de cada objetivo y lo borra con confirmacion previa.
 * Es la unica parte de la app que NO es reversible: se muestra como tal.
 *
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#ifndef BS_CLEAN_H
#define BS_CLEAN_H

#include "../app.h"
#include <stddef.h>

void clean_collect(bs_model *m);
int  clean_ejecutar(const char *id, char *msg, size_t msgsz);

#endif /* BS_CLEAN_H */
