#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "config.h"

static void trim(char *str)
{
    char *start = str;
    char *end;

    while (isspace((unsigned char)*start))
        start++;

    if (start != str)
        memmove(str, start, strlen(start) + 1);

    end = str + strlen(str);

    while (end > str && isspace((unsigned char)end[-1]))
        end--;

    *end = '\0';
}

int load_config(struct monitor_config *config)
{
    FILE *file;
    char line[512];
    char *key;
    char *value;
    char *separator;

    if (config == NULL)
        return -1;

    strcpy(config->monitor_dir, "monitored");
    strcpy(config->backup_dir, "backups");
    config->scan_interval = 5;
    config->max_files = 1024;

    file = fopen(CONFIG_FILE, "r");

    if (file == NULL)
        return -1;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        trim(line);

        if (line[0] == '\0' || line[0] == '#')
            continue;

        separator = strchr(line, '=');

        if (separator == NULL)
            continue;

        *separator = '\0';

        key = line;
        value = separator + 1;

        trim(key);
        trim(value);

        if (strcmp(key, "MONITOR_DIR") == 0)
        {
            snprintf(config->monitor_dir,
                     sizeof(config->monitor_dir), "%s", value);
        }
        else if (strcmp(key, "BACKUP_DIR") == 0)
        {
            snprintf(config->backup_dir,
                     sizeof(config->backup_dir), "%s", value);
        }
        else if (strcmp(key, "SCAN_INTERVAL") == 0)
        {
            config->scan_interval = atoi(value);
        }
        else if (strcmp(key, "MAX_FILES") == 0)
        {
            config->max_files = atoi(value);
        }
    }

    fclose(file);

    if (config->monitor_dir[0] == '\0' ||
        config->backup_dir[0] == '\0' ||
        config->scan_interval < 1 ||
        config->max_files < 1 ||
        config->max_files > 1024)
    {
        return -1;
    }

    return 0;
}