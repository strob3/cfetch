#include "fetch.h"
#include <stdio.h>
#include <string.h>
#include <sys/statvfs.h>

void get_hw_info(SysInfo *info, const Config *cfg) {
    if (has_module(cfg, "cpu")) {
        snprintf(info->cpu, MAX_STR, "Unknown CPU");
        FILE *fp = fopen("/proc/cpuinfo", "r");
        if (fp) {
            char line[256];
            while (fgets(line, sizeof(line), fp)) {
                if (strncmp(line, "model name", 10) == 0) {
                    char *colon = strchr(line, ':');
                    if (colon) {
                        colon += 2;
                        colon[strcspn(colon, "\n")] = '\0';
                        snprintf(info->cpu, MAX_STR, "%s", colon);
                        break;
                    }
                }
            }
            fclose(fp);
        }
    }

    if (has_module(cfg, "memory")) {
        long total_kb = 0, avail_kb = 0;
        FILE *fp = fopen("/proc/meminfo", "r");
        if (fp) {
            char line[256];
            while (fgets(line, sizeof(line), fp)) {
                if (strncmp(line, "MemTotal:", 9) == 0) {
                    sscanf(line + 9, "%ld", &total_kb);
                } else if (strncmp(line, "MemAvailable:", 13) == 0) {
                    sscanf(line + 13, "%ld", &avail_kb);
                }
                if (total_kb && avail_kb) break;
            }
            fclose(fp);
        }

        if (total_kb > 0) {
            double used_gib = (total_kb - avail_kb) / 1048576.0;
            double total_gib = total_kb / 1048576.0;
            int pct = (int)(((total_kb - avail_kb) * 100) / total_kb);
            snprintf(info->memory, MAX_STR, "%.2f GiB / %.2f GiB (%d%%)", used_gib, total_gib, pct);
        } else {
            snprintf(info->memory, MAX_STR, "Unknown");
        }
    }

    if (has_module(cfg, "disk")) {
        struct statvfs st;
        if (statvfs("/", &st) == 0 && st.f_blocks > 0) {
            unsigned long long total_bytes = (unsigned long long)st.f_blocks * st.f_frsize;
            unsigned long long free_bytes = (unsigned long long)st.f_bfree * st.f_frsize;
            unsigned long long used_bytes = total_bytes - free_bytes;

            double used_gib = used_bytes / 1073741824.0;
            double total_gib = total_bytes / 1073741824.0;
            int pct = (int)((used_bytes * 100) / total_bytes);
            snprintf(info->disk, MAX_STR, "%.2f GiB / %.2f GiB (%d%%)", used_gib, total_gib, pct);
        } else {
            snprintf(info->disk, MAX_STR, "Unknown");
        }
    }
}