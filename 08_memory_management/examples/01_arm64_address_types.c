#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/auxv.h>
#include <sys/mman.h>
#include <sys/utsname.h>
#include <unistd.h>

static int read_pfn(uintptr_t address, uint64_t *pfn)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    const uint64_t page_index =
        (uint64_t)address / (uint64_t)page_size;
    const off_t offset = (off_t)(page_index * sizeof(uint64_t));
    uint64_t entry;
    ssize_t result;
    int fd;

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

int main(void)
{
    struct utsname system_info;
    const long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *mapped;
    uintptr_t address;
    uint64_t pfn = 0;
    int pfn_result;

    if (page_size <= 0) {
        fprintf(stderr, "sysconf(_SC_PAGESIZE) failed\n");
        return EXIT_FAILURE;
    }

    if (uname(&system_info) < 0) {
        fprintf(stderr, "uname: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    printf("machine=%s\n", system_info.machine);
    printf("page_size=%ld\n", page_size);

    if (strcmp(system_info.machine, "aarch64") == 0 ||
        strcmp(system_info.machine, "arm64") == 0) {
        printf("arm64=true\n");
        printf("at_hwcap=0x%lx\n", getauxval(AT_HWCAP));
        printf("at_hwcap2=0x%lx\n", getauxval(AT_HWCAP2));
    } else {
        printf("arm64=false; AT_HWCAP ARM64 features unavailable\n");
    }

    mapped = mmap(NULL, (size_t)page_size,
                  PROT_READ | PROT_WRITE,
                  MAP_PRIVATE | MAP_ANONYMOUS,
                  -1, 0);
    if (mapped == MAP_FAILED) {
        fprintf(stderr, "mmap: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    mapped[0] = 0x5A;
    address = (uintptr_t)mapped;

    printf("virtual_address=0x%lx\n", (unsigned long)address);
    printf("virtual_page=0x%lx\n",
           (unsigned long)(address / (uintptr_t)page_size));
    printf("page_offset=0x%lx\n",
           (unsigned long)(address % (uintptr_t)page_size));

    pfn_result = read_pfn(address, &pfn);
    if (pfn_result == 0) {
        printf("pfn=%llu\n", (unsigned long long)pfn);
        printf("physical_address_calculation=0x%llx\n",
               (unsigned long long)((pfn * (uint64_t)page_size) +
                                    (address % (uintptr_t)page_size)));
    } else if (pfn_result == -2) {
        printf("pfn=not-present\n");
    } else if (pfn_result == -3) {
        printf("pfn=swap-entry\n");
    } else {
        printf("pfn=unavailable: %s\n", strerror(errno));
    }

    print_maps_line(address);

    printf("ttbr0=not-readable-from-user-space\n");
    printf("ttbr1=not-readable-from-user-space\n");
    printf("asid=not-readable-from-user-space\n");
    printf("tlb_contents=not-readable-from-user-space\n");
    printf("smmu_domain=not-readable-from-user-space\n");

    munmap(mapped, (size_t)page_size);
    return EXIT_SUCCESS;
}
