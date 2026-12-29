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

static void print_compaction_sysfs(void)
{
    DIR *dir = opendir("/sys/kernel/mm/compaction");
    struct dirent *entry;

    if (!dir) {
        printf("/sys/kernel/mm/compaction: unavailable\n");
        return;
    }

    while ((entry = readdir(dir))) {
        char path[512];

        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        snprintf(path, sizeof(path),
                 "/sys/kernel/mm/compaction/%s", entry->d_name);
        print_file(path);
    }

    closedir(dir);
}

int main(void)
{
    print_file("/proc/buddyinfo");
    print_file("/proc/pagetypeinfo");
    print_file("/proc/vmstat");
    print_file("/proc/zoneinfo");
    print_compaction_sysfs();

    printf("\nread_only=true; compact_memory not written\n");
    return EXIT_SUCCESS;
}
