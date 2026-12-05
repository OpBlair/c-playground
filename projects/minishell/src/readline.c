#include "minishell.h"
#include <ctype.h>
#include <readline/readline.h>
#include <readline/history.h>

// ---- HANDLE READLINE ----
// Helper to check for at least one non-whitespace character
int has_non_whitespace(const char *s) {
    for (size_t i = 0; s[i] != '\0'; i++) {
        if (!isspace((unsigned char)s[i])) {
            return 1;
        }
    }
    return 0;
}

// ---- END HANDLE READLINE ----