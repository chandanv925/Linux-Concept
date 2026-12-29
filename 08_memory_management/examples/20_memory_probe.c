#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define PROBE_SIZE (64U << 20)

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

int main(void)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *mapped;
    size_t i;

    if (page_size <= 0) {
        fprintf(stderr, "sysconf(_SC_PAGESIZE) failed\n");
        return EXIT_FAILURE;
    }

    print_file("/proc/meminfo");
    print_file("/proc/vmstat");
    print_file("/proc/zoneinfo");
    print_file("/proc/buddyinfo");
    print_file("/proc/self/smaps_rollup");
    print_file("/proc/self/status");

    mapped = mmap(NULL, PROBE_SIZE,
                  PROT_READ | PROT_WRITE,
                  MAP_PRIVATE | MAP_ANONYMOUS,
                  -1, 0);
    if (mapped == MAP_FAILED) {
        fprintf(stderr, "mmap: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    for (i = 0; i < PROBE_SIZE; i += (size_t)page_size)
        mapped[i] = (unsigned char)(i / (size_t)page_size);

    printf("\n=== after touching 64 MiB ===\n");
    print_file("/proc/self/smaps_rollup");
    print_file("/proc/self/status");

    if (madvise(mapped, PROBE_SIZE, MADV_DONTNEED) < 0) {
        fprintf(stderr, "madvise(DONTNEED): %s\n", strerror(errno));
        munmap(mapped, PROBE_SIZE);
        return EXIT_FAILURE;
    }

    printf("\n=== after MADV_DONTNEED ===\n");
    print_file("/proc/self/smaps_rollup");

    munmap(mapped, PROBE_SIZE);
    return EXIT_SUCCESS;
}
