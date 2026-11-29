#include "minishell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// Validate identifier syntax for `export` and `unset`
static int is_valid_identifier(const char *name){
    if (name == NULL || !is_valid_var_start(name[0])) return (0);

    for (size_t i = 1; name[i] != '\0'; i++){
        if (!is_valid_var_char(name[i])) return (0);
    }

    return (1);
}

// Built-in `pwd` using getcwd()
void print_pwd(void) {
    char buf[MAX_LINE];
    if (getcwd(buf, sizeof(buf)) != NULL) {
        printf("%s\n", buf);
    } else {
        perror("minishell: pwd");
    }
}

// Built-in `echo` supporting one or more leading "-n" flags
void print_echo(char *const args[]) {
    int i = 1;
    int print_newline = 1;

    // handle one or more leading "-n" flags
    while (args[i] != NULL && strcmp(args[i], "-n") == 0) {
        print_newline = 0;
        i++;
    }

    // Print remaining arguments separated by a single space
    while (args[i] != NULL) {
        fputs(args[i], stdout);
        if (args[i + 1] != NULL) {
            putchar(' ');
        }
        i++;
    }

    if (print_newline) {
        putchar('\n');
    }
    fflush(stdout);
}

// Built-in `export`: sets environment variables with setenv() or lists `environ`
void handle_export(char *const args[]) {
    if (args[1] == NULL) {
        extern char **environ;
        for (int i = 0; environ != NULL && environ[i] != NULL; i++) {
            printf("declare -x %s\n", environ[i]);
        }
        return;
    }

    for (int i = 1; args[i] != NULL; i++) {
        char *eq = strchr(args[i], '=');
        if (eq != NULL) {
            size_t name_len = (size_t)(eq - args[i]);
            char name[256];
            if (name_len == 0 || name_len >= sizeof(name)) {
                fprintf(stderr, "minishell: export: `%s': not a valid identifier\n", args[i]);
                continue;
            }
            memcpy(name, args[i], name_len);
            name[name_len] = '\0';

            if (!is_valid_identifier(name)) {
                fprintf(stderr, "minishell: export: `%s': not a valid identifier\n", args[i]);
                continue;
            }

            if (setenv(name, eq + 1, 1) != 0) {
                perror("minishell: export");
            }
        } else {
            if (!is_valid_identifier(args[i])) {
                fprintf(stderr, "minishell: export: `%s': not a valid identifier\n", args[i]);
                continue;
            }
            // Preserve existing value if already set; otherwise initialize empty
            if (getenv(args[i]) == NULL) {
                if (setenv(args[i], "", 0) != 0) {
                    perror("minishell: export");
                }
            }
        }
    }
}

// Built-in `unset`: removes environment variables with unsetenv()
void handle_unset(char *const args[]) {
    if (args[1] == NULL) {
        fprintf(stderr, "minishell: unset: not enough arguments\n");
        return;
    }

    for (int i = 1; args[i] != NULL; i++) {
        if (!is_valid_identifier(args[i])) {
            fprintf(stderr, "minishell: unset: `%s': not a valid identifier\n", args[i]);
            continue;
        }
        if (unsetenv(args[i]) != 0) {
            perror("minishell: unset");
        }
    }
}

// Function to handle `cd`
void handle_cd(char **args, char *prev_dir, size_t prev_dir_size) {
    const char *target = NULL;
    int print_dir = 0;

    if (args[1] == NULL) {
        // `cd` alone goes to $HOME, or "/" if unset
        target = getenv("HOME");
        if (target == NULL || *target == '\0') {
            target = "/";
        }
    } else if (strcmp(args[1], "-") == 0) {
        if (prev_dir[0] == '\0') {
            fprintf(stderr, "minishell: cd: OLDPWD not set\n");
            return;
        }
        target = prev_dir;
        print_dir = 1;
    } else {
        target = args[1];
    }

    char current_before_cd[MAX_LINE];
    int have_old = (getcwd(current_before_cd, sizeof(current_before_cd)) != NULL);

    if (chdir(target) != 0) {
        perror("minishell: cd failed");
        return;
    }

    if (have_old) {
        snprintf(prev_dir, prev_dir_size, "%s", current_before_cd);
    }

    if (print_dir) {
        char now_dir[MAX_LINE];
        if (getcwd(now_dir, sizeof(now_dir)) != NULL) {
            printf("%s\n", now_dir);
        }
    }
}
