#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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

static void print_node_files(const char *node)
{
    char path[512];

    snprintf(path, sizeof(path),
             "/sys/devices/system/node/%s/cpumap", node);
    print_file(path);

    snprintf(path, sizeof(path),
             "/sys/devices/system/node/%s/distance", node);
    print_file(path);

    snprintf(path, sizeof(path),
             "/sys/devices/system/node/%s/meminfo", node);
    print_file(path);
}

static void print_nodes(void)
{
    DIR *dir = opendir("/sys/devices/system/node");
    struct dirent *entry;

    if (!dir) {
        printf("node sysfs unavailable: %s\n", strerror(errno));
        return;
    }

    while ((entry = readdir(dir))) {
        if (strncmp(entry->d_name, "node", 4) == 0 &&
            entry->d_name[4] >= '0' &&
            entry->d_name[4] <= '9') {
            printf("\n--- %s ---\n", entry->d_name);
            print_node_files(entry->d_name);
        }
    }

    closedir(dir);
}

int main(void)
{
    int cpu = sched_getcpu();

    printf("current_cpu=%d\n", cpu);
    print_file("/proc/zoneinfo");
    print_nodes();
    print_file("/proc/self/numa_maps");

    return EXIT_SUCCESS;
}
