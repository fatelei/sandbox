#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>
#include <signal.h>
#include <time.h>

#ifdef __linux__
#include <sys/mount.h>
#include <sys/prctl.h>
#include <sys/capability.h>
#include <sched.h>
#include <seccomp.h>
#define HAS_LINUX_FEATURES 1
#else
#define HAS_LINUX_FEATURES 0
#include <sys/resource.h>
#endif

#include "sandbox.h"
#include "file_monitor.h"

#if HAS_LINUX_FEATURES
static int setup_seccomp_filter(const char *allowed_path) {
    scmp_filter_ctx ctx;
    int ret;

    ctx = seccomp_init(SCMP_ACT_KILL);
    if (!ctx) {
        perror("seccomp_init");
        return -1;
    }

    // Allow basic syscalls for operation
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(exit), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(exit_group), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(rt_sigreturn), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(sigreturn), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(read), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(write), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(writev), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(brk), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(mmap), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(munmap), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(futex), 0);

    // Allow file operations only on specific path
    if (allowed_path) {
        seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(openat), 2,
                        SCMP_A0(SCMP_CMP_EQ, AT_FDCWD),
                        SCMP_A1(SCMP_CMP_EQ, (intptr_t)allowed_path));
        seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(openat), 2,
                        SCMP_A0(SCMP_CMP_EQ, AT_FDCWD),
                        SCMP_A1(SCMP_CMP_EQ, (intptr_t)"."));
    }

    // Allow stat/lstat for monitoring
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(newfstatat), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(statx), 0);

    // Allow time-related syscalls
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(clock_gettime), 0);
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(gettimeofday), 0);

    // Allow limited ioctl for terminal operations
    seccomp_rule_add(ctx, SCMP_ACT_ALLOW, SCMP_SYS(ioctl), 1,
                    SCMP_A1(SCMP_CMP_MASKED_EQ, TCGETS, TCGETS));

    ret = seccomp_load(ctx);
    if (ret < 0) {
        perror("seccomp_load");
        seccomp_release(ctx);
        return -1;
    }

    seccomp_release(ctx);
    return 0;
}
#else
static int setup_seccomp_filter(const char *allowed_path) {
    printf("Seccomp filtering is only available on Linux. Running without syscall filtering.\n");
    return 0;
}
#endif

#if HAS_LINUX_FEATURES
static int setup_namespaces(const sandbox_config_t *config) {
    if (unshare(CLONE_NEWNS) < 0) {
        perror("unshare(CLONE_NEWNS)");
        return -1;
    }

    if (unshare(CLONE_NEWPID) < 0) {
        perror("unshare(CLONE_NEWPID)");
        return -1;
    }

    // Make filesystem private
    if (mount(NULL, "/", NULL, MS_PRIVATE | MS_REC, NULL) < 0) {
        perror("mount --make-rprivate /");
        return -1;
    }

    // Create and mount tmpfs for temporary operations
    if (mount(NULL, "/tmp", "tmpfs", MS_NOSUID | MS_NODEV, "size=100m") < 0) {
        perror("mount tmpfs on /tmp");
        return -1;
    }

    return 0;
}
#else
static int setup_namespaces(const sandbox_config_t *config) {
    printf("Namespace isolation is only available on Linux. Running without namespace isolation.\n");
    return 0;
}
#endif

#if HAS_LINUX_FEATURES
static int drop_capabilities() {
    cap_t caps;
    cap_value_t cap_list[] = {CAP_NET_RAW, CAP_NET_ADMIN, CAP_SYS_ADMIN, CAP_SYS_PTRACE};
    int num_caps = sizeof(cap_list) / sizeof(cap_list[0]);

    caps = cap_get_proc();
    if (!caps) {
        perror("cap_get_proc");
        return -1;
    }

    if (cap_set_flag(caps, CAP_EFFECTIVE, num_caps, cap_list, CAP_CLEAR) < 0 ||
        cap_set_flag(caps, CAP_PERMITTED, num_caps, cap_list, CAP_CLEAR) < 0 ||
        cap_set_flag(caps, CAP_INHERITABLE, num_caps, cap_list, CAP_CLEAR) < 0) {
        perror("cap_set_flag");
        cap_free(caps);
        return -1;
    }

    if (cap_set_proc(caps) < 0) {
        perror("cap_set_proc");
        cap_free(caps);
        return -1;
    }

    cap_free(caps);
    return 0;
}
#else
static int drop_capabilities() {
    printf("Capability dropping is only available on Linux. Running with current capabilities.\n");
    return 0;
}
#endif

static int setup_sandbox(const sandbox_config_t *config) {
#if HAS_LINUX_FEATURES
    if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) < 0) {
        perror("prctl(PR_SET_NO_NEW_PRIVS)");
        return -1;
    }
#endif

    if (setup_namespaces(config) < 0) {
        return -1;
    }

    if (drop_capabilities() < 0) {
        return -1;
    }

    if (setup_seccomp_filter(config->allowed_path) < 0) {
        return -1;
    }

    return 0;
}

int run_in_sandbox(const sandbox_config_t *config, char *const argv[]) {
    pid_t child_pid;
    int status;
    pipe_t status_pipe;

    if (pipe(status_pipe.fds) < 0) {
        perror("pipe");
        return -1;
    }

    child_pid = fork();
    if (child_pid < 0) {
        perror("fork");
        close(status_pipe.fds[0]);
        close(status_pipe.fds[1]);
        return -1;
    }

    if (child_pid == 0) {
        // Child process
        close(status_pipe.fds[0]);

        // Setup sandbox
        if (setup_sandbox(config) < 0) {
            char error = 1;
            write(status_pipe.fds[1], &error, 1);
            _exit(1);
        }

        // Signal successful setup
        char success = 0;
        write(status_pipe.fds[1], &success, 1);
        close(status_pipe.fds[1]);

        // Execute the command
        execvp(argv[0], argv);

        // If execvp returns, there was an error
        perror("execvp");
        _exit(127);
    } else {
        // Parent process
        close(status_pipe.fds[1]);

        // Wait for setup status
        char setup_status;
        if (read(status_pipe.fds[0], &setup_status, 1) <= 0) {
            waitpid(child_pid, &status, 0);
            return -1;
        }
        close(status_pipe.fds[0]);

        if (setup_status != 0) {
            waitpid(child_pid, &status, 0);
            return -1;
        }

        // Wait for child to complete
        waitpid(child_pid, &status, 0);

        if (WIFEXITED(status)) {
            return WEXITSTATUS(status);
        } else if (WIFSIGNALED(status)) {
            fprintf(stderr, "Child terminated by signal: %d\n", WTERMSIG(status));
            return -1;
        }
    }

    return -1;
}