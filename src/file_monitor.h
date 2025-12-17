#ifndef FILE_MONITOR_H
#define FILE_MONITOR_H

#include <sys/stat.h>

int file_monitor_init(const char *directory, int recursive);
int file_monitor_check_changes(const char *log_file);
int file_monitor_watch_directory(const char *directory, int duration_seconds, const char *log_file);
void file_monitor_cleanup(void);

#endif // FILE_MONITOR_H