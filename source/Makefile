# C Compiler
CC = gcc

# Sanitizer 
SAN = -fsanitize=address,undefined

# Compile Flags
CFLAGS = -Wall -Wextra -Wpedantic -g -O0 $(SAN)

# Linker flags
# lm links in libm (math library)
LDFLAGS = $(SAN) -lm

SRCS = main.c grid.c source.c
OBJS = $(SRCS:.c=.o)

# TARGET 1: Final Runnable Program
ascii_display: $(OBJS)
	$(CC) $(OBJS) -o ascii_display $(LDFLAGS)

# Generalized Rule to compile ANY .c file into a .o
%.o: %.c 
	$(CC) $(CFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -f $(OBJS) ascii_display
