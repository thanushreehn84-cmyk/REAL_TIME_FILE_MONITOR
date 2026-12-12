#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>

#include "monitor.h"

static volatile sig_atomic_t reload_requested = 0;
static volatile sig_atomic_t stop_requested = 0;

static void handle_sighup(int signal_number)
{
    (void)signal_number;
    reload_requested = 1;
}

static void handle_sigterm(int signal_number)
{
    (void)signal_number;
    stop_requested = 1;
}

static int create_daemon(void)
{
    pid_t pid;
    int fd;

    pid = fork();

    if (pid < 0)
        return -1;

    if (pid > 0)
        exit(EXIT_SUCCESS);

    if (setsid() == -1)
        return -1;

    pid = fork();

    if (pid < 0)
        return -1;

    if (pid > 0)
        exit(EXIT_SUCCESS);

    umask(0);

    fd = open("/dev/null", O_RDWR);

    if (fd == -1)
        return -1;

    if (dup2(fd, STDIN_FILENO) == -1)
    {
        close(fd);
        return -1;
    }

    close(fd);

    return 0;
}

static int redirect_output(FILE **log_file)
{
    int fd;

    fd = open(
        "logs/daemon.log",
        O_WRONLY | O_CREAT | O_APPEND,
        0644
    );

    if (fd == -1)
        return -1;

    if (dup2(fd, STDOUT_FILENO) == -1 ||
        dup2(fd, STDERR_FILENO) == -1)
    {
        close(fd);
        return -1;
    }

    close(fd);

    *log_file = fdopen(dup(STDOUT_FILENO), "a");

    if (*log_file == NULL)
        return -1;

    setvbuf(*log_file, NULL, _IOLBF, 0);

    return 0;
}

int main(void)
{
    FILE *log_file;
    struct sigaction sa;
    int result;

    if (create_daemon() == -1)
        return EXIT_FAILURE;

    if (redirect_output(&log_file) == -1)
        return EXIT_FAILURE;

    memset(&sa, 0, sizeof(sa));
    sigemptyset(&sa.sa_mask);

    sa.sa_handler = handle_sighup;
    sigaction(SIGHUP, &sa, NULL);

    sa.sa_handler = handle_sigterm;
    sigaction(SIGTERM, &sa, NULL);

    sa.sa_handler = handle_sigterm;
    sigaction(SIGINT, &sa, NULL);

    fprintf(log_file, "\nDaemon started successfully.\n");
    fflush(log_file);

    result = run_monitor(
        log_file,
        &reload_requested,
        &stop_requested
    );

    fprintf(log_file, "Daemon shutting down. Result: %d\n", result);
    fflush(log_file);

    fclose(log_file);

    return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}