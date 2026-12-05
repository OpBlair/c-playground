#include "minishell.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

void execute_command(char **args, char *prev_dir, size_t prev_dir_size) {
    // --- HANDLE 'cd' BUILT-IN ---
    if (strcmp(args[0], "cd") == 0) {
        handle_cd(args, prev_dir, prev_dir_size);
        return; // skip fork/exec
    }

    // --- HANDLE 'export' AND 'unset' BUILT-INS (PARENT PROCESS) ---
    if (strcmp(args[0], "export") == 0) {
        handle_export(args);
        return;
    }
    if (strcmp(args[0], "unset") == 0) {
        handle_unset(args);
        return;
    }

    // --- EXECUTION LOGIC ---
    // Handle Pipeline (|)
    int has_pipe = 0;
    for (int i = 0; args[i] != NULL; i++) {
        if (strcmp(args[i], "|") == 0) {
            has_pipe = 1;
            break;
        }
    }

    if (has_pipe) {
        handle_pipeline(args);
        return;
    }

    // Extract `<`, `>`, and `>>` before forking so syntax errors don't spawn children
    Redirection redirs[MAX_REDIRS];
    int redir_count = extract_redirections(args, redirs, MAX_REDIRS);
    if (redir_count < 0) {
        return;
    }
    // Skip execution if line only contained redirections (e.g., `> out.txt`)
    if (args[0] == NULL) {
        return;
    }

    // Run `pwd` and `echo` directly, or fork when redirecting output
    if (strcmp(args[0], "pwd") == 0) {
        if (redir_count > 0) {
            run_redirected_output_builtin(args, redirs, redir_count);
        } else {
            print_pwd();
        }
        return;
    }
    if (strcmp(args[0], "echo") == 0) {
        if (redir_count > 0) {
            run_redirected_output_builtin(args, redirs, redir_count);
        } else {
            print_echo(args);
        }
        return;
    }

    // Fork a child process
    pid_t pid = fork();

    if (pid < 0) {
        perror("Fork failed");
        return; // stay in shell instead of exiting on fork error
    } else if (pid == 0) {
        // --- CHILD PROCESS ---
        // The child process handles Ctrl+C normally
        reset_child_signals();

        // Apply redirections in child only so parent shell's stdin/stdout stay intact
        if (apply_redirections(redirs, redir_count) < 0) {
            _exit(1);
        }

        // Execute the command. If it succeeds, replace the process.
        if (execvp(args[0], args) < 0) {
            printf("minishell: command not found: %s\n", args[0]);
        }
        _exit(127); // Exit child without flushing parent stdio buffers
    } else {
        // --- PARENT PROCESS ---
        // Wait for child process to finish running the command
        int status;
        while (waitpid(pid, &status, 0) < 0) {
            if (errno != EINTR) {
                perror("minishell: waitpid failed");
                break;
            }
        }
        if (WIFSIGNALED(status)) {
            printf("\n"); // keep prompt on a new line after signal kill
        }
    }
}