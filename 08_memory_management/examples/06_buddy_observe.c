#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>

static int print_file(const char *path)
{
    FILE *file = fopen(path, "r");
    char line[512];

    if (!file) {
        printf("%s: unavailable\n", path);
        return -1;
    }

    printf("\n=== %s ===\n", path);
    while (fgets(line, sizeof(line), file))
        fputs(line, stdout);

    fclose(file);
    return 0;
}

int main(void)
{
    print_file("/proc/buddyinfo");
    print_file("/proc/pagetypeinfo");
    return EXIT_SUCCESS;
}
