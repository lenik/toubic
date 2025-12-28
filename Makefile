# ToubiC Makefile
# Turbo C 2.0-like Clang IDE using mcc and AHTUI

CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2 -g
TARGET = toubiC
SRCDIR = .
OBJDIR = obj
LIBDIR = lib

# Include directories
INCLUDES = -I$(SRCDIR)/ahcon/include -I$(SRCDIR)/ahtui/include -I$(SRCDIR)/mcc/include

# Library directories and libraries
LIBDIRS = -L$(SRCDIR)/ahcon -L$(SRCDIR)/ahtui/lib -L$(SRCDIR)/mcc
LIBS = -lncurses -lreadline

# Source files
SOURCES = $(SRCDIR)/toubiC.c $(SRCDIR)/editor.c $(SRCDIR)/compiler.c $(SRCDIR)/project.c
OBJECTS = $(OBJDIR)/toubiC.o $(OBJDIR)/editor.o $(OBJDIR)/compiler.o $(OBJDIR)/project.o

# Dependencies
AHCON_LIB = $(SRCDIR)/ahcon/ahcon.a
AHTUI_LIB = $(SRCDIR)/ahtui/lib/libahtui.a
MCC_LIB = $(SRCDIR)/mcc/lib.a

.PHONY: all clean deps install test

all: deps $(TARGET)

# Create object directory
$(OBJDIR):
	mkdir -p $(OBJDIR)

# Build main target
$(TARGET): $(OBJECTS) $(AHCON_LIB) $(AHTUI_LIB) $(MCC_LIB)
	$(CC) $(OBJECTS) $(AHCON_LIB) $(AHTUI_LIB) $(MCC_LIB) $(LIBS) -o $(TARGET)

# Compile source files
$(OBJDIR)/toubiC.o: $(SRCDIR)/toubiC.c | $(OBJDIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(OBJDIR)/editor.o: $(SRCDIR)/editor.c $(SRCDIR)/editor.h | $(OBJDIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(OBJDIR)/compiler.o: $(SRCDIR)/compiler.c $(SRCDIR)/compiler.h | $(OBJDIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

$(OBJDIR)/project.o: $(SRCDIR)/project.c $(SRCDIR)/project.h | $(OBJDIR)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Build dependencies
deps: $(AHCON_LIB) $(AHTUI_LIB) $(MCC_LIB)

# Build ahcon library
$(AHCON_LIB):
	@echo "Building ahcon library..."
	$(MAKE) -C $(SRCDIR)/ahcon

# Build ahtui library
$(AHTUI_LIB):
	@echo "Building ahtui library..."
	$(MAKE) -C $(SRCDIR)/ahtui

# Build mcc library
$(MCC_LIB):
	@echo "Building mcc library..."
	$(MAKE) -C $(SRCDIR)/mcc

# Clean build artifacts
clean:
	rm -rf $(OBJDIR)
	rm -f $(TARGET)
	$(MAKE) -C $(SRCDIR)/ahcon clean
	$(MAKE) -C $(SRCDIR)/ahtui clean
	$(MAKE) -C $(SRCDIR)/mcc clean

# Install system dependencies (Ubuntu/Debian)
install-deps:
	sudo apt-get update
	sudo apt-get install -y build-essential libncurses5-dev libreadline-dev

# Test the build
test: $(TARGET)
	./$(TARGET) --help
	./$(TARGET) --version

# Debug build
debug: CFLAGS += -DDEBUG -g3
debug: $(TARGET)

# Release build
release: CFLAGS += -DNDEBUG -O3
release: clean $(TARGET)

# Run the IDE
run: $(TARGET)
	./$(TARGET)

# Run with sample configuration
run-demo: $(TARGET)
	./$(TARGET) --mem 1G --arch x86

# Print build information
info:
	@echo "ToubiC Build Information:"
	@echo "CC: $(CC)"
	@echo "CFLAGS: $(CFLAGS)"
	@echo "INCLUDES: $(INCLUDES)"
	@echo "LIBDIRS: $(LIBDIRS)"
	@echo "LIBS: $(LIBS)"
	@echo "TARGET: $(TARGET)"
