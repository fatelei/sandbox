CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -D_GNU_SOURCE

# Platform-specific settings
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
    LDFLAGS = -lseccomp
    CFLAGS += -DHAS_LINUX_FEATURES=1
else
    LDFLAGS =
    CFLAGS += -DHAS_LINUX_FEATURES=0
endif

SRCDIR = src
BUILDDIR = build
TARGET = $(BUILDDIR)/sandboxbox

SOURCES = $(wildcard $(SRCDIR)/*.c)
OBJECTS = $(SOURCES:$(SRCDIR)/%.c=$(BUILDDIR)/%.o)

all: $(TARGET)

$(TARGET): $(OBJECTS) | $(BUILDDIR)
	$(CC) $(OBJECTS) -o $@ $(LDFLAGS)

$(BUILDDIR)/%.o: $(SRCDIR)/%.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

clean:
	rm -rf $(BUILDDIR)

install: $(TARGET)
	sudo cp $(TARGET) /usr/local/bin/

test: $(TARGET)
	./scripts/test.sh

.PHONY: all clean install test