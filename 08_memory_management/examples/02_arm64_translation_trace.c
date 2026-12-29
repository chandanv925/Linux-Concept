#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/utsname.h>
#include <unistd.h>

static int read_pfn(uintptr_t virtual_address, uint64_t *pfn)
{
    const long page_size = sysconf(_SC_PAGESIZE);
    const uint64_t page_index =
        (uint64_t)virtual_address / (uint64_t)page_size;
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

static void print_cpu_features(void)
{
    FILE *cpuinfo = fopen("/proc/cpuinfo", "r");
    char line[512];
    int printed = 0;

    if (!cpuinfo) {
        printf("cpu_features=unavailable\n");
        return;
    }

    while (fgets(line, sizeof(line), cpuinfo)) {
        if (strncmp(line, "Features", 8) == 0 ||
            strncmp(line, "flags", 5) == 0) {
            printf("%s", line);
            printed = 1;
            break;
        }
    }

    fclose(cpuinfo);

    if (!printed)
        printf("cpu_features=not-found\n");
}

int main(void)
{
    struct utsname system_info;
    const long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *mapped;
    uintptr_t virtual_address;
    uintptr_t page_offset;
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
    } else {
        printf("arm64=false; ARM64 MMU state is not available\n");
    }

    print_cpu_features();

    mapped = mmap(NULL, (size_t)page_size,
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

    printf("virtual_address=0x%lx\n", (unsigned long)virtual_address);
    printf("virtual_page_index=0x%lx\n",
           (unsigned long)(virtual_address / (uintptr_t)page_size));
    printf("page_offset=0x%lx\n", (unsigned long)page_offset);

    pfn_result = read_pfn(virtual_address, &pfn);
    if (pfn_result == 0) {
        printf("pfn=%llu\n", (unsigned long long)pfn);
        printf("physical_address_calculation=0x%llx\n",
               (unsigned long long)((pfn * (uint64_t)page_size) +
                                    (uint64_t)page_offset));
    } else if (pfn_result == -2) {
        printf("pfn=not-present\n");
    } else if (pfn_result == -3) {
        printf("pfn=swap-entry\n");
    } else {
        printf("pfn=unavailable: %s\n", strerror(errno));
    }

    printf("ttbr0=not-readable-from-user-space\n");
    printf("ttbr1=not-readable-from-user-space\n");
    printf("asid=not-readable-from-user-space\n");
    printf("tlb_contents=not-readable-from-user-space\n");
    printf("esr_far=not-readable-from-user-space\n");

    if (munmap(mapped, (size_t)page_size) < 0) {
        fprintf(stderr, "munmap: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
