
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>

int main()
{
    char current_path[1024];

    // 1. Get current working directory
    if (getcwd(current_path, sizeof(current_path)) != NULL)
    {
        printf("Current Directory: %s\n", current_path);
    }
    else
    {
        perror("getcwd failed");
        return 1;
    }

    // 2. Create a directory using mkdir()
    if (mkdir("monitored/test_folder", 0755) == 0)
    {
        printf("Directory created successfully.\n");
    }
    else if (errno == EEXIST)
    {
        printf("Directory already exists.\n");
    }
    else
    {
        perror("mkdir failed");
        return 1;
    }

    // 3. Change directory using chdir()
    if (chdir("monitored") == 0)
    {
        printf("Changed directory successfully.\n");
    }
    else
    {
        perror("chdir failed");
        return 1;
    }

    // 4. Read directory contents using opendir() and readdir()
    DIR *dir = opendir(".");

    if (dir == NULL)
    {
        perror("opendir failed");
        return 1;
    }

    struct dirent *entry;

    printf("\nDirectory Contents:\n");

    while ((entry = readdir(dir)) != NULL)
    {
        printf("%s\n", entry->d_name);
    }

    closedir(dir);

    return 0;
}
