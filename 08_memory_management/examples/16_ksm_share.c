#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define KSM_RANGE (2U << 20)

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

static void print_ksm_counters(void)
{
    print_file("/sys/kernel/mm/ksm/pages_shared");
    print_file("/sys/kernel/mm/ksm/pages_sharing");
    print_file("/sys/kernel/mm/ksm/pages_unshared");
    print_file("/sys/kernel/mm/ksm/pages_volatile");
    print_file("/sys/kernel/mm/ksm/full_scans");
}

static void ksm_experiment(void)
{
    unsigned char *left;
    unsigned char *right;
    size_t i;

    left = mmap(NULL, KSM_RANGE,
                PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS,
                -1, 0);
    if (left == MAP_FAILED) {
        fprintf(stderr, "left mmap: %s\n", strerror(errno));
        return;
    }

    right = mmap(NULL, KSM_RANGE,
                 PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS,
                 -1, 0);
    if (right == MAP_FAILED) {
        fprintf(stderr, "right mmap: %s\n", strerror(errno));
        munmap(left, KSM_RANGE);
        return;
    }

    for (i = 0; i < KSM_RANGE; i++)
        left[i] = (unsigned char)(i & 0xFF);

    memcpy(right, left, KSM_RANGE);

    if (madvise(left, KSM_RANGE, MADV_MERGEABLE) < 0)
        fprintf(stderr, "left MADV_MERGEABLE: %s\n", strerror(errno));
    if (madvise(right, KSM_RANGE, MADV_MERGEABLE) < 0)
        fprintf(stderr, "right MADV_MERGEABLE: %s\n", strerror(errno));

    printf("\n=== before KSM sleep ===\n");
    print_ksm_counters();

    sleep(2);

    printf("\n=== after KSM sleep ===\n");
    print_ksm_counters();

    right[0] = 0xFF;
    printf("cow_write_right_first_byte=%u\n", (unsigned)right[0]);

    if (madvise(left, KSM_RANGE, MADV_UNMERGEABLE) < 0)
        fprintf(stderr, "left MADV_UNMERGEABLE: %s\n", strerror(errno));
    if (madvise(right, KSM_RANGE, MADV_UNMERGEABLE) < 0)
        fprintf(stderr, "right MADV_UNMERGEABLE: %s\n", strerror(errno));

    munmap(left, KSM_RANGE);
    munmap(right, KSM_RANGE);
}

int main(int argc, char **argv)
{
    print_file("/sys/kernel/mm/ksm/run");
    print_file("/sys/kernel/mm/ksm/sleep_millisecs");
    print_file("/sys/kernel/mm/ksm/pages_to_scan");
    print_ksm_counters();

    if (argc == 2 && strcmp(argv[1], "--ksm") == 0)
        ksm_experiment();
    else if (argc > 1)
        printf("unknown argument: %s\n", argv[1]);

    return EXIT_SUCCESS;
}
