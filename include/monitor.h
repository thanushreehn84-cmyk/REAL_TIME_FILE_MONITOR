#ifndef MONITOR_H
#define MONITOR_H

#include <stdio.h>
#include <signal.h>

int run_monitor(
    FILE *log_file,
    volatile sig_atomic_t *reload_requested,
    volatile sig_atomic_t *stop_requested
);

#endif