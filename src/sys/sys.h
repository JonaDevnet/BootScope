/*
 * BootScope - colectores del sistema
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#ifndef BS_SYS_H
#define BS_SYS_H

#include "../app.h"
#include <stddef.h>

void osinfo_collect(bs_model *m);
void boot_collect(bs_model *m);
void scm_collect(bs_model *m);
void startup_collect(bs_model *m);
void tasks_collect(bs_model *m);
void net_collect(bs_model *m);
void remote_collect(bs_model *m);
void hw_collect(bs_model *m);

/* tareas programadas (v0.9) */
int  bs_tarea_estado(const char *nombre);
int  bs_tarea_cambiar(const char *nombre, int habilitar, char *msg, size_t msgsz);

#endif /* BS_SYS_H */
