/* Задачи 8, 9. Упрощённый ls: ls [-l] [-a] [каталог...] */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <pwd.h>
#include <grp.h>
#include <time.h>
#include <limits.h>

static int opt_l, opt_a;

static int cmp(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static void mode_str(mode_t m, char *s)
{
    strcpy(s, "----------");
    if (S_ISDIR(m)) s[0] = 'd';
    else if (S_ISLNK(m)) s[0] = 'l';
    else if (S_ISCHR(m)) s[0] = 'c';
    else if (S_ISBLK(m)) s[0] = 'b';
    const char *r = "rwxrwxrwx";
    for (int i = 0; i < 9; i++)
        if (m & (mode_t)(0400 >> i)) s[i + 1] = r[i];
}

static void print_long(const char *dir, const char *name)
{
    char path[PATH_MAX], ms[11], tm[32];
    struct stat st;
    snprintf(path, sizeof path, "%s/%s", dir, name);
    if (lstat(path, &st) != 0) { perror(path); return; }
    mode_str(st.st_mode, ms);
    struct passwd *pw = getpwuid(st.st_uid);
    struct group *gr = getgrgid(st.st_gid);
    strftime(tm, sizeof tm, "%b %e %H:%M", localtime(&st.st_mtime));
    printf("%s %2lu %-8s %-8s %8lld %s %s\n", ms, (unsigned long)st.st_nlink,
           pw ? pw->pw_name : "?", gr ? gr->gr_name : "?",
           (long long)st.st_size, tm, name);
}

static int list_dir(const char *dir)
{
    DIR *d = opendir(dir);
    if (!d) { perror(dir); return 1; }
    char **names = NULL;
    size_t n = 0, cap = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (!opt_a && e->d_name[0] == '.') continue;
        if (n == cap) {
            cap = cap ? cap * 2 : 16;
            char **t = realloc(names, cap * sizeof *names);
            if (!t) { perror("realloc"); break; }
            names = t;
        }
        names[n++] = strdup(e->d_name);
    }
    closedir(d);
    if (n) qsort(names, n, sizeof *names, cmp);
    for (size_t i = 0; i < n; i++) {
        if (opt_l) print_long(dir, names[i]);
        else printf("%s\n", names[i]);
        free(names[i]);
    }
    free(names);
    return 0;
}

int main(int argc, char **argv)
{
    int c, rc = 0;
    while ((c = getopt(argc, argv, "la")) != -1) {
        if (c == 'l') opt_l = 1;
        else if (c == 'a') opt_a = 1;
        else { fprintf(stderr, "usage: %s [-l] [-a] [dir...]\n", argv[0]); return 2; }
    }
    if (optind >= argc) return list_dir(".");
    for (int i = optind; i < argc; i++) {
        if (argc - optind > 1) printf("%s:\n", argv[i]);
        rc |= list_dir(argv[i]);
    }
    return rc;
}
