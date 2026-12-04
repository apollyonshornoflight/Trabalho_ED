# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -Wextra -g -MMD -MP

# Source files
SRCS   = $(wildcard *.c)

# Object files
OBJS   = $(SRCS:.c=.o)

# Executable name
TARGET = campeonato

# Phony targets
.PHONY: all run clean

# Default target (build the executable)
all: $(TARGET)

# Explicit compilation target
compile: $(TARGET)

# Run the executable
run: $(TARGET)
	./$(TARGET)

# Remove generated files
clean:
	rm -f *.o *.d $(TARGET)

# Compile source files into object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Link object files into the executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

# Include generated dependency files
-include $(OBJS:.o=.d)
