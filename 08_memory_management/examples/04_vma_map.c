#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

static void print_maps_line(uintptr_t address)
{
    FILE *maps = fopen("/proc/self/maps", "r");
    char line[512];

    if (!maps) {
        printf("maps unavailable: %s\n", strerror(errno));
        return;
    }

    while (fgets(line, sizeof(line), maps)) {
        uintptr_t start;
        uintptr_t end;
        char *dash = strchr(line, '-');
        char *save;

        if (!dash)
            continue;

        *dash = '\0';
        start = (uintptr_t)strtoull(line, NULL, 16);
        save = dash + 1;
        end = (uintptr_t)strtoull(save, NULL, 16);

        if (address >= start && address < end) {
            printf("maps: %s-%s", line, save);
            break;
        }
    }

    fclose(maps);
}

static void print_address(const char *name, void *address)
{
    printf("%s=0x%lx\n", name, (unsigned long)(uintptr_t)address);
}

int main(void)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *anonymous;
    unsigned char *file_mapped;
    unsigned char *heap;
    char temporary[] = "/tmp/linux_mem_vma_XXXXXX";
    int fd;

    if (page_size <= 0) {
        fprintf(stderr, "sysconf(_SC_PAGESIZE) failed\n");
        return EXIT_FAILURE;
    }

    heap = malloc((size_t)page_size);
    if (!heap) {
        fprintf(stderr, "malloc failed\n");
        return EXIT_FAILURE;
    }
    heap[0] = 0x41;

    anonymous = mmap(NULL, (size_t)page_size,
                     PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS,
                     -1, 0);
    if (anonymous == MAP_FAILED) {
        fprintf(stderr, "anonymous mmap: %s\n", strerror(errno));
        free(heap);
        return EXIT_FAILURE;
    }
    anonymous[0] = 0x42;

    fd = mkstemp(temporary);
    if (fd < 0) {
        fprintf(stderr, "mkstemp: %s\n", strerror(errno));
        munmap(anonymous, (size_t)page_size);
        free(heap);
        return EXIT_FAILURE;
    }

    if (ftruncate(fd, page_size) < 0) {
        fprintf(stderr, "ftruncate: %s\n", strerror(errno));
        close(fd);
        unlink(temporary);
        munmap(anonymous, (size_t)page_size);
        free(heap);
        return EXIT_FAILURE;
    }

    file_mapped = mmap(NULL, (size_t)page_size,
                       PROT_READ | PROT_WRITE,
                       MAP_SHARED,
                       fd, 0);
    if (file_mapped == MAP_FAILED) {
        fprintf(stderr, "file mmap: %s\n", strerror(errno));
        close(fd);
        unlink(temporary);
        munmap(anonymous, (size_t)page_size);
        free(heap);
        return EXIT_FAILURE;
    }
    file_mapped[0] = 0x43;

    printf("page_size=%ld\n", page_size);
    print_address("heap_malloc", heap);
    print_address("anonymous_mmap", anonymous);
    print_address("file_mmap", file_mapped);

    printf("\n-- heap VMA --\n");
    print_maps_line((uintptr_t)heap);
    printf("\n-- anonymous VMA --\n");
    print_maps_line((uintptr_t)anonymous);
    printf("\n-- file-backed VMA --\n");
    print_maps_line((uintptr_t)file_mapped);

    if (mprotect(anonymous, (size_t)page_size, PROT_READ) < 0) {
        fprintf(stderr, "mprotect: %s\n", strerror(errno));
    } else {
        printf("\n-- anonymous VMA after PROT_READ --\n");
        print_maps_line((uintptr_t)anonymous);
    }

    printf("\nactual_vma=kernel-internal-not-readable-from-user-space\n");
    printf("actual_pgd=kernel-internal-not-readable-from-user-space\n");

    munmap(file_mapped, (size_t)page_size);
    close(fd);
    unlink(temporary);
    munmap(anonymous, (size_t)page_size);
    free(heap);

    return EXIT_SUCCESS;
}
