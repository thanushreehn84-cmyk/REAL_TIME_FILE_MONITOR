
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>

#define BUFFER_SIZE 4096

int backup_file(const char *source, const char *destination)
{
    int source_fd;
    int destination_fd;
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;

    // Open the original file
    source_fd = open(source, O_RDONLY);

    if (source_fd == -1)
    {
        perror("Source file open failed");
        return -1;
    }

    // Open or create the backup file
    destination_fd = open(destination,
                          O_WRONLY | O_CREAT | O_TRUNC,
                          0644);

    if (destination_fd == -1)
    {
        perror("Backup file open failed");
        close(source_fd);
        return -1;
    }

    // Read and write file contents
    while (1)
    {
        bytes_read = read(source_fd, buffer, BUFFER_SIZE);

        if (bytes_read == 0)
            break;

        if (bytes_read == -1)
        {
            if (errno == EINTR)
                continue;

            perror("File read failed");
            close(source_fd);
            close(destination_fd);
            return -1;
        }

        ssize_t total_written = 0;

        while (total_written < bytes_read)
        {
            ssize_t bytes_written = write(
                destination_fd,
                buffer + total_written,
                bytes_read - total_written
            );

            if (bytes_written == -1)
            {
                if (errno == EINTR)
                    continue;

                perror("File write failed");
                close(source_fd);
                close(destination_fd);
                return -1;
            }

            if (bytes_written == 0)
            {
                fprintf(stderr, "Write returned zero bytes.\n");
                close(source_fd);
                close(destination_fd);
                return -1;
            }

            total_written += bytes_written;
        }
    }

    close(source_fd);
    close(destination_fd);

    printf("Backup completed successfully!\n");
    printf("Source: %s\n", source);
    printf("Backup: %s\n", destination);

    return 0;
}

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        printf("Usage: ./backup <source_file> <backup_file>\n");
        return 1;
    }

    if (backup_file(argv[1], argv[2]) == -1)
        return 1;

    return 0;
}
