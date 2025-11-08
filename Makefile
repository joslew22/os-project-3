# Makefile for OS Lab Assignments

# Compiler and flags
CC = gcc
CFLAGS = -D_SVID_SOURCE -pthread -std=c99 -lpthread
CFLAGS_DEBUG = -Wall -g

# Default target - builds all programs
all: shm_proc example psdd ref_psdd

# Existing Lab 3 Part 2 - Shared Memory Processes
shm_proc: shm_processes.c
	$(CC) shm_processes.c $(CFLAGS) -o shm_proc

# Example program
example: example.c
	$(CC) example.c -pthread -std=c99 -lpthread -o example

# Poor Student - Dear Old Dad with Semaphores
psdd: psdd.c
	$(CC) psdd.c $(CFLAGS) -o psdd

# Reference implementation (same as psdd but with different name if needed)
ref_psdd: psdd.c
	$(CC) psdd.c $(CFLAGS) -o ref_psdd

# Run Poor Student - Dear Old Dad with default settings (1 Dad, 1 Student)
run-psdd: psdd
	./psdd

# Run with Dad and Mom, 3 students (extra credit example)
run-extra: psdd
	./psdd 2 3

# Run with custom parameters
run-custom: psdd
	@echo "Usage: ./psdd [num_parents] [num_students]"
	@echo "Example: ./psdd 1 3  (1 Dad, 3 Students)"
	@echo "Example: ./psdd 2 5  (Dad + Mom, 5 Students)"

# Clean up all executables
clean:
	rm -f shm_proc example psdd ref_psdd *.o

# Clean only psdd
clean-psdd:
	rm -f psdd ref_psdd

# Help message
help:
	@echo "=== Makefile for OS Lab Assignments ==="
	@echo ""
	@echo "Compilation targets:"
	@echo "  make all        - Build all programs"
	@echo "  make shm_proc   - Build Lab 3 Part 2 shared memory program"
	@echo "  make example    - Build example program"
	@echo "  make psdd       - Build Poor Student - Dear Old Dad program"
	@echo "  make ref_psdd   - Build reference implementation"
	@echo ""
	@echo "Run targets:"
	@echo "  make run-psdd   - Run psdd with default (1 parent, 1 student)"
	@echo "  make run-extra  - Run psdd with 2 parents, 3 students"
	@echo "  make run-custom - Show usage for custom parameters"
	@echo ""
	@echo "Clean targets:"
	@echo "  make clean      - Remove all executables"
	@echo "  make clean-psdd - Remove only psdd executables"
	@echo ""
	@echo "Direct execution:"
	@echo "  ./psdd [num_parents] [num_students]"
	@echo "  Example: ./psdd 2 10  (2 parents, 10 students)"

.PHONY: all run-psdd run-extra run-custom clean clean-psdd help