/*
 * BootScope - integraciones del menu contextual (v0.11)
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#ifndef BS_INTEGRATIONS_H
#define BS_INTEGRATIONS_H

#include "../app.h"
#include <stddef.h>

void integrations_collect(bs_model *m);
int  integracion_aplicar(const char *id, char *msg, size_t msgsz);
int  integracion_quitar(const char *id, char *msg, size_t msgsz);
int  integracion_existe(const char *id);

#endif /* BS_INTEGRATIONS_H */
