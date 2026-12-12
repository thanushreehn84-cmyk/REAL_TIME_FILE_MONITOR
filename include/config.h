#ifndef CONFIG_H
#define CONFIG_H

#define CONFIG_FILE "config/monitor.conf"

struct monitor_config
{
    char monitor_dir[256];
    char backup_dir[256];
    int scan_interval;
    int max_files;
};

int load_config(struct monitor_config *config);

#endif