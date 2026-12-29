#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define THP_RANGE (2U << 20)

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

static void thp_experiment(void)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *mapped;
    unsigned char *mincore_vec;
    size_t page_count;
    size_t resident = 0;
    size_t i;

    if (page_size <= 0) {
        fprintf(stderr, "sysconf(_SC_PAGESIZE) failed\n");
        return;
    }

    page_count = THP_RANGE / (size_t)page_size;
    mincore_vec = calloc(page_count, 1);
    if (!mincore_vec) {
        fprintf(stderr, "calloc: %s\n", strerror(errno));
        return;
    }

    mapped = mmap(NULL, THP_RANGE,
                  PROT_READ | PROT_WRITE,
                  MAP_PRIVATE | MAP_ANONYMOUS,
                  -1, 0);
    if (mapped == MAP_FAILED) {
        fprintf(stderr, "mmap: %s\n", strerror(errno));
        free(mincore_vec);
        return;
    }

    if (madvise(mapped, THP_RANGE, MADV_HUGEPAGE) < 0) {
        fprintf(stderr, "madvise(HUGEPAGE): %s\n", strerror(errno));
    } else {
        printf("madvise_hugepage=ok\n");
    }

    for (i = 0; i < THP_RANGE; i += (size_t)page_size)
        mapped[i] = (unsigned char)(i / (size_t)page_size);

    if (mincore(mapped, THP_RANGE, mincore_vec) < 0) {
        fprintf(stderr, "mincore: %s\n", strerror(errno));
    } else {
        for (i = 0; i < page_count; i++)
            resident += (mincore_vec[i] & 1) ? 1 : 0;

        printf("resident_pages=%zu/%zu\n", resident, page_count);
    }

    if (madvise(mapped, THP_RANGE, MADV_NOHUGEPAGE) < 0)
        fprintf(stderr, "madvise(NOHUGEPAGE): %s\n", strerror(errno));

    if (madvise(mapped, THP_RANGE, MADV_DONTNEED) < 0)
        fprintf(stderr, "madvise(DONTNEED): %s\n", strerror(errno));

    munmap(mapped, THP_RANGE);
    free(mincore_vec);
}

int main(int argc, char **argv)
{
    print_file("/proc/meminfo");
    print_file("/sys/kernel/mm/transparent_hugepage/enabled");
    print_file("/sys/kernel/mm/transparent_hugepage/defrag");
    print_file("/sys/kernel/mm/transparent_hugepage/shmem_enabled");

    printf("page_size=%ld\n", sysconf(_SC_PAGESIZE));

    if (argc == 2 && strcmp(argv[1], "--thp") == 0)
        thp_experiment();
    else if (argc > 1)
        printf("unknown argument: %s\n", argv[1]);

    return EXIT_SUCCESS;
}
