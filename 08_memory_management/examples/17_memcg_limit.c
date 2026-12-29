#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define ALLOC_SIZE (64U << 20)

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

static void read_cgroup_path(char *path, size_t size)
{
    FILE *file = fopen("/proc/self/cgroup", "r");
    char line[512];

    path[0] = '\0';
    if (!file)
        return;

    while (fgets(line, sizeof(line), file)) {
        char *colon1 = strchr(line, ':');
        char *colon2;

        if (!colon1)
            continue;

        colon2 = strchr(colon1 + 1, ':');
        if (!colon2)
            continue;

        if (colon1 + 1 == colon2) {
            char *value = colon2 + 1;
            value[strcspn(value, "\r\n")] = '\0';
            snprintf(path, size, "/sys/fs/cgroup%s", value);
            break;
        }
    }

    fclose(file);
}

static void print_cgroup_files(const char *base)
{
    char path[1024];
    const char *files[] = {
        "memory.current",
        "memory.max",
        "memory.high",
        "memory.min",
        "memory.low",
        "memory.swap.current",
        "memory.swap.max",
        "memory.events",
        "memory.stat",
        NULL
    };
    int i;

    for (i = 0; files[i]; i++) {
        snprintf(path, sizeof(path), "%s/%s", base, files[i]);
        print_file(path);
    }
}

static void allocation_experiment(const char *base)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *mapped;
    size_t i;

    if (page_size <= 0) {
        fprintf(stderr, "sysconf(_SC_PAGESIZE) failed\n");
        return;
    }

    print_cgroup_files(base);

    mapped = mmap(NULL, ALLOC_SIZE,
                  PROT_READ | PROT_WRITE,
                  MAP_PRIVATE | MAP_ANONYMOUS,
                  -1, 0);
    if (mapped == MAP_FAILED) {
        fprintf(stderr, "mmap: %s\n", strerror(errno));
        return;
    }

    for (i = 0; i < ALLOC_SIZE; i += (size_t)page_size)
        mapped[i] = (unsigned char)(i / (size_t)page_size);

    printf("\n=== after 64 MiB anonymous touch ===\n");
    print_cgroup_files(base);

    munmap(mapped, ALLOC_SIZE);
}

int main(int argc, char **argv)
{
    char cgroup_path[1024];

    print_file("/proc/self/cgroup");
    read_cgroup_path(cgroup_path, sizeof(cgroup_path));

    if (cgroup_path[0] == '\0') {
        printf("cgroup v2 path unavailable\n");
        return EXIT_SUCCESS;
    }

    printf("cgroup_v2_path=%s\n", cgroup_path);
    print_cgroup_files(cgroup_path);

    if (argc == 2 && strcmp(argv[1], "--alloc") == 0)
        allocation_experiment(cgroup_path);
    else if (argc > 1)
        printf("unknown argument: %s\n", argv[1]);

    return EXIT_SUCCESS;
}
