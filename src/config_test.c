
#include <stdio.h>
#include "config.h"

int main(void)
{
    struct monitor_config config;

    if (load_config(&config) == -1)
        return 1;

    printf("CONFIGURATION LOADED SUCCESSFULLY\n\n");

    printf("Monitor Directory : %s\n", config.monitor_dir);
    printf("Backup Directory  : %s\n", config.backup_dir);
    printf("Scan Interval     : %d seconds\n", config.scan_interval);
    printf("Maximum Files     : %d\n", config.max_files);

    return 0;
}
