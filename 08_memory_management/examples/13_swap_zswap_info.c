#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>

#define PAGEOUT_SIZE (64U << 20)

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

static long major_faults(void)
{
    struct rusage usage;

    if (getrusage(RUSAGE_SELF, &usage) < 0)
        return -1;

    return usage.ru_majflt;
}

static void pageout_experiment(void)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *mapped;
    size_t i;
    long before;
    long after;

    if (page_size <= 0) {
        fprintf(stderr, "sysconf(_SC_PAGESIZE) failed\n");
        return;
    }

    mapped = mmap(NULL, PAGEOUT_SIZE,
                  PROT_READ | PROT_WRITE,
                  MAP_PRIVATE | MAP_ANONYMOUS,
                  -1, 0);
    if (mapped == MAP_FAILED) {
        fprintf(stderr, "mmap: %s\n", strerror(errno));
        return;
    }

    for (i = 0; i < PAGEOUT_SIZE; i += (size_t)page_size)
        mapped[i] = (unsigned char)(i / (size_t)page_size);

    before = major_faults();
    if (madvise(mapped, PAGEOUT_SIZE, MADV_PAGEOUT) < 0) {
        fprintf(stderr, "madvise(PAGEOUT): %s\n", strerror(errno));
        munmap(mapped, PAGEOUT_SIZE);
        return;
    }

    mapped[0] = 0x5A;
    after = major_faults();

    printf("\n=== optional MADV_PAGEOUT ===\n");
    printf("major_fault_delta=%ld\n", after - before);
    print_file("/proc/self/status");

    munmap(mapped, PAGEOUT_SIZE);
}

int main(int argc, char **argv)
{
    print_file("/proc/swaps");
    print_file("/proc/meminfo");
    print_file("/proc/vmstat");
    print_file("/proc/self/status");
    print_file("/sys/module/zswap/parameters/enabled");
    print_file("/sys/module/zswap/parameters/compressor");
    print_file("/sys/module/zswap/parameters/zpool");
    print_file("/sys/module/zswap/parameters/max_pool_percent");
    print_file("/sys/kernel/debug/zswap");

    if (argc == 2 && strcmp(argv[1], "--pageout") == 0)
        pageout_experiment();
    else if (argc > 1)
        printf("unknown argument: %s\n", argv[1]);

    return EXIT_SUCCESS;
}
