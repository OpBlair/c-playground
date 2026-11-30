#include "minishell.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>

// Function to reset cursor from _ to system default
static void reset_cursor(void){
    printf("\033[0 q");
    fflush(stdout);
}

void setup_terminal_and_signals(void) {
    // Blinking underline cursor shape; restore default on exit
    printf("\033[3 q");
    fflush(stdout);
    atexit(reset_cursor);

    // Parent shell ignores SIGINT so Ctrl+C cancels prompt/children instead of killing shell
    struct sigaction sa;
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
}

void reset_child_signals(void) {
    struct sigaction sa;
    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
}