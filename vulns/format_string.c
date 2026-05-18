/*
 * format_string.c - Format string vulnerability target.
 *
 * Compile (Linux, x86, no protections):
 *   gcc -m32 -fno-stack-protector -no-pie -g \
 *       -o format_string format_string.c
 *
 * Vulnerability:
 *   printf(user_input) treats user input as the format spec. Two primitives:
 *     1. Read: %x / %s / %p leaks stack memory (canaries, return addrs).
 *     2. Write: %n writes the count of printed bytes to an attacker-chosen
 *        address, enabling arbitrary 1/2/4-byte writes (GOT overwrite,
 *        function-pointer redirect, return-address rewrite).
 *
 *   The "secret" global is the lab's read target. The function pointer
 *   `target` is the lab's write target - a successful exploit redirects
 *   target() to win() via %n.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static char secret[32] = "FLAG{format_string_owns_you}";

void win(void) {
    puts("[+] win() reached via %n overwrite");
    system("/bin/sh");
}

void hello(void) {
    puts("[-] hello() - default callback");
}

static void (*target)(void) = hello;

int main(int argc, char **argv) {
    setbuf(stdout, NULL);
    printf("[*] secret @ %p\n", (void *)secret);
    printf("[*] target @ %p (currently -> %p)\n", (void *)&target, (void *)target);
    printf("[*] win    @ %p\n", (void *)win);

    if (argc < 2) {
        fprintf(stderr, "usage: %s <input>\n", argv[0]);
        return 1;
    }
    /* Vulnerable call: user input is the format string. */
    printf(argv[1]);
    putchar('\n');

    target();   /* attacker redirects this to win() via %n */
    return 0;
}
