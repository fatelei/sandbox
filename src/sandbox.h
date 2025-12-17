#ifndef SANDBOX_H
#define SANDBOX_H

#include <unistd.h>

typedef struct {
    int fds[2];
} pipe_t;

typedef struct {
    const char *allowed_path;
    int max_memory_mb;
    int max_cpu_percent;
    int enable_file_monitoring;
    const char *log_file;
} sandbox_config_t;

int run_in_sandbox(const sandbox_config_t *config, char *const argv[]);

#endif // SANDBOX_H