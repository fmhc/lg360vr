# Makefile for LG 360 VR Userspace Driver

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -g
LDFLAGS = -lusb-1.0 -lm

# Directories
SRCDIR = .
OBJDIR = obj
BINDIR = bin

# Source files
SOURCES = lg360vr_usb.c
OBJECTS = $(SOURCES:%.c=$(OBJDIR)/%.o)

# Test programs
TEST_SOURCES = test_device.c test_communication.c lg360vr_analysis.c
TEST_OBJECTS = $(TEST_SOURCES:%.c=$(OBJDIR)/%.o)
TEST_BINARIES = $(BINDIR)/test_device $(BINDIR)/test_communication $(BINDIR)/lg360vr_analysis

# Library
LIBRARY = $(BINDIR)/liblg360vr.a

# Default target
all: $(LIBRARY) tests

# Create directories
$(OBJDIR):
	mkdir -p $(OBJDIR)

$(BINDIR):
	mkdir -p $(BINDIR)

# Compile source files
$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Create static library
$(LIBRARY): $(OBJECTS) | $(BINDIR)
	ar rcs $@ $(OBJECTS)
	@echo "Library created: $@"

# Test programs
$(BINDIR)/test_%: $(OBJDIR)/test_%.o $(LIBRARY) | $(BINDIR)
	$(CC) $< -L$(BINDIR) -llg360vr $(LDFLAGS) -o $@
	@echo "Test program created: $@"

# Build all tests
tests: $(TEST_BINARIES)

# Individual test targets
test_device: $(BINDIR)/test_device
test_communication: $(BINDIR)/test_communication
lg360vr_analysis: $(BINDIR)/lg360vr_analysis

# Clean
clean:
	rm -rf $(OBJDIR) $(BINDIR)

# Install (optional)
install: $(LIBRARY)
	sudo cp $(LIBRARY) /usr/local/lib/
	sudo cp lg360vr_usb.h /usr/local/include/
	sudo ldconfig

# Uninstall
uninstall:
	sudo rm -f /usr/local/lib/liblg360vr.a
	sudo rm -f /usr/local/include/lg360vr_usb.h
	sudo ldconfig

# Debug build
debug: CFLAGS += -DDEBUG=1 -O0
debug: all

# Check dependencies
check-deps:
	@echo "Checking dependencies..."
	@pkg-config --exists libusb-1.0 || (echo "libusb-1.0 not found. Install with: sudo apt install libusb-1.0-0-dev" && exit 1)
	@echo "Dependencies OK"

# Help
help:
	@echo "Available targets:"
	@echo "  all          - Build library and tests"
	@echo "  tests        - Build test programs"
	@echo "  test_device  - Build device test"
	@echo "  test_communication - Build communication test"
	@echo "  clean        - Remove build files"
	@echo "  install      - Install library system-wide"
	@echo "  uninstall    - Remove installed library"
	@echo "  debug        - Build with debug symbols"
	@echo "  check-deps   - Check for required dependencies"
	@echo "  help         - Show this help"

.PHONY: all tests clean install uninstall debug check-deps help test_device test_communication
