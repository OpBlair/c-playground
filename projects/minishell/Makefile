# Dependency tracker (Makefile)

# Variables
CC      := gcc
CFLAGS  := -Wall -Wextra -Werror -g -Iinclude
LDLIBS  := -lreadline
TARGET  := minishell

# Automatic File Lists
SRCS    := $(wildcard src/*.c)
OBJS    := $(SRCS:.c=.o)

# Rules
# Blueprint:
# target: prerequisites
# 	recipe (MUST be indented with a TAB)
# target(file to be produced)
# prerequisites(files that must exist before building the target)
# recipe (shell command make runs if any prerequisite is newer than target)

# Rule A: entry point
all: $(TARGET)

# Rule B: linking .o into executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET) $(LDLIBS)

# Rule C: pattern rule for compiling .c to .o
src/%.o: src/%.c include/minishell.h
	$(CC) $(CFLAGS) -c $< -o $@

# Rule D: cleanup & .PHONY
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
