#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>
#include <errno.h>
#include <limits.h>
#include <dirent.h>

#ifdef __linux__
#include <sys/inotify.h>
#define HAS_INOTIFY 1
#else
#define HAS_INOTIFY 0
#endif

#include "file_monitor.h"

#if HAS_INOTIFY
#define EVENT_SIZE (sizeof(struct inotify_event))
#define BUF_LEN (1024 * (EVENT_SIZE + 16))
#endif

#define CHECKSUM_SIZE 65  // Simple checksum string length

typedef struct {
    char path[PATH_MAX];
    char checksum[CHECKSUM_SIZE];
    time_t last_modified;
    size_t size;
    int is_directory;
} file_entry_t;

typedef struct {
    file_entry_t *entries;
    size_t count;
    size_t capacity;
} file_hash_table_t;

static file_hash_table_t file_table = {0};

static void calculate_simple_checksum(const char *filename, char *output) {
    FILE *file = fopen(filename, "rb");
    if (!file) {
        strcpy(output, "0000000000000000000000000000000000000000000000000000000000000000");
        return;
    }

    unsigned long checksum = 0;
    unsigned char buffer[4096];
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        for (size_t i = 0; i < bytes_read; i++) {
            checksum = ((checksum << 1) | (checksum >> 31)) ^ buffer[i];
        }
    }

    fclose(file);

    // Create a simple hex representation
    snprintf(output, CHECKSUM_SIZE, "%016lx%048x", checksum, (unsigned int)(checksum >> 32));
    output[CHECKSUM_SIZE - 1] = '\0';
}

static int add_file_entry(const char *path, const struct stat *st) {
    if (file_table.count >= file_table.capacity) {
        file_table.capacity = file_table.capacity ? file_table.capacity * 2 : 64;
        file_table.entries = realloc(file_table.entries,
                                   file_table.capacity * sizeof(file_entry_t));
        if (!file_table.entries) {
            perror("realloc");
            return -1;
        }
    }

    file_entry_t *entry = &file_table.entries[file_table.count];
    strncpy(entry->path, path, PATH_MAX - 1);
    entry->path[PATH_MAX - 1] = '\0';

    calculate_simple_checksum(path, entry->checksum);
    entry->last_modified = st->st_mtime;
    entry->size = st->st_size;
    entry->is_directory = S_ISDIR(st->st_mode);

    file_table.count++;
    return 0;
}

static int scan_directory(const char *path, int recursive) {
    DIR *dir;
    struct dirent *entry;
    struct stat st;
    char full_path[PATH_MAX];

    dir = opendir(path);
    if (!dir) {
        perror("opendir");
        return -1;
    }

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }

        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);

        if (lstat(full_path, &st) < 0) {
            continue;
        }

        add_file_entry(full_path, &st);

        if (recursive && S_ISDIR(st.st_mode)) {
            scan_directory(full_path, 1);
        }
    }

    closedir(dir);
    return 0;
}

int file_monitor_init(const char *directory, int recursive) {
    struct stat st;

    if (lstat(directory, &st) < 0) {
        perror("lstat");
        return -1;
    }

    if (!S_ISDIR(st.st_mode)) {
        add_file_entry(directory, &st);
        return 0;
    }

    return scan_directory(directory, recursive);
}

int file_monitor_check_changes(const char *log_file) {
    FILE *log = NULL;
    int changes_found = 0;
    time_t current_time = time(NULL);

    if (log_file) {
        log = fopen(log_file, "a");
        if (log) {
            fprintf(log, "\n=== File Integrity Check at %s ===\n", ctime(&current_time));
        }
    }

    for (size_t i = 0; i < file_table.count; i++) {
        file_entry_t *saved_entry = &file_table.entries[i];
        struct stat current_st;
        char current_checksum[CHECKSUM_SIZE];

        if (lstat(saved_entry->path, &current_st) < 0) {
            if (log) {
                fprintf(log, "DELETED: %s\n", saved_entry->path);
                printf("File deleted: %s\n", saved_entry->path);
            }
            changes_found++;
            continue;
        }

        if (current_st.st_mtime != saved_entry->last_modified) {
            calculate_simple_checksum(saved_entry->path, current_checksum);

            if (strcmp(current_checksum, saved_entry->checksum) != 0) {
                if (log) {
                    fprintf(log, "MODIFIED: %s (size: %zu -> %lld, mtime: %ld -> %ld)\n",
                            saved_entry->path, saved_entry->size, (long long)current_st.st_size,
                            saved_entry->last_modified, current_st.st_mtime);
                    printf("File modified: %s\n", saved_entry->path);
                }
                changes_found++;
            }
        }
    }

    if (log) {
        if (changes_found == 0) {
            fprintf(log, "No changes detected.\n");
        }
        fclose(log);
    }

    return changes_found;
}

void file_monitor_cleanup() {
    if (file_table.entries) {
        free(file_table.entries);
        file_table.entries = NULL;
    }
    file_table.count = 0;
    file_table.capacity = 0;
}

int file_monitor_watch_directory(const char *directory, int duration_seconds, const char *log_file) {
#if HAS_INOTIFY
    int inotify_fd;
    int wd;
    char buffer[BUF_LEN];
    int changes_count = 0;

    inotify_fd = inotify_init();
    if (inotify_fd < 0) {
        perror("inotify_init");
        return -1;
    }

    wd = inotify_add_watch(inotify_fd, directory,
                          IN_MODIFY | IN_CREATE | IN_DELETE | IN_MOVED_FROM | IN_MOVED_TO);
    if (wd < 0) {
        perror("inotify_add_watch");
        close(inotify_fd);
        return -1;
    }

    printf("Monitoring directory: %s for %d seconds...\n", directory, duration_seconds);

    time_t start_time = time(NULL);
    while (time(NULL) - start_time < duration_seconds) {
        int length = read(inotify_fd, buffer, BUF_LEN);
        if (length < 0) {
            if (errno == EINTR) continue;
            perror("read");
            break;
        }

        int i = 0;
        while (i < length) {
            struct inotify_event *event = (struct inotify_event *) &buffer[i];

            if (event->len > 0) {
                changes_count++;
                printf("Event: %s on %s\n",
                       (event->mask & IN_MODIFY) ? "MODIFIED" :
                       (event->mask & IN_CREATE) ? "CREATED" :
                       (event->mask & IN_DELETE) ? "DELETED" :
                       (event->mask & IN_MOVED_FROM) ? "MOVED_FROM" :
                       (event->mask & IN_MOVED_TO) ? "MOVED_TO" : "UNKNOWN",
                       event->name);
            }

            i += EVENT_SIZE + event->len;
        }
    }

    inotify_rm_watch(inotify_fd, wd);
    close(inotify_fd);

    printf("Monitoring complete. Total events: %d\n", changes_count);
    return changes_count;
#else
    printf("Real-time directory monitoring is only available on Linux.\n");
    printf("On this platform, please use polling-based monitoring.\n");

    // Implement a simple polling-based monitor for non-Linux systems
    int changes_count = 0;
    time_t start_time = time(NULL);

    // Initialize baseline
    file_monitor_init(directory, 1);

    printf("Monitoring directory: %s for %d seconds (polling mode)...\n", directory, duration_seconds);

    while (time(NULL) - start_time < duration_seconds) {
        sleep(5); // Check every 5 seconds
        int current_changes = file_monitor_check_changes(log_file);
        if (current_changes > 0) {
            changes_count += current_changes;
            printf("Detected %d changes since last check\n", current_changes);
        }
        // Re-initialize for next check
        file_monitor_cleanup();
        file_monitor_init(directory, 1);
    }

    printf("Monitoring complete. Total changes detected: %d\n", changes_count);
    file_monitor_cleanup();
    return changes_count;
#endif
}