#include "minishell.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- HANDLE VAR ------
// Expand $VAR using getenv() into `out` while keeping single-quoted $VAR literal
int expand_vars(const char *input, char *out, size_t out_size) {
    size_t in_idx = 0;
    size_t out_idx = 0;
    int in_single_quotes = 0;
    int in_double_quotes = 0;

    while (input[in_idx] != '\0') {
        char c = input[in_idx];

        // Track single quotes unless already inside double quotes
        if (c == '\'' && !in_double_quotes) {
            in_single_quotes = !in_single_quotes;
            if (out_idx + 1 >= out_size) return -1;
            out[out_idx++] = c;
            in_idx++;
            continue;
        }

        // Track double quotes unless already inside single quotes
        if (c == '"' && !in_single_quotes) {
            in_double_quotes = !in_double_quotes;
            if (out_idx + 1 >= out_size) return -1;
            out[out_idx++] = c;
            in_idx++;
            continue;
        }

        // Expand $VAR outside single quotes (both unquoted and double-quoted)
        if (c == '$' && !in_single_quotes && is_valid_var_start(input[in_idx + 1])) {
            size_t start = in_idx + 1;
            size_t end = start;
            while (is_valid_var_char(input[end])) {
                end++;
            }

            size_t name_len = end - start;
            char var_name[256];
            if (name_len >= sizeof(var_name)) {
                fprintf(stderr, "minishell: variable name too long\n");
                return -1;
            }
            memcpy(var_name, input + start, name_len);
            var_name[name_len] = '\0';

            // Look up variable value; unset variables expand to nothing
            const char *val = getenv(var_name);
            if (val != NULL) {
                size_t val_len = strlen(val);
                if (out_idx + val_len >= out_size) {
                    fprintf(stderr, "minishell: expanded line too long\n");
                    return -1;
                }
                memcpy(out + out_idx, val, val_len);
                out_idx += val_len;
            }

            in_idx = end;
            continue;
        }

        if (out_idx + 1 >= out_size) {
            fprintf(stderr, "minishell: input line too long\n");
            return -1;
        }
        out[out_idx++] = c;
        in_idx++;
    }

    out[out_idx] = '\0';
    return 0;
}