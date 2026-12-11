#ifndef FETCH_H
#define FETCH_H

#define MAX_STR 256
#define MAX_MODULES 32

typedef struct {
    char modules[MAX_MODULES][32];
    int module_count;
    int accent_color;
} Config;

typedef struct {
    char user_host[MAX_STR];
    char os[MAX_STR];
    char os_age[MAX_STR];
    char kernel[MAX_STR];
    char packages[MAX_STR];
    char uptime[MAX_STR];
    char shell[MAX_STR];
    char terminal[MAX_STR];
    char wm[MAX_STR];
    char cpu[MAX_STR];
    char memory[MAX_STR];
    char disk[MAX_STR];
} SysInfo;

void load_config(Config *cfg);
int has_module(const Config *cfg, const char *name);
void get_os_info(SysInfo *info, const Config *cfg);
void get_hw_info(SysInfo *info, const Config *cfg);
void render_output(const SysInfo *info, const Config *cfg);

#endif