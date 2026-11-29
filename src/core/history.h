/*
 * BootScope - historial de arranques (v0.7)
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#ifndef BS_HISTORY_H
#define BS_HISTORY_H

#include "../app.h"

int  boot_history_cargar(bs_boot_reg *v, int max);
int  boot_history_guardar(const bs_boot_reg *v, int n);

/* carga el historial, agrega (o actualiza) este arranque y calcula estadisticas */
void boot_history_actualizar(bs_model *m);

#endif /* BS_HISTORY_H */
