#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void print_file(const char *path)
{
    FILE *file = fopen(path, "r");
    char line[512];

    if (!file) {
        printf("%s: unavailable\n", path);
        return;
    }

    printf("\n=== %s ===\n", path);
    while (fgets(line, sizeof(line), file))
        fputs(line, stdout);

    fclose(file);
}

static void print_slab_sysfs(void)
{
    DIR *dir = opendir("/sys/kernel/slab");
    struct dirent *entry;

    if (!dir) {
        printf("/sys/kernel/slab: unavailable\n");
        return;
    }

    printf("\n=== /sys/kernel/slab ===\n");
    while ((entry = readdir(dir))) {
        if (strcmp(entry->d_name, ".") != 0 &&
            strcmp(entry->d_name, "..") != 0)
            printf("%s\n", entry->d_name);
    }

    closedir(dir);
}

int main(void)
{
    print_file("/proc/slabinfo");
    print_slab_sysfs();
    return EXIT_SUCCESS;
}
