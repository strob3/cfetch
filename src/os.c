#define _GNU_SOURCE
#include "fetch.h"
#include <ctype.h>
#include <dirent.h>
#include <fcntl.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>

static void trim_quotes(char *str) {
    size_t len = strlen(str);
    if (len >= 2 && str[0] == '"' && str[len - 1] == '"') {
        memmove(str, str + 1, len - 2);
        str[len - 2] = '\0';
    }
}

static int count_dir_entries(const char *path) {
    DIR *dir = opendir(path);
    if (!dir) return 0;
    int count = 0;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL) {
        if (ent->d_name[0] != '.') count++;
    }
    closedir(dir);
    return count;
}

static int count_rpm_sqlite(void) {
    const char *db_paths[] = {
        "/usr/lib/sysimage/rpm/rpmdb.sqlite",
        "/var/lib/rpm/rpmdb.sqlite",
        NULL
    };
    sqlite3 *db = NULL;
    int opened = 0;

    for (int i = 0; db_paths[i]; i++) {
        if (sqlite3_open_v2(db_paths[i], &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK) {
            opened = 1;
            break;
        }
        if (db) {
            sqlite3_close(db);
            db = NULL;
        }
    }
    if (!opened) return 0;

    int count = 0;
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM Packages;", -1, &stmt, NULL) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            count = sqlite3_column_int(stmt, 0);
        }
        sqlite3_finalize(stmt);
    }
    sqlite3_close(db);
    return count;
}

static int count_dpkg_packages(void) {
    FILE *fp = fopen("/var/lib/dpkg/status", "r");
    if (!fp) return 0;
    int count = 0;
    char line[512];
    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "Status: install ok installed", 28) == 0) {
            count++;
        }
    }
    fclose(fp);
    return count;
}

static void detect_packages(char *buf, size_t size) {
    int rpm_count = count_rpm_sqlite();
    int pacman_count = (rpm_count == 0) ? count_dir_entries("/var/lib/pacman/local") : 0;
    int dpkg_count = (rpm_count == 0 && pacman_count == 0) ? count_dpkg_packages() : 0;

    int flatpak_count = count_dir_entries("/var/lib/flatpak/app");
    const char *home = getenv("HOME");
    if (home) {
        char user_fp[256];
        snprintf(user_fp, sizeof(user_fp), "%s/.local/share/flatpak/app", home);
        flatpak_count += count_dir_entries(user_fp);
    }

    char parts[2][64];
    int part_count = 0;

    if (rpm_count > 0)
        snprintf(parts[part_count++], sizeof(parts[0]), "%d (rpm)", rpm_count);
    else if (pacman_count > 0)
        snprintf(parts[part_count++], sizeof(parts[0]), "%d (pacman)", pacman_count);
    else if (dpkg_count > 0)
        snprintf(parts[part_count++], sizeof(parts[0]), "%d (dpkg)", dpkg_count);

    if (flatpak_count > 0)
        snprintf(parts[part_count++], sizeof(parts[0]), "%d (flatpak)", flatpak_count);

    if (part_count == 2)
        snprintf(buf, size, "%s, %s", parts[0], parts[1]);
    else if (part_count == 1)
        snprintf(buf, size, "%s", parts[0]);
    else
        snprintf(buf, size, "Unknown");
}

static void detect_os_age(char *buf, size_t size) {
    const char *targets[] = {"/", "/etc/machine-id", "/etc/os-release", "/var/log/anaconda", NULL};
    time_t birth = 0;

    for (int i = 0; targets[i]; i++) {
        struct statx stx;
        if (statx(AT_FDCWD, targets[i], 0, STATX_BTIME, &stx) == 0 &&
            (stx.stx_mask & STATX_BTIME) && stx.stx_btime.tv_sec > 0) {
            birth = stx.stx_btime.tv_sec;
            break;
        }
    }

    if (birth == 0) {
        struct stat st;
        if (stat("/var/log/anaconda", &st) == 0 && st.st_mtime > 0) {
            birth = st.st_mtime;
        }
    }

    if (birth > 0) {
        long days = (long)(time(NULL) - birth) / 86400;
        snprintf(buf, size, "%ldd", days >= 0 ? days : 0);
        return;
    }
    snprintf(buf, size, "Unknown");
}

static int extract_version_from_binary(const char *bin_path, const char *name, char *out, size_t out_size) {
    int fd = open(bin_path, O_RDONLY);
    if (fd < 0) return 0;

    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size <= 0) {
        close(fd);
        return 0;
    }

    size_t len = (size_t)st.st_size;
    const char *map = mmap(NULL, len, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (map == MAP_FAILED) return 0;

    int found = 0;
    if (strcmp(name, "zsh") == 0) {
        const char *needle = "zsh ";
        const char *p = map;
        size_t rem = len;
        while ((p = memmem(p, rem, needle, 4)) != NULL) {
            const char *v = p + 4;
            if (v < map + len && isdigit((unsigned char)*v)) {
                size_t i = 0;
                while (v + i < map + len && (isdigit((unsigned char)v[i]) || v[i] == '.') && i < out_size - 1) {
                    out[i] = v[i];
                    i++;
                }
                if (i >= 3) {
                    out[i] = '\0';
                    found = 1;
                    break;
                }
            }
            p += 4;
            rem = len - (size_t)(p - map);
        }
    } else if (strcmp(name, "bash") == 0) {
        const char *needle = "Bash version ";
        const char *p = memmem(map, len, needle, 13);
        if (p) {
            const char *v = p + 13;
            size_t i = 0;
            while (v + i < map + len && (isdigit((unsigned char)v[i]) || v[i] == '.') && i < out_size - 1) {
                out[i] = v[i];
                i++;
            }
            if (i >= 3) {
                out[i] = '\0';
                found = 1;
            }
        }
    }

    munmap((void *)map, len);
    return found;
}

static void detect_shell(char *buf, size_t size) {
    const char *sh = getenv("SHELL");
    if (!sh || !*sh) {
        snprintf(buf, size, "unknown");
        return;
    }

    const char *sh_base = strrchr(sh, '/');
    const char *name = sh_base ? sh_base + 1 : sh;

    const char *env_ver = NULL;
    if (strcmp(name, "zsh") == 0) env_ver = getenv("ZSH_VERSION");
    else if (strcmp(name, "bash") == 0) env_ver = getenv("BASH_VERSION");
    else if (strcmp(name, "fish") == 0) env_ver = getenv("FISH_VERSION");

    if (env_ver && *env_ver) {
        snprintf(buf, size, "%s %s", name, env_ver);
        return;
    }

    char bin_ver[32];
    if (extract_version_from_binary(sh, name, bin_ver, sizeof(bin_ver))) {
        snprintf(buf, size, "%s %s", name, bin_ver);
        return;
    }

    snprintf(buf, size, "%s", name);
}

static int is_shell_name(const char *name) {
    const char *shells[] = {"sh", "bash", "zsh", "fish", "dash", "ash", "nu", "elvish", NULL};
    for (int i = 0; shells[i]; i++) {
        if (strcmp(name, shells[i]) == 0) return 1;
    }
    return 0;
}

static void detect_terminal(char *buf, size_t size) {
    const char *term_prog = getenv("TERM_PROGRAM");
    if (term_prog && *term_prog) {
        snprintf(buf, size, "%s", term_prog);
        return;
    }

    pid_t pid = getppid();
    for (int depth = 0; depth < 8 && pid > 1; depth++) {
        char path[64], comm[64] = {0};
        snprintf(path, sizeof(path), "/proc/%d/comm", pid);
        FILE *fp = fopen(path, "r");
        if (!fp) break;
        if (fgets(comm, sizeof(comm), fp)) {
            comm[strcspn(comm, "\n")] = '\0';
        }
        fclose(fp);

        if (comm[0] && !is_shell_name(comm) && strcmp(comm, "sudo") != 0 && strcmp(comm, "su") != 0) {
            snprintf(buf, size, "%s", comm);
            return;
        }

        snprintf(path, sizeof(path), "/proc/%d/stat", pid);
        fp = fopen(path, "r");
        if (!fp) break;
        char stat_buf[512];
        if (fgets(stat_buf, sizeof(stat_buf), fp)) {
            char *rparen = strrchr(stat_buf, ')');
            int ppid = 0;
            if (rparen && sscanf(rparen + 2, "%*c %d", &ppid) == 1) {
                pid = (pid_t)ppid;
            } else {
                pid = 0;
            }
        }
        fclose(fp);
    }

    const char *term = getenv("TERM");
    snprintf(buf, size, "%s", (term && *term) ? term : "Unknown");
}

void get_os_info(SysInfo *info, const Config *cfg) {
    int need_title = has_module(cfg, "title");
    int need_kernel = has_module(cfg, "kernel");

    if (need_title || need_kernel) {
        struct utsname uts;
        uname(&uts);
        if (need_title) {
            const char *user = getenv("USER");
            snprintf(info->user_host, MAX_STR, "%s@%s", user ? user : "user", uts.nodename);
        }
        if (need_kernel) {
            snprintf(info->kernel, MAX_STR, "%s %s", uts.sysname, uts.release);
        }
    }

    if (has_module(cfg, "os_age")) {
        detect_os_age(info->os_age, MAX_STR);
    }

    if (has_module(cfg, "packages")) {
        detect_packages(info->packages, MAX_STR);
    }

    if (has_module(cfg, "os")) {
        snprintf(info->os, MAX_STR, "Linux");
        FILE *fp = fopen("/etc/os-release", "r");
        if (fp) {
            char line[256];
            while (fgets(line, sizeof(line), fp)) {
                if (strncmp(line, "PRETTY_NAME=", 12) == 0) {
                    line[strcspn(line, "\n")] = '\0';
                    char *val = line + 12;
                    trim_quotes(val);
                    snprintf(info->os, MAX_STR, "%s", val);
                    break;
                }
            }
            fclose(fp);
        }
    }

    if (has_module(cfg, "uptime")) {
        FILE *fp = fopen("/proc/uptime", "r");
        if (fp) {
            double up_sec = 0;
            if (fscanf(fp, "%lf", &up_sec) == 1) {
                int total_mins = (int)(up_sec / 60);
                int hours = total_mins / 60;
                int mins = total_mins % 60;
                if (hours > 0)
                    snprintf(info->uptime, MAX_STR, "%dh %dm", hours, mins);
                else
                    snprintf(info->uptime, MAX_STR, "%dm", mins);
            }
            fclose(fp);
        }
    }

    if (has_module(cfg, "shell")) {
        detect_shell(info->shell, MAX_STR);
    }

    if (has_module(cfg, "terminal")) {
        detect_terminal(info->terminal, MAX_STR);
    }

    if (has_module(cfg, "wm")) {
        const char *desktop = getenv("XDG_CURRENT_DESKTOP");
        const char *session = getenv("XDG_SESSION_TYPE");
        snprintf(info->wm, MAX_STR, "%s (%s)",
                 desktop ? desktop : "Unknown",
                 session ? session : "tty");
    }
}