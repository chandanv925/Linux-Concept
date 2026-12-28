#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t stop_requested;
static volatile sig_atomic_t user_signal_count;

static void write_message(const char *message, size_t length)
{
    ssize_t unused;

    unused = write(STDERR_FILENO, message, length);
    (void)unused;
}

static void signal_handler(int signal_number)
{
    if (signal_number == SIGUSR1) {
        ++user_signal_count;
        write_message("signal: SIGUSR1 received\n",
                      sizeof("signal: SIGUSR1 received\n") - 1);
        return;
    }

    stop_requested = 1;

    if (signal_number == SIGINT)
        write_message("signal: SIGINT received; stopping\n",
                      sizeof("signal: SIGINT received; stopping\n") - 1);
    else if (signal_number == SIGTERM)
        write_message("signal: SIGTERM received; stopping\n",
                      sizeof("signal: SIGTERM received; stopping\n") - 1);
    else
        write_message("signal: unexpected signal received; stopping\n",
                      sizeof("signal: unexpected signal received; stopping\n") - 1);
}

static int install_handler(int signal_number)
{
    struct sigaction action;

    memset(&action, 0, sizeof(action));
    action.sa_handler = signal_handler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESTART;

    if (sigaction(signal_number, &action, NULL) < 0) {
        fprintf(stderr, "sigaction(%d): %s\n",
                signal_number, strerror(errno));
        return -1;
    }

    return 0;
}

int main(void)
{
    unsigned long iteration = 0;

    if (install_handler(SIGINT) < 0 ||
        install_handler(SIGTERM) < 0 ||
        install_handler(SIGUSR1) < 0)
        return EXIT_FAILURE;

    printf("PID %ld: waiting for signals\n", (long)getpid());
    printf("Try: kill -USR1 %ld\n", (long)getpid());
    printf("Stop with: kill -INT %ld or kill -TERM %ld\n",
           (long)getpid(), (long)getpid());
    fflush(stdout);

    while (!stop_requested) {
        ++iteration;

        if ((iteration % 1000000UL) == 0) {
            printf("running: iteration=%lu SIGUSR1 count=%d\n",
                   iteration, (int)user_signal_count);
            fflush(stdout);
        }

        pause();
    }

    printf("shutdown: SIGUSR1 count=%d\n", (int)user_signal_count);
    return EXIT_SUCCESS;
}
