/*
 * BootScope - historial de respaldos
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#ifndef BS_BACKUPS_H
#define BS_BACKUPS_H

#include "../app.h"

/* Llena m->backups con los respaldos junto al ejecutable, del mas nuevo al mas viejo. */
void backups_collect(bs_model *m);

#endif /* BS_BACKUPS_H */
