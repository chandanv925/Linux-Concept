#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>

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
    print_file("/proc/self/oom_score");
    print_file("/proc/self/oom_score_adj");
    print_file("/proc/self/status");
    print_file("/proc/sys/vm/overcommit_memory");
    print_file("/proc/sys/vm/overcommit_ratio");
    print_file("/proc/sys/vm/panic_on_oom");
    print_file("/proc/sys/vm/oom_kill_allocating_task");

    printf("\nread_only=true; OOM not triggered\n");
    return EXIT_SUCCESS;
}
