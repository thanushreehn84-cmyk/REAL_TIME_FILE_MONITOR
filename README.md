# Real-Time File System Monitor & Backup Utility

## 1. Project Overview

The Real-Time File System Monitor & Backup Utility is a system programming project developed using the C programming language on Ubuntu Linux.

The application monitors a specified directory, detects file-system changes and automatically creates or updates backup copies of files. It uses UNIX/POSIX system calls and daemon processes to perform monitoring in the background.

## 2. Objectives

- Monitor a directory for file-system changes.
- Detect newly created files.
- Detect modifications to existing files.
- Detect permission changes.
- Detect deleted files.
- Automatically create backups.
- Manage system resources.
- Support configuration-based monitoring.
- Run monitoring as a background daemon.
- Handle signals for configuration reload and graceful shutdown.

## 3. Technologies Used

- Programming Language: C
- Operating System: Ubuntu Linux
- Development Environment: Visual Studio Code
- Compiler: GCC
- Version Control: Git
- Platform: WSL2

## 4. Project Structure

```text
REAL_TIME_FILE_MONITOR/
│
├── src/
│   ├── main.c
│   ├── directory.c
│   ├── monitor.c
│   ├── backup.c
│   ├── resource.c
│   ├── daemon.c
│   ├── config.c
│   └── config_test.c
│
├── include/
│   ├── config.h
│   └── monitor.h
│
├── config/
│   └── monitor.conf
│
├── monitored/
│
├── backups/
│
├── logs/
│   └── daemon.log
│
├── tests/
│   └── config_test
│
├── monitor
├── file_monitor_daemon
└── README.md
```

## 5. Main Modules

### Directory Traversal
Uses directory-handling functions to access and inspect directory contents.

### File Backup
Copies file contents using low-level file operations and handles partial writes and interrupted system calls.

### Resource Management
Uses resource-limit functions to inspect and manage the process file descriptor limit.

### Configuration Management
Reads monitoring directory, backup directory, scan interval and maximum file count from the configuration file.

### Real-Time Monitoring
Periodically scans the monitored directory and identifies file creation, modification, permission changes and deletion.

### Daemon Management
Runs the monitoring service in the background and supports signal-based configuration reload and graceful termination.

## 6. Important UNIX/POSIX System Calls and Functions

| Function | Purpose |
|---|---|
| `open()` | Opens or creates files |
| `read()` | Reads file contents |
| `write()` | Writes backup contents |
| `close()` | Closes file descriptors |
| `opendir()` | Opens a directory |
| `readdir()` | Reads directory entries |
| `closedir()` | Closes a directory |
| `lstat()` | Retrieves file information |
| `mkdir()` | Creates directories |
| `fork()` | Creates a child process |
| `setsid()` | Creates a new session |
| `dup2()` | Redirects file descriptors |
| `getrlimit()` | Retrieves resource limits |
| `setrlimit()` | Changes resource limits |
| `sigaction()` | Registers signal handlers |

## 7. Configuration

Configuration is stored in `config/monitor.conf`.

```ini
MONITOR_DIR=monitored
BACKUP_DIR=backups
SCAN_INTERVAL=3
MAX_FILES=1024
```

The configuration determines which directory is monitored, where backups are stored and how frequently scanning occurs.

## 8. Compilation

### Compile Standalone Monitor

```bash
gcc -Wall -Wextra -g -Iinclude src/monitor.c src/config.c -o monitor
```

### Compile Integrated Daemon

```bash
gcc -Wall -Wextra -g -Iinclude -DMONITOR_NO_MAIN src/daemon.c src/monitor.c src/config.c -o file_monitor_daemon
```

## 9. Execution

Start the integrated daemon:

```bash
./file_monitor_daemon
```

Check the running process:

```bash
pgrep -af file_monitor_daemon
```

View the log:

```bash
cat logs/daemon.log
```

## 10. Testing

The following tests have been performed:

1. Directory traversal.
2. Standalone file backup.
3. Configuration loading.
4. Resource-limit management.
5. New file detection.
6. Automatic backup creation.
7. File modification detection.
8. Automatic backup updating.
9. File deletion detection.
10. Permission-change detection.
11. Daemon execution.
12. Configuration reload using SIGHUP.
13. Graceful shutdown using SIGTERM.

## 11. Expected Results

The application identifies file-system changes during periodic directory scans and records the detected events in the daemon log.

New and modified files are backed up automatically. Deleted files are recorded in the log while their existing backups remain available.

## 12. Future Enhancements

- Use Linux inotify for event-driven monitoring.
- Implement timestamped backup versions.
- Support recursive directory monitoring.
- Add backup restoration functionality.
- Implement backup integrity verification.
- Improve handling of simultaneous file changes.
- Add automated test coverage.

## 13. Conclusion

The Real-Time File System Monitor & Backup Utility demonstrates practical applications of C programming and UNIX/POSIX system programming. It combines directory operations, file handling, resource management, configuration processing and daemon execution to provide an automated file monitoring and backup solution.
