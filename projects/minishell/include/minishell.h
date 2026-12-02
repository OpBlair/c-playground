#ifndef MINISHELL_H
#define MINISHELL_H

#include <ctype.h>
#include <stddef.h>

#define MAX_LINE 1024
#define MAX_ARGS 64
#define MAX_REDIRS 16
#define MAX_PIPELINE_STAGES 32

/* Shared charater validation helpers (used by builtins & expander)*/
// Helper for valid shell variable / identifier first character
static inline int is_valid_var_start(char c){
    return (isalpha((unsigned char)c) || c == '_');
}

// Helper for valid subsequent characters in a shell variable / identifier
static inline int is_valid_var_char(char c){
    return (isalnum((unsigned char)c) || c == '_');
}

// --- BUILTINS (builtins.c) ---
void print_pwd(void);
void print_echo(char *const args[]);
void handle_export(char *const args[]);
void handle_unset(char *const args[]);
void handle_cd(char **args, char *prev_dir, size_t prev_dir_size);

// --- SIGNALS (signals.c) ---
void setup_terminal_and_signals(void);
void reset_child_signals(void);

// --- PARSING (parse.c) ---
int parse_command(char *input, char **args);
#endif
