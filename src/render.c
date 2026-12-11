#include "fetch.h"
#include <stdio.h>
#include <string.h>

#define C_RESET "\033[0m"
#define C_BOLD  "\033[1m"
#define MAX_LOGO_LINES 64

static size_t visible_width(const char *s) {
    size_t width = 0;
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        if (*p == '\033' && *(p + 1) == '[') {
            p += 2;
            while (*p && (*p < '@' || *p > '~')) p++;
            if (*p) p++;
        } else if ((*p & 0xC0) == 0x80) {
            p++;
        } else {
            width++;
            p++;
        }
    }
    return width;
}

void render_output(const SysInfo *info, const Config *cfg) {
    static const unsigned char logo_txt[] = {
#embed "../logo.txt"
    };
    const size_t logo_txt_len = sizeof(logo_txt);

    char raw[logo_txt_len + 1];
    memcpy(raw, logo_txt, logo_txt_len);
    raw[logo_txt_len] = '\0';

    char *logo_lines[MAX_LOGO_LINES] = {0};
    int logo_count = 0;
    size_t max_width = 0;

    char *p = raw;
    while (*p && logo_count < MAX_LOGO_LINES) {
        logo_lines[logo_count] = p;
        char *nl = strchr(p, '\n');
        if (nl) {
            *nl = '\0';
            p = nl + 1;
        } else {
            p += strlen(p);
        }
        size_t byte_len = strlen(logo_lines[logo_count]);
        if (byte_len > 0 && logo_lines[logo_count][byte_len - 1] == '\r') {
            logo_lines[logo_count][--byte_len] = '\0';
        }
        size_t vis_len = visible_width(logo_lines[logo_count]);
        if (vis_len > max_width) max_width = vis_len;
        logo_count++;
    }

    char color_code[16];
    snprintf(color_code, sizeof(color_code), "\033[%dm", cfg->accent_color);

    char info_lines[MAX_MODULES][MAX_STR + 128];
    int n = 0;

    for (int i = 0; i < cfg->module_count && n < MAX_MODULES; i++) {
        const char *m = cfg->modules[i];
        if (strcmp(m, "title") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%s%s" C_RESET, color_code, info->user_host);
        else if (strcmp(m, "separator") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), "----------------");
        else if (strcmp(m, "os") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sOS: " C_RESET "%s", color_code, info->os);
        else if (strcmp(m, "os_age") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sOS Age: " C_RESET "%s", color_code, info->os_age);
        else if (strcmp(m, "kernel") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sKernel: " C_RESET "%s", color_code, info->kernel);
        else if (strcmp(m, "packages") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sPackages: " C_RESET "%s", color_code, info->packages);
        else if (strcmp(m, "uptime") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sUptime: " C_RESET "%s", color_code, info->uptime);
        else if (strcmp(m, "shell") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sShell: " C_RESET "%s", color_code, info->shell);
        else if (strcmp(m, "terminal") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sTerminal: " C_RESET "%s", color_code, info->terminal);
        else if (strcmp(m, "wm") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sWM/DE: " C_RESET "%s", color_code, info->wm);
        else if (strcmp(m, "cpu") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sCPU: " C_RESET "%s", color_code, info->cpu);
        else if (strcmp(m, "memory") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sMemory: " C_RESET "%s", color_code, info->memory);
        else if (strcmp(m, "disk") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), C_BOLD "%sDisk (/): " C_RESET "%s", color_code, info->disk);
        else if (strcmp(m, "break") == 0)
            snprintf(info_lines[n++], sizeof(info_lines[0]), " ");
        else if (strcmp(m, "colors") == 0 && n + 1 < MAX_MODULES) {
            snprintf(info_lines[n++], sizeof(info_lines[0]),
                     "\033[40m   \033[41m   \033[42m   \033[43m   \033[44m   \033[45m   \033[46m   \033[47m   " C_RESET);
            snprintf(info_lines[n++], sizeof(info_lines[0]),
                     "\033[100m   \033[101m   \033[102m   \033[103m   \033[104m   \033[105m   \033[106m   \033[107m   " C_RESET);
        }
    }

    int total_rows = logo_count > n ? logo_count : n;

    printf("\n");
    for (int i = 0; i < total_rows; i++) {
        const char *l_str = (i < logo_count) ? logo_lines[i] : "";
        const char *r_str = (i < n) ? info_lines[i] : "";
        size_t pad = max_width - visible_width(l_str);

        printf("%s%s" C_RESET "%*s  %s\n", color_code, l_str, (int)pad, "", r_str);
    }
    printf("\n");
}