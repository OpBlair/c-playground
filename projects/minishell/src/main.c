#include "minishell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <readline/readline.h>
#include <readline/history.h>

int main(void) {
    char expanded[MAX_LINE];
    char prev_dir[MAX_LINE] = "";

    // --- START AT THE ROOT DIRECTORY OF THE OS ---
    if (chdir("/") != 0) {
        perror("minishell: failed to change to root directory");
    }

    // --- TERMINAL CURSOR & PARENT SIGINT SETUP ---
    setup_terminal_and_signals();

    while (1) {
        // --- FETCH CURRENT WORKING DIRECTORY ---
        char cwd[1024];
        char prompt[1056];
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            snprintf(prompt, sizeof(prompt), "minishell:%s$ ", cwd);
        } else {
            // print prompt
            snprintf(prompt, sizeof(prompt), "minishell> ");
        }

        // Read input with readline
        char *line = readline(prompt);
        if (line == NULL) {
            printf("\n");
            break; // Handle EOF (Ctrl+D)
        }

        // if user pressed enter, loop again
        if (strlen(line) == 0) {
            free(line);
            continue;
        }

        // Save non-whitespace commands to history
        if (has_non_whitespace(line)) {
            add_history(line);
        }

        // Expand $VAR before quote stripping so quote boundaries stay clear
        if (expand_vars(line, expanded, sizeof(expanded)) < 0) {
            free(line);
            continue;
        }

        // Parse before built-ins so quoted paths (like cd "my dir") are unquoted
        char *args[MAX_ARGS];
        parse_command(expanded, args);

        // if the line was just spaces/empty after parsing, loop again
        if (args[0] == NULL) {
            free(line);
            continue;
        }

        // if user types 'exit', quit the shell
        if (strcmp(args[0], "exit") == 0) {
            free(line);
            break;
        }

        execute_command(args, prev_dir, sizeof(prev_dir));
        free(line);
    }

    return 0;
}