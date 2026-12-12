
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/resource.h>
#include <errno.h>

int manage_resources(void)
{
    struct rlimit limit;

    if (getrlimit(RLIMIT_NOFILE, &limit) == -1)
    {
        perror("getrlimit");
        return -1;
    }

    printf("Current soft file limit: %ld\n", (long)limit.rlim_cur);
    printf("Current hard file limit: %ld\n", (long)limit.rlim_max);

    if (limit.rlim_cur > 1024)
    {
        limit.rlim_cur = 1024;

        if (setrlimit(RLIMIT_NOFILE, &limit) == -1)
        {
            perror("setrlimit");
            return -1;
        }

        printf("Soft file limit adjusted to 1024.\n");
    }

    return 0;
}

int set_close_on_exec(int fd)
{
    int flags = fcntl(fd, F_GETFD);

    if (flags == -1)
    {
        perror("fcntl F_GETFD");
        return -1;
    }

    if (fcntl(fd, F_SETFD, flags | FD_CLOEXEC) == -1)
    {
        perror("fcntl F_SETFD");
        return -1;
    }

    return 0;
}

/* Standalone test entry point */
int main(void)
{
    printf("RESOURCE MANAGEMENT TEST\n");

    if (manage_resources() == -1)
        return 1;

    printf("Resource management test completed.\n");

    return 0;
}
