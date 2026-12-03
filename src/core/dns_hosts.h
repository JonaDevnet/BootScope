/*
 * BootScope - DNS y editor del archivo HOSTS
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#ifndef BS_DNS_HOSTS_H
#define BS_DNS_HOSTS_H

#include "../app.h"
#include <stddef.h>

void dns_collect(bs_model *m);
int  dns_target_guid(const char *target, char *guid, size_t guidsz,
                     char *provider, size_t providersz);
int  dns_read_state(const char *guid, char *state, size_t statesz);
int  dns_apply_target(const char *target, char *msg, size_t msgsz);
int  dns_restore(const char *guid, const char *state, char *msg, size_t msgsz);

void hosts_collect(bs_model *m);
int  hosts_snapshot(const char *manifest_path, char *name, size_t namesz,
                    char *msg, size_t msgsz);
int  hosts_open_editor(char *msg, size_t msgsz);
int  hosts_restore(const char *name, char *msg, size_t msgsz);
void hosts_delete_snapshot(const char *name);

#endif /* BS_DNS_HOSTS_H */
