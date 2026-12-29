#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <unistd.h>

static long minor_faults(void)
{
    struct rusage usage;

    if (getrusage(RUSAGE_SELF, &usage) < 0)
        return -1;

    return usage.ru_minflt;
}

static long major_faults(void)
{
    struct rusage usage;

    if (getrusage(RUSAGE_SELF, &usage) < 0)
        return -1;

    return usage.ru_majflt;
}

int main(void)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    char temporary[] = "/tmp/linux_page_cache_XXXXXX";
    unsigned char *mapped;
    unsigned char mincore_vec;
    long min_before;
    long min_after;
    long maj_before;
    long maj_after;
    int fd;

    if (page_size <= 0) {
        fprintf(stderr, "sysconf(_SC_PAGESIZE) failed\n");
        return EXIT_FAILURE;
    }

    fd = mkstemp(temporary);
    if (fd < 0) {
        fprintf(stderr, "mkstemp: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    if (ftruncate(fd, page_size) < 0) {
        fprintf(stderr, "ftruncate: %s\n", strerror(errno));
        close(fd);
        unlink(temporary);
        return EXIT_FAILURE;
    }

    if (pwrite(fd, "A", 1, 0) != 1) {
        fprintf(stderr, "pwrite: %s\n", strerror(errno));
        close(fd);
        unlink(temporary);
        return EXIT_FAILURE;
    }

    min_before = minor_faults();
    maj_before = major_faults();

    mapped = mmap(NULL, (size_t)page_size,
                  PROT_READ | PROT_WRITE,
                  MAP_SHARED,
                  fd, 0);
    if (mapped == MAP_FAILED) {
        fprintf(stderr, "mmap: %s\n", strerror(errno));
        close(fd);
        unlink(temporary);
        return EXIT_FAILURE;
    }

    mapped[0] = 'B';
    min_after = minor_faults();
    maj_after = major_faults();

    printf("file_mmap_virtual=0x%lx\n",
           (unsigned long)(uintptr_t)mapped);
    printf("minor_fault_delta=%ld\n", min_after - min_before);
    printf("major_fault_delta=%ld\n", maj_after - maj_before);

    if (mincore(mapped, (size_t)page_size, &mincore_vec) < 0) {
        fprintf(stderr, "mincore: %s\n", strerror(errno));
    } else {
        printf("mincore_resident=%d\n",
               (mincore_vec & 1) ? 1 : 0);
    }

    if (msync(mapped, (size_t)page_size, MS_SYNC) < 0) {
        fprintf(stderr, "msync: %s\n", strerror(errno));
    } else {
        printf("msync=ok\n");
    }

    if (madvise(mapped, (size_t)page_size, MADV_DONTNEED) < 0) {
        fprintf(stderr, "madvise(DONTNEED): %s\n", strerror(errno));
    } else {
        printf("madvise_dontneed=ok\n");
    }

    {
        int advise_result =
            posix_fadvise(fd, 0, page_size,
                          POSIX_FADV_DONTNEED);

        if (advise_result != 0) {
            fprintf(stderr, "posix_fadvise(DONTNEED): %s\n",
                    strerror(advise_result));
        } else {
            printf("posix_fadvise_dontneed=ok\n");
        }
    }

    printf("mapped_byte_after_dontneed=%c\n", mapped[0]);

    munmap(mapped, (size_t)page_size);
    close(fd);
    unlink(temporary);

    return EXIT_SUCCESS;
}
