#include "minishell.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// Extracts `<`, `>`, and `>>` tokens from `args` in-place, recording them in
// left-to-right order in `redirs`. Returns count (>= 0), or -1 on syntax error.
int extract_redirections(char **args, Redirection *redirs, int max_redirs) {
    int read_idx = 0;
    int write_idx = 0;   // compacts non-redirection args back into `args`
    int redir_count = 0;

    while (args[read_idx] != NULL) {
        int is_in = (strcmp(args[read_idx], "<") == 0);
        int is_append = (strcmp(args[read_idx], ">>") == 0);
        int is_out = (strcmp(args[read_idx], ">") == 0);

        if (is_in || is_append || is_out) {
            // Redirection operator must be followed by a filename
            if (args[read_idx + 1] == NULL) {
                fprintf(stderr, "minishell: syntax error near unexpected token `newline'\n");
                return -1;
            }
            // Guard against overflowing the fixed `redirs` array
            if (redir_count >= max_redirs) {
                fprintf(stderr, "minishell: too many redirections\n");
                return -1;
            }

            RedirType t = is_in ? REDIR_IN : (is_append ? REDIR_APPEND : REDIR_OUT);
            redirs[redir_count].type = t;
            redirs[redir_count].file = args[read_idx + 1];
            redir_count++;

            read_idx += 2; // skip both the operator and target filename
            continue;
        }

        // Keep normal command/argument tokens so execvp gets clean argv
        args[write_idx++] = args[read_idx++];
    }

    args[write_idx] = NULL; // re-terminate cleaned args array for execvp
    return redir_count;
}

// Applies recorded redirections inside the child process before execvp().
// Returns 0 on success, -1 if open() or dup2() fails.
int apply_redirections(const Redirection *redirs, int redir_count) {
    for (int i = 0; i < redir_count; i++) {
        int fd = -1;
        int target_fd = -1;

        if (redirs[i].type == REDIR_IN) {
            fd = open(redirs[i].file, O_RDONLY);
            target_fd = STDIN_FILENO; // redirect stdin (fd 0)
        } else if (redirs[i].type == REDIR_OUT) {
            // 0644 = rw-r--r-- permissions when creating a new file
            fd = open(redirs[i].file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            target_fd = STDOUT_FILENO; // redirect stdout (fd 1)
        } else { // REDIR_APPEND
            fd = open(redirs[i].file, O_WRONLY | O_CREAT | O_APPEND, 0644);
            target_fd = STDOUT_FILENO; // redirect stdout (fd 1)
        }

        if (fd < 0) {
            perror(redirs[i].file);
            return -1;
        }

        // Point standard fd (stdin/stdout) at the opened file
        if (dup2(fd, target_fd) < 0) {
            perror("minishell: dup2 failed");
            close(fd);
            return -1;
        }

        close(fd); // close original fd; duplicated fd stays active across execvp
    }

    return 0;
}

// Fork a child so `pwd` or `echo` redirections don't mutate the parent shell's fds
int run_redirected_output_builtin(char **args, const Redirection *redirs, int redir_count) {
    pid_t pid = fork();
    if (pid < 0) {
        perror("Fork failed");
        return -1;
    }

    if (pid == 0) {
        reset_child_signals();

        if (apply_redirections(redirs, redir_count) < 0) {
            _exit(1);
        }

        if (strcmp(args[0], "pwd") == 0) {
            print_pwd();
        } else if (strcmp(args[0], "echo") == 0) {
            print_echo(args);
        }
        _exit(0);
    }

    int status;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            perror("minishell: waitpid failed");
            break;
        }
    }
    return 0;
}