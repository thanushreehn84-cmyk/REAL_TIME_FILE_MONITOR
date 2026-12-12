#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include <sys/resource.h>

#include "config.h"
#include "monitor.h"

#define MAX_FILES 1024
#define BUFFER_SIZE 8192

struct file_info
{
    char name[NAME_MAX + 1];
    off_t size;
    mode_t permissions;
    time_t modified_time;
};

static void log_message(FILE *log_file, const char *message)
{
    fprintf(log_file, "%s\n", message);
    fflush(log_file);
}

static int manage_resources(FILE *log_file)
{
    struct rlimit limit;

    if (getrlimit(RLIMIT_NOFILE, &limit) == -1)
    {
        perror("getrlimit");
        return -1;
    }

    fprintf(log_file, "File descriptor soft limit: %lu\n",
            (unsigned long)limit.rlim_cur);

    fprintf(log_file, "File descriptor hard limit: %lu\n",
            (unsigned long)limit.rlim_max);

    if (limit.rlim_cur > MAX_FILES)
    {
        limit.rlim_cur = MAX_FILES;

        if (setrlimit(RLIMIT_NOFILE, &limit) == -1)
        {
            perror("setrlimit");
            return -1;
        }

        log_message(log_file, "Soft file descriptor limit adjusted.");
    }

    return 0;
}

static int backup_file(const char *source, const char *destination)
{
    int source_fd;
    int destination_fd;
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    ssize_t bytes_written;
    ssize_t total_written;

    source_fd = open(source, O_RDONLY);

    if (source_fd == -1)
    {
        perror("open source");
        return -1;
    }

    destination_fd = open(destination,
                           O_WRONLY | O_CREAT | O_TRUNC,
                           0644);

    if (destination_fd == -1)
    {
        perror("open destination");
        close(source_fd);
        return -1;
    }

    while (1)
    {
        bytes_read = read(source_fd, buffer, sizeof(buffer));

        if (bytes_read == 0)
            break;

        if (bytes_read == -1)
        {
            if (errno == EINTR)
                continue;

            perror("read");
            close(source_fd);
            close(destination_fd);
            return -1;
        }

        total_written = 0;

        while (total_written < bytes_read)
        {
            bytes_written = write(
                destination_fd,
                buffer + total_written,
                (size_t)(bytes_read - total_written)
            );

            if (bytes_written == -1)
            {
                if (errno == EINTR)
                    continue;

                perror("write");
                close(source_fd);
                close(destination_fd);
                return -1;
            }

            total_written += bytes_written;
        }
    }

    if (close(source_fd) == -1)
    {
        perror("close source");
        close(destination_fd);
        return -1;
    }

    if (close(destination_fd) == -1)
    {
        perror("close destination");
        return -1;
    }

    return 0;
}

static int scan_directory(
    const char *directory,
    struct file_info files[],
    int max_files)
{
    DIR *dir;
    struct dirent *entry;
    struct stat file_stat;
    char path[PATH_MAX];
    int count = 0;

    dir = opendir(directory);

    if (dir == NULL)
    {
        perror("opendir");
        return -1;
    }

    while ((entry = readdir(dir)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 ||
            strcmp(entry->d_name, "..") == 0)
            continue;

        if (count >= max_files)
            break;

        if (snprintf(path, sizeof(path), "%s/%s",
                     directory, entry->d_name) >= (int)sizeof(path))
            continue;

        if (lstat(path, &file_stat) == -1)
            continue;

        if (!S_ISREG(file_stat.st_mode))
            continue;

        snprintf(files[count].name,
                 sizeof(files[count].name),
                 "%s", entry->d_name);

        files[count].size = file_stat.st_size;
        files[count].permissions = file_stat.st_mode & 07777;
        files[count].modified_time = file_stat.st_mtime;

        count++;
    }

    closedir(dir);

    return count;
}

static int find_file(
    struct file_info files[],
    int count,
    const char *filename)
{
    int i;

    for (i = 0; i < count; i++)
    {
        if (strcmp(files[i].name, filename) == 0)
            return i;
    }

    return -1;
}

static int create_backup(
    const char *directory,
    const char *backup_directory,
    const char *filename)
{
    char source[PATH_MAX];
    char destination[PATH_MAX];

    if (snprintf(source, sizeof(source), "%s/%s",
                 directory, filename) >= (int)sizeof(source))
        return -1;

    if (snprintf(destination, sizeof(destination), "%s/%s",
                 backup_directory, filename) >= (int)sizeof(destination))
        return -1;

    return backup_file(source, destination);
}

static int ensure_backup_directory(const char *directory)
{
    struct stat st;

    if (stat(directory, &st) == 0)
    {
        if (S_ISDIR(st.st_mode))
            return 0;

        fprintf(stderr, "%s exists but is not a directory.\n", directory);
        return -1;
    }

    if (errno != ENOENT)
    {
        perror("stat backup directory");
        return -1;
    }

    if (mkdir(directory, 0755) == -1)
    {
        perror("mkdir backup directory");
        return -1;
    }

    return 0;
}

static void wait_for_interval(
    int seconds,
    volatile sig_atomic_t *reload_requested,
    volatile sig_atomic_t *stop_requested)
{
    int i;

    for (i = 0; i < seconds; i++)
    {
        if (*stop_requested || *reload_requested)
            break;

        sleep(1);
    }
}

int run_monitor(
    FILE *log_file,
    volatile sig_atomic_t *reload_requested,
    volatile sig_atomic_t *stop_requested)
{
    struct monitor_config config;
    struct monitor_config new_config;

    struct file_info old_files[MAX_FILES];
    struct file_info new_files[MAX_FILES];

    int old_count;
    int new_count;
    int i;
    int old_index;
    int result;

    if (log_file == NULL ||
        reload_requested == NULL ||
        stop_requested == NULL)
        return -1;

    if (manage_resources(log_file) == -1)
        return -1;

    if (load_config(&config) == -1)
    {
        log_message(log_file, "ERROR: Unable to load configuration.");
        return -1;
    }

    if (ensure_backup_directory(config.backup_dir) == -1)
        return -1;

    fprintf(log_file, "\nREAL-TIME FILE SYSTEM MONITOR\n");
    fprintf(log_file, "Monitoring directory: %s\n", config.monitor_dir);
    fprintf(log_file, "Backup directory: %s\n", config.backup_dir);
    fprintf(log_file, "Scan interval: %d seconds\n", config.scan_interval);
    fprintf(log_file, "Maximum files: %d\n", config.max_files);
    fprintf(log_file, "Monitoring started.\n\n");
    fflush(log_file);

    old_count = scan_directory(
        config.monitor_dir, old_files, config.max_files);

    if (old_count < 0)
        return -1;

    fprintf(log_file, "Initial scan complete. Files found: %d\n",
            old_count);
    fflush(log_file);

    while (!*stop_requested)
    {
        wait_for_interval(
            config.scan_interval,
            reload_requested,
            stop_requested
        );

        if (*stop_requested)
            break;

        if (*reload_requested)
        {
            *reload_requested = 0;

            if (load_config(&new_config) == 0 &&
                ensure_backup_directory(new_config.backup_dir) == 0)
            {
                config = new_config;

                old_count = scan_directory(
                    config.monitor_dir, old_files, config.max_files);

                if (old_count < 0)
                {
                    log_message(log_file,
                                "ERROR: Cannot scan new monitoring directory.");
                    return -1;
                }

                log_message(log_file,
                            "Configuration reloaded successfully.");
            }
            else
            {
                log_message(log_file,
                            "ERROR: Configuration reload failed. Keeping previous settings.");
            }

            continue;
        }

        new_count = scan_directory(
            config.monitor_dir, new_files, config.max_files);

        if (new_count < 0)
        {
            log_message(log_file, "ERROR: Directory scan failed.");
            continue;
        }

        for (i = 0; i < new_count; i++)
        {
            old_index = find_file(
                old_files, old_count, new_files[i].name);

            if (old_index == -1)
            {
                fprintf(log_file, "[NEW FILE] %s\n",
                        new_files[i].name);

                result = create_backup(
                    config.monitor_dir,
                    config.backup_dir,
                    new_files[i].name);

                if (result == 0)
                    fprintf(log_file, "[BACKUP CREATED] %s\n",
                            new_files[i].name);
                else
                    fprintf(log_file, "[BACKUP FAILED] %s\n",
                            new_files[i].name);
            }
            else
            {
                if (old_files[old_index].size != new_files[i].size)
                {
                    fprintf(log_file, "[SIZE CHANGED] %s\n",
                            new_files[i].name);
                }

                if (old_files[old_index].permissions !=
                    new_files[i].permissions)
                {
                    fprintf(log_file, "[PERMISSIONS CHANGED] %s\n",
                            new_files[i].name);
                }

                if (old_files[old_index].modified_time !=
                    new_files[i].modified_time)
                {
                    fprintf(log_file, "[MODIFIED] %s\n",
                            new_files[i].name);
                }

                if (old_files[old_index].size != new_files[i].size ||
                    old_files[old_index].permissions != new_files[i].permissions ||
                    old_files[old_index].modified_time != new_files[i].modified_time)
                {
                    result = create_backup(
                        config.monitor_dir,
                        config.backup_dir,
                        new_files[i].name);

                    if (result == 0)
                        fprintf(log_file, "[BACKUP UPDATED] %s\n",
                                new_files[i].name);
                    else
                        fprintf(log_file, "[BACKUP FAILED] %s\n",
                                new_files[i].name);
                }
            }
        }

        for (i = 0; i < old_count; i++)
        {
            if (find_file(new_files, new_count, old_files[i].name) == -1)
            {
                fprintf(log_file, "[DELETED] %s\n",
                        old_files[i].name);
            }
        }

        fflush(log_file);

        memcpy(old_files, new_files,
               (size_t)new_count * sizeof(struct file_info));

        old_count = new_count;
    }

    log_message(log_file, "File monitoring stopped.");

    return 0;
}

#ifndef MONITOR_NO_MAIN

static volatile sig_atomic_t standalone_reload = 0;
static volatile sig_atomic_t standalone_stop = 0;

static void standalone_sighup(int signal_number)
{
    (void)signal_number;
    standalone_reload = 1;
}

static void standalone_sigterm(int signal_number)
{
    (void)signal_number;
    standalone_stop = 1;
}

int main(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));

    sa.sa_handler = standalone_sighup;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGHUP, &sa, NULL);

    sa.sa_handler = standalone_sigterm;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGTERM, &sa, NULL);

    sa.sa_handler = standalone_sigterm;
    sigaction(SIGINT, &sa, NULL);

    return run_monitor(
        stdout,
        &standalone_reload,
        &standalone_stop
    );
}

#endif