/*
 * BootScope - utilidades Win32 compartidas
 * Copyright (c) 2026 Jonathan Rinaldi (JonaDevnet)
 * SPDX-License-Identifier: MIT
 */
#include "util.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int bs_is_admin(void)
{
    HANDLE tok = NULL;
    TOKEN_ELEVATION el;
    DWORD sz = sizeof(el);
    int admin = 0;

    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok))
        return 0;
    if (GetTokenInformation(tok, TokenElevation, &el, sz, &sz))
        admin = el.TokenIsElevated ? 1 : 0;
    CloseHandle(tok);
    return admin;
}

void bs_u8(const wchar_t *w, char *dst, size_t dstsz)
{
    int n;
    if (!dst || dstsz == 0) return;
    dst[0] = 0;
    if (!w) return;
    n = WideCharToMultiByte(CP_UTF8, 0, w, -1, dst, (int)dstsz - 1, NULL, NULL);
    if (n <= 0) dst[0] = 0;
    else dst[dstsz - 1] = 0;
}

void bs_w(const char *u8, wchar_t *dst, size_t dstsz)
{
    int n;
    if (!dst || dstsz == 0) return;
    dst[0] = 0;
    if (!u8) return;
    n = MultiByteToWideChar(CP_UTF8, 0, u8, -1, dst, (int)dstsz - 1);
    if (n <= 0) dst[0] = 0;
    else dst[dstsz - 1] = 0;
}

int bs_reg_str(HKEY root, const wchar_t *sub, const wchar_t *name,
               char *out, size_t outsz)
{
    HKEY k;
    DWORD type = 0, sz = 0;
    wchar_t *buf;
    LONG r;

    if (out && outsz) out[0] = 0;
    if (!out || outsz == 0) return 0;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ, &k) != ERROR_SUCCESS)
        return 0;
    r = RegQueryValueExW(k, name, NULL, &type, NULL, &sz);
    if (r != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ) || sz < 2) {
        RegCloseKey(k);
        return 0;
    }
    buf = (wchar_t *)calloc(sz + sizeof(wchar_t), 1);
    if (!buf) { RegCloseKey(k); return 0; }
    r = RegQueryValueExW(k, name, NULL, &type, (LPBYTE)buf, &sz);
    RegCloseKey(k);
    if (r != ERROR_SUCCESS) { free(buf); return 0; }

    if (type == REG_EXPAND_SZ) {
        wchar_t *exp = NULL;
        DWORD need = ExpandEnvironmentStringsW(buf, NULL, 0);
        if (need > 0) {
            exp = (wchar_t *)calloc(need + 1, sizeof(wchar_t));
            if (exp) {
                ExpandEnvironmentStringsW(buf, exp, need);
                bs_u8(exp, out, outsz);
                free(exp);
                free(buf);
                return 1;
            }
        }
    }
    bs_u8(buf, out, outsz);
    free(buf);
    return 1;
}

int bs_reg_dword(HKEY root, const wchar_t *sub, const wchar_t *name, DWORD *out)
{
    HKEY k;
    DWORD type = 0, sz = sizeof(DWORD), val = 0;
    LONG r;

    if (!out) return 0;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ, &k) != ERROR_SUCCESS)
        return 0;
    r = RegQueryValueExW(k, name, NULL, &type, (LPBYTE)&val, &sz);
    RegCloseKey(k);
    if (r != ERROR_SUCCESS || type != REG_DWORD) return 0;
    *out = val;
    return 1;
}

int bs_reg_exists(HKEY root, const wchar_t *sub)
{
    HKEY k;
    int ok = 0;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ, &k) == ERROR_SUCCESS) {
        ok = 1;
        RegCloseKey(k);
    }
    return ok;
}

/* ------------------------------------------------------------------ */
/* valores codificados ("DWORD|1", "SZ|texto", "NONE") para los tweaks  */
/* ------------------------------------------------------------------ */
int bs_reg_parse_target(const char *target, HKEY *root, wchar_t *sub, size_t subsz,
                        wchar_t *name, size_t namesz)
{
    char copia[600];
    char *p1, *p2;

    if (!target || !target[0]) return 0;
    snprintf(copia, sizeof(copia), "%s", target);
    p1 = strchr(copia, '|');
    if (!p1) return 0;
    *p1 = 0;
    p2 = strchr(p1 + 1, '|');
    if (!p2) return 0;
    *p2 = 0;

    if (bs_ci_contains(copia, "HKCU")) *root = HKEY_CURRENT_USER;
    else if (bs_ci_contains(copia, "HKLM")) *root = HKEY_LOCAL_MACHINE;
    else return 0;

    bs_w(p1 + 1, sub, subsz);
    bs_w(p2 + 1, name, namesz);
    return 1;
}

int bs_reg_encoded(HKEY root, const wchar_t *sub, const wchar_t *name,
                   char *out, size_t outsz)
{
    HKEY k;
    DWORD tipo = 0, sz = 0;
    LONG r;

    if (out && outsz) out[0] = 0;
    if (!out || !outsz) return 0;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ, &k) != ERROR_SUCCESS) {
        snprintf(out, outsz, "NONE");
        return 1;
    }
    r = RegQueryValueExW(k, name, NULL, &tipo, NULL, &sz);
    if (r != ERROR_SUCCESS) {
        RegCloseKey(k);
        snprintf(out, outsz, "NONE");
        return 1;
    }

    if (tipo == REG_DWORD) {
        DWORD v = 0;
        if (RegQueryValueExW(k, name, NULL, &tipo, (LPBYTE)&v, &sz) == ERROR_SUCCESS)
            snprintf(out, outsz, "DWORD|%lu", (unsigned long)v);
        else
            snprintf(out, outsz, "NONE");
    } else if (tipo == REG_SZ || tipo == REG_EXPAND_SZ) {
        wchar_t *buf = (wchar_t *)calloc(sz / sizeof(wchar_t) + 2, sizeof(wchar_t));
        if (buf && RegQueryValueExW(k, name, NULL, &tipo, (LPBYTE)buf, &sz) == ERROR_SUCCESS) {
            char u8[256];
            bs_u8(buf, u8, sizeof(u8));
            snprintf(out, outsz, "SZ|%s", u8);
        } else {
            snprintf(out, outsz, "NONE");
        }
        free(buf);
    } else {
        snprintf(out, outsz, "OTRO|");
    }
    RegCloseKey(k);
    return 1;
}

int bs_reg_set_encoded(HKEY root, const wchar_t *sub, const wchar_t *name,
                       const char *enc, char *msg, size_t msgsz)
{
    HKEY k;
    LONG r;
    int ok = 0;

    if (!enc || !enc[0]) {
        snprintf(msg, msgsz, "valor vacio");
        return 0;
    }

    if (!strcmp(enc, "NONE")) {
        if (RegOpenKeyExW(root, sub, 0, KEY_SET_VALUE, &k) != ERROR_SUCCESS) {
            snprintf(msg, msgsz, "no existe la clave");
            return 1;   /* nada que borrar: se considera aplicado */
        }
        r = RegDeleteValueW(k, name);
        RegCloseKey(k);
        snprintf(msg, msgsz, "%s", (r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND)
                                   ? "valor eliminado" : "no se pudo eliminar");
        return (r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND);
    }

    if (RegCreateKeyExW(root, sub, 0, NULL, 0, KEY_SET_VALUE, NULL, &k, NULL)
            != ERROR_SUCCESS) {
        snprintf(msg, msgsz, "no se pudo crear la clave");
        return 0;
    }

    if (!strncmp(enc, "DWORD|", 6)) {
        DWORD v = (DWORD)strtoul(enc + 6, NULL, 10);
        r = RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE *)&v, sizeof(v));
    } else if (!strncmp(enc, "SZ|", 3)) {
        wchar_t w[512];
        bs_w(enc + 3, w, 512);
        r = RegSetValueExW(k, name, 0, REG_SZ, (const BYTE *)w,
                           (DWORD)((wcslen(w) + 1) * sizeof(wchar_t)));
    } else {
        RegCloseKey(k);
        snprintf(msg, msgsz, "tipo de valor no soportado");
        return 0;
    }
    RegCloseKey(k);

    if (r != ERROR_SUCCESS) {
        snprintf(msg, msgsz, "error %ld al escribir", r);
        return 0;
    }

    /* verificar releyendo */
    {
        char leido[300];
        bs_reg_encoded(root, sub, name, leido, sizeof(leido));
        ok = (strcmp(leido, enc) == 0);
    }
    snprintf(msg, msgsz, "%s", ok ? "aplicado" : "cambio no confirmado");
    return ok;
}

void bs_now(char *out, size_t outsz)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    snprintf(out, outsz, "%02d/%02d/%04d %02d:%02d:%02d",
             st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute, st.wSecond);
}

void bs_fmt_hours(char *out, size_t outsz, unsigned long long horas)
{
    if (horas > 0)
        snprintf(out, outsz, "%llu h (%.1f anos)", horas, (double)horas / 8760.0);
    else
        snprintf(out, outsz, "-");
}

int bs_file_exists(const wchar_t *path)
{
    DWORD a = GetFileAttributesW(path);
    return (a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY));
}

int bs_dir_exists(const wchar_t *path)
{
    DWORD a = GetFileAttributesW(path);
    return (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY));
}

void bs_trim(char *s)
{
    size_t n;
    char *p = s;
    if (!s) return;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    if (p != s) memmove(s, p, strlen(p) + 1);
    n = strlen(s);
    while (n > 0 && (s[n-1] == ' ' || s[n-1] == '\t' || s[n-1] == '\r' || s[n-1] == '\n'))
        s[--n] = 0;
}

int bs_ci_contains(const char *hay, const char *needle)
{
    size_t nh, nn, i, j;
    if (!hay || !needle) return 0;
    nh = strlen(hay); nn = strlen(needle);
    if (nn == 0) return 1;
    if (nh < nn) return 0;
    for (i = 0; i + nn <= nh; i++) {
        for (j = 0; j < nn; j++) {
            char a = hay[i + j], b = needle[j];
            if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
            if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
            if (a != b) break;
        }
        if (j == nn) return 1;
    }
    return 0;
}

unsigned long long bs_uptime_s(void)
{
    return (unsigned long long)(GetTickCount64() / 1000ULL);
}

void bs_debug(const char *nombre, const char *texto)
{
    char ruta[MAX_PATH];
    char tmp[MAX_PATH];
    FILE *f;
    DWORD n;

    if (!getenv("BS_DEBUG") || !nombre || !texto) return;
    n = GetTempPathA(MAX_PATH, tmp);
    if (!n) return;
    snprintf(ruta, sizeof(ruta), "%sbootscope-%s.log", tmp, nombre);
    f = fopen(ruta, "wb");
    if (!f) return;
    fwrite(texto, 1, strlen(texto), f);
    fclose(f);
}
