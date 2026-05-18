# Build vulnerable lab binaries with protections OFF on purpose.
# These are intended to be exploited; never deploy.

CC_LIN     ?= gcc
CC_WIN     ?= i686-w64-mingw32-gcc

CFLAGS_LIN  = -m32 -fno-stack-protector -z execstack -no-pie -g -O0
CFLAGS_WIN  = -m32 -fno-stack-protector -no-pie -g -O0

LIN_BINS    = stack_overflow format_string
WIN_BINS    = seh_overwrite.exe

all: linux windows

linux: $(LIN_BINS)

windows: $(WIN_BINS)

stack_overflow: stack_overflow.c
	$(CC_LIN) $(CFLAGS_LIN) -o $@ $<

format_string: format_string.c
	$(CC_LIN) $(CFLAGS_LIN) -o $@ $<

seh_overwrite.exe: seh_overwrite.c
	$(CC_WIN) $(CFLAGS_WIN) -Wl,--no-seh -o $@ $<

clean:
	rm -f $(LIN_BINS) $(WIN_BINS) *.o

# Disable ASLR for the current shell (Linux):
#   echo 0 | sudo tee /proc/sys/kernel/randomize_va_space
# Re-enable:
#   echo 2 | sudo tee /proc/sys/kernel/randomize_va_space

.PHONY: all linux windows clean
