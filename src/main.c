#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>
#include <errno.h>
#include <signal.h>

#include "sandbox.h"
#include "file_monitor.h"

static void print_usage(const char *program_name) {
    printf("FileSandbox - Fil-C Inspired File Integrity Monitoring Sandbox\n\n");
    printf("Usage: %s [OPTIONS] COMMAND [ARGS...]\n\n", program_name);
    printf("Options:\n");
    printf("  -h, --help                Show this help message\n");
    printf("  -p, --path PATH           Restrict file access to PATH (default: current directory)\n");
    printf("  -m, --memory MB           Limit memory usage to MB (default: 100)\n");
    printf("  -c, --cpu PERCENT         Limit CPU usage to PERCENT (default: 50)\n");
    printf("  -l, --log FILE            Log file operations to FILE\n");
    printf("  -w, --watch SECONDS       Monitor directory for changes (requires COMMAND)\n");
    printf("  -i, --init-only           Initialize monitoring only, don't run command\n");
    printf("  --dry-run                 Show configuration without executing\n\n");
    printf("Examples:\n");
    printf("  %s --path /tmp ls -la                 # Run ls with restricted path\n", program_name);
    printf("  %s --watch 30 /var/log                # Monitor /var/log for 30 seconds\n", program_name);
    printf("  %s --log audit.log echo \"test\"        # Run command with logging\n", program_name);
    printf("  %s --init-only --path ./data          # Initialize monitoring for ./data\n", program_name);
    printf("\n");
}

static void print_config(const sandbox_config_t *config) {
    printf("Sandbox Configuration:\n");
    printf("  Allowed Path: %s\n", config->allowed_path ? config->allowed_path : "unrestricted");
    printf("  Memory Limit: %d MB\n", config->max_memory_mb);
    printf("  CPU Limit: %d%%\n", config->max_cpu_percent);
    printf("  File Monitoring: %s\n", config->enable_file_monitoring ? "enabled" : "disabled");
    printf("  Log File: %s\n", config->log_file ? config->log_file : "stdout");
    printf("\n");
}

static int parse_arguments(int argc, char *argv[], sandbox_config_t *config, int *watch_seconds, int *init_only, int *dry_run) {
    static struct option long_options[] = {
        {"help",       no_argument,       0, 'h'},
        {"path",       required_argument, 0, 'p'},
        {"memory",     required_argument, 0, 'm'},
        {"cpu",        required_argument, 0, 'c'},
        {"log",        required_argument, 0, 'l'},
        {"watch",      required_argument, 0, 'w'},
        {"init-only",  no_argument,       0, 'i'},
        {"dry-run",    no_argument,       0, 1000},
        {0, 0, 0, 0}
    };

    int option_index = 0;
    int c;

    while ((c = getopt_long(argc, argv, "hp:m:c:l:w:i", long_options, &option_index)) != -1) {
        switch (c) {
            case 'h':
                return 0;
            case 'p':
                config->allowed_path = optarg;
                break;
            case 'm':
                config->max_memory_mb = atoi(optarg);
                if (config->max_memory_mb <= 0) {
                    fprintf(stderr, "Invalid memory limit: %s\n", optarg);
                    return -1;
                }
                break;
            case 'c':
                config->max_cpu_percent = atoi(optarg);
                if (config->max_cpu_percent <= 0 || config->max_cpu_percent > 100) {
                    fprintf(stderr, "Invalid CPU limit: %s (must be 1-100)\n", optarg);
                    return -1;
                }
                break;
            case 'l':
                config->log_file = optarg;
                break;
            case 'w':
                *watch_seconds = atoi(optarg);
                if (*watch_seconds <= 0) {
                    fprintf(stderr, "Invalid watch duration: %s\n", optarg);
                    return -1;
                }
                break;
            case 'i':
                *init_only = 1;
                break;
            case 1000:
                *dry_run = 1;
                break;
            case '?':
                return -1;
            default:
                return -1;
        }
    }

    return 1;
}

static void signal_handler(int signum) {
    printf("\nReceived signal %d, cleaning up...\n", signum);
    file_monitor_cleanup();
    exit(0);
}

int main(int argc, char *argv[]) {
    sandbox_config_t config = {
        .allowed_path = ".",
        .max_memory_mb = 100,
        .max_cpu_percent = 50,
        .enable_file_monitoring = 1,
        .log_file = NULL
    };

    int watch_seconds = 0;
    int init_only = 0;
    int dry_run = 0;

    int parse_result = parse_arguments(argc, argv, &config, &watch_seconds, &init_only, &dry_run);
    if (parse_result <= 0) {
        if (parse_result == 0) {
            print_usage(argv[0]);
        }
        return parse_result == 0 ? 0 : 1;
    }

    if (optind >= argc && !watch_seconds && !init_only) {
        fprintf(stderr, "Error: No command specified\n");
        print_usage(argv[0]);
        return 1;
    }

    if (dry_run) {
        print_config(&config);
        printf("Command to run:");
        for (int i = optind; i < argc; i++) {
            printf(" %s", argv[i]);
        }
        printf("\n");
        return 0;
    }

    // Set up signal handlers for cleanup
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    printf("FileSandbox - Fil-C Inspired Sandbox Toy\n");
    printf("==========================================\n\n");

    if (init_only || watch_seconds > 0) {
        const char *monitor_path = config.allowed_path;
        if (optind < argc) {
            monitor_path = argv[optind];
        }

        printf("Initializing file monitoring for: %s\n", monitor_path);
        if (file_monitor_init(monitor_path, 1) < 0) {
            fprintf(stderr, "Failed to initialize file monitoring\n");
            return 1;
        }

        if (init_only) {
            printf("File monitoring initialized. Run with --check to verify integrity.\n");
            file_monitor_cleanup();
            return 0;
        }

        if (watch_seconds > 0) {
            printf("Starting directory watch for %d seconds...\n", watch_seconds);
            int changes = file_monitor_watch_directory(monitor_path, watch_seconds, config.log_file);
            printf("Watch completed. %d file events detected.\n", changes);
            file_monitor_cleanup();
            return 0;
        }
    }

    print_config(&config);

    // Initialize file monitoring before running command
    if (config.enable_file_monitoring && config.allowed_path) {
        printf("Initializing file integrity monitoring...\n");
        if (file_monitor_init(config.allowed_path, 0) < 0) {
            fprintf(stderr, "Warning: Failed to initialize file monitoring\n");
            config.enable_file_monitoring = 0;
        }
    }

    char **command_args = &argv[optind];
    printf("Executing command in sandbox: ");
    for (int i = 0; command_args[i]; i++) {
        printf("%s ", command_args[i]);
    }
    printf("\n\n");

    int result = run_in_sandbox(&config, command_args);

    if (config.enable_file_monitoring && config.allowed_path) {
        printf("\nChecking file integrity changes...\n");
        int changes = file_monitor_check_changes(config.log_file);
        if (changes > 0) {
            printf("Warning: %d file modifications detected!\n", changes);
        } else {
            printf("No unauthorized file changes detected.\n");
        }
        file_monitor_cleanup();
    }

    printf("\nSandbox execution completed with exit code: %d\n", result);
    return result;
}