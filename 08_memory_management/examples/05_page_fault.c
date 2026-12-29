#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

static long minor_faults(void)
{
    struct rusage usage;

    if (getrusage(RUSAGE_SELF, &usage) < 0)
        return -1;

    return usage.ru_minflt;
}

static void print_fault_delta(const char *label,
                              long before,
                              long after)
{
    printf("%s: minor_faults_before=%ld after=%ld delta=%ld\n",
           label, before, after, after - before);
}

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Warray-bounds"
static __attribute__((noinline)) void invalid_access_child(void)
{
    volatile int *invalid = (volatile int *)(uintptr_t)1;

    *invalid = 1;
    _exit(EXIT_FAILURE);
}
#pragma GCC diagnostic pop

int main(void)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *mapped;
    long before;
    long after;
    pid_t child;
    int status;

    if (page_size <= 0) {
        fprintf(stderr, "sysconf(_SC_PAGESIZE) failed\n");
        return EXIT_FAILURE;
    }

    before = minor_faults();
    mapped = mmap(NULL, (size_t)page_size,
                  PROT_READ | PROT_WRITE,
                  MAP_PRIVATE | MAP_ANONYMOUS,
                  -1, 0);
    if (mapped == MAP_FAILED) {
        fprintf(stderr, "mmap: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    mapped[0] = 0x5A;
    after = minor_faults();
    print_fault_delta("first anonymous write", before, after);

    before = minor_faults();
    if (madvise(mapped, (size_t)page_size, MADV_DONTNEED) < 0) {
        fprintf(stderr, "madvise(DONTNEED): %s\n", strerror(errno));
        munmap(mapped, (size_t)page_size);
        return EXIT_FAILURE;
    }
    mapped[0] = 0xA5;
    after = minor_faults();
    print_fault_delta("after MADV_DONTNEED write", before, after);

    printf("mapped_virtual_address=0x%lx\n",
           (unsigned long)(uintptr_t)mapped);
    printf("minor_fault_counter_is_environment-dependent\n");

    child = fork();
    if (child < 0) {
        fprintf(stderr, "fork: %s\n", strerror(errno));
        munmap(mapped, (size_t)page_size);
        return EXIT_FAILURE;
    }

    if (child == 0)
        invalid_access_child();

    if (waitpid(child, &status, 0) < 0) {
        fprintf(stderr, "waitpid: %s\n", strerror(errno));
        munmap(mapped, (size_t)page_size);
        return EXIT_FAILURE;
    }

    if (WIFSIGNALED(status)) {
        printf("invalid_access_child_signal=%d\n", WTERMSIG(status));
    } else {
        printf("invalid_access_child_status=unexpected\n");
    }

    munmap(mapped, (size_t)page_size);
    return EXIT_SUCCESS;
}
