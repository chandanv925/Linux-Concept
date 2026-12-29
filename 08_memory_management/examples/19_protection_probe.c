#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/utsname.h>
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
    struct utsname system_info;
    const long page_size = sysconf(_SC_PAGESIZE);
    unsigned char *mapped;
    uintptr_t address;

    if (page_size <= 0) {
        fprintf(stderr, "sysconf(_SC_PAGESIZE) failed\n");
        return EXIT_FAILURE;
    }

    if (uname(&system_info) < 0) {
        fprintf(stderr, "uname: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    printf("machine=%s\n", system_info.machine);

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

    printf("\n-- initial PROT_READ|PROT_WRITE --\n");
    print_maps_line(address);

    if (mprotect(mapped, (size_t)page_size, PROT_READ) < 0) {
        fprintf(stderr, "mprotect(PROT_READ): %s\n", strerror(errno));
    } else {
        printf("\n-- after PROT_READ --\n");
        print_maps_line(address);
    }

    if (mprotect(mapped, (size_t)page_size, PROT_NONE) < 0) {
        fprintf(stderr, "mprotect(PROT_NONE): %s\n", strerror(errno));
    } else {
        printf("\n-- after PROT_NONE --\n");
        print_maps_line(address);
    }

    if (mprotect(mapped, (size_t)page_size,
                 PROT_READ | PROT_WRITE) < 0) {
        fprintf(stderr, "restore PROT_READ|PROT_WRITE: %s\n",
                strerror(errno));
    } else {
        printf("\n-- restored PROT_READ|PROT_WRITE --\n");
        print_maps_line(address);
    }

    print_file("/proc/self/status");
    printf("\narm_pan_pxn_xn=not-readable-from-user-space\n");

    munmap(mapped, (size_t)page_size);
    return EXIT_SUCCESS;
}
