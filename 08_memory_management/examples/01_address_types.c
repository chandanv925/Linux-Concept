#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

static int read_pfn(uintptr_t virtual_address, uint64_t *pfn)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    const uint64_t entry_size = sizeof(uint64_t);
    const uint64_t page_index =
        (uint64_t)virtual_address / (uint64_t)page_size;
    const off_t offset = (off_t)(page_index * entry_size);
    uint64_t entry;
    ssize_t result;
    int fd;

    if (page_size <= 0)
        return -1;

    fd = open("/proc/self/pagemap", O_RDONLY);
    if (fd < 0)
        return -1;

    if (lseek(fd, offset, SEEK_SET) < 0) {
        close(fd);
        return -1;
    }

    result = read(fd, &entry, sizeof(entry));
    close(fd);

    if (result != (ssize_t)sizeof(entry))
        return -1;

    if ((entry & (UINT64_C(1) << 63)) == 0)
        return -2;

    if ((entry & (UINT64_C(1) << 62)) != 0)
        return -3;

    *pfn = entry & ((UINT64_C(1) << 55) - 1);
    return 0;
}

static void print_maps_line(uintptr_t address)
{
    FILE *maps = fopen("/proc/self/maps", "r");
    char line[512];

    if (!maps) {
        printf("maps: unavailable: %s\n", strerror(errno));
        return;
    }

    while (fgets(line, sizeof(line), maps)) {
        uintptr_t start;
        uintptr_t end;
        char *dash;

        dash = strchr(line, '-');
        if (!dash)
            continue;

        *dash = '\0';
        start = (uintptr_t)strtoull(line, NULL, 16);
        end = (uintptr_t)strtoull(dash + 1, NULL, 16);

        if (address >= start && address < end) {
            printf("maps: %s", line);
            printf("-%s", dash + 1);
            break;
        }
    }

    fclose(maps);
}

int main(void)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    const size_t allocation_size = (size_t)page_size;
    unsigned char *mapped;
    uintptr_t virtual_address;
    uintptr_t page_offset;
    uint64_t pfn = 0;
    int pfn_result;

    if (page_size <= 0) {
        fprintf(stderr, "sysconf(_SC_PAGESIZE) failed\n");
        return EXIT_FAILURE;
    }

    mapped = mmap(NULL, allocation_size,
                  PROT_READ | PROT_WRITE,
                  MAP_PRIVATE | MAP_ANONYMOUS,
                  -1, 0);
    if (mapped == MAP_FAILED) {
        fprintf(stderr, "mmap: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    mapped[0] = 0x5A;
    virtual_address = (uintptr_t)mapped;
    page_offset = virtual_address % (uintptr_t)page_size;

    printf("page_size=%ld\n", page_size);
    printf("virtual_address=0x%lx\n", (unsigned long)virtual_address);
    printf("virtual_page=0x%lx\n",
           (unsigned long)(virtual_address / (uintptr_t)page_size));
    printf("page_offset=0x%lx\n", (unsigned long)page_offset);

    pfn_result = read_pfn(virtual_address, &pfn);
    if (pfn_result == 0) {
        uint64_t physical_address =
            (pfn * (uint64_t)page_size) + (uint64_t)page_offset;

        printf("pfn=%llu\n", (unsigned long long)pfn);
        printf("physical_address=0x%llx\n",
               (unsigned long long)physical_address);
    } else if (pfn_result == -2) {
        printf("pfn=not-present\n");
    } else if (pfn_result == -3) {
        printf("pfn=swap-entry\n");
    } else {
        printf("pfn=unavailable: %s\n", strerror(errno));
    }

    print_maps_line(virtual_address);

    if (munmap(mapped, allocation_size) < 0) {
        fprintf(stderr, "munmap: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
