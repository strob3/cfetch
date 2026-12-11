#include "fetch.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *trim(char *s) {
    while (isspace((unsigned char)*s)) s++;
    if (*s == '\0') return s;
    char *end = s + strlen(s) - 1;
    while (end > s && isspace((unsigned char)*end)) *end-- = '\0';
    return s;
}

static void parse_modules(Config *cfg, char *list) {
    cfg->module_count = 0;
    char *tok = strtok(list, ",");
    while (tok && cfg->module_count < MAX_MODULES) {
        char *clean = trim(tok);
        if (*clean) {
            snprintf(cfg->modules[cfg->module_count++], 32, "%s", clean);
        }
        tok = strtok(NULL, ",");
    }
}

void load_config(Config *cfg) {
    cfg->accent_color = 36; // Cyan
    char default_mods[] = "title, separator, os, os_age, kernel, packages, uptime, shell, terminal, wm, cpu, memory, disk, break, colors";
    parse_modules(cfg, default_mods);

    const char *home = getenv("HOME");
    if (!home) return;

    char path[256];
    snprintf(path, sizeof(path), "%s/.config/cfetch/config", home);
    FILE *fp = fopen(path, "r");
    if (!fp) return;

    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        char *clean = trim(line);
        if (*clean == '\0' || *clean == '#') continue;

        char *eq = strchr(clean, '=');
        if (!eq) continue;
        *eq = '\0';

        char *key = trim(clean);
        char *val = trim(eq + 1);

        if (strcmp(key, "modules") == 0) {
            parse_modules(cfg, val);
        } else if (strcmp(key, "accent_color") == 0) {
            int col = atoi(val);
            if (col >= 30 && col <= 37) cfg->accent_color = col;
        }
    }
    fclose(fp);   
}

int has_module(const Config *cfg, const char *name) {
    for (int i = 0; i < cfg->module_count; i++) {
        if (strcmp(cfg->modules[i], name) == 0) {
            return 1;
        }
    }
    return 0;
}