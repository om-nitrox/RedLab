/*
 * stack_overflow.c - Classic stack-based buffer overflow target.
 *
 * Compile (Linux, x86, no protections):
 *   gcc -m32 -fno-stack-protector -z execstack -no-pie -g \
 *       -o stack_overflow stack_overflow.c
 *
 * Compile (Windows, MinGW x86, no protections):
 *   i686-w64-mingw32-gcc -m32 -fno-stack-protector -no-pie -g \
 *       -o stack_overflow.exe stack_overflow.c
 *
 * Vulnerability:
 *   strcpy() copies an attacker-controlled argument into a fixed-size buffer.
 *   Overflowing the buffer corrupts the saved return address on the stack and
 *   redirects execution. With NX off and ASLR off the canonical exploit is
 *   "ret-to-shellcode" placed in the buffer or in an env var.
 *
 *   With NX on, the same primitive is exploited via ROP / ret2libc; see
 *   exploits/exploit_bof.py for the ROP variant.
 *
 * For controlled lab use only. Do not deploy.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void win(void) {
    /* Target function the exploit redirects execution to. */
    puts("[+] win() reached - control flow hijacked");
    system("/bin/sh");
}

void vulnerable(const char *input) {
    char buffer[64];
    /* Intentional: no bounds check. */
    strcpy(buffer, input);
    printf("[*] You said: %s\n", buffer);
}

int main(int argc, char **argv) {
    setbuf(stdout, NULL);
    if (argc < 2) {
        fprintf(stderr, "usage: %s <input>\n", argv[0]);
        return 1;
    }
    printf("[*] win() at %p\n", (void *)win);
    vulnerable(argv[1]);
    puts("[*] returned cleanly");
    return 0;
}
