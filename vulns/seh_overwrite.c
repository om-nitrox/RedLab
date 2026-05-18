/*
 * seh_overwrite.c - Windows Structured Exception Handler (SEH) overwrite target.
 *
 * Compile (Windows, MinGW x86, no protections):
 *   i686-w64-mingw32-gcc -m32 -fno-stack-protector -no-pie -g \
 *       -Wl,--no-seh -o seh_overwrite.exe seh_overwrite.c
 *
 * Vulnerability:
 *   strcpy() into a stack buffer overflows past the saved EBP/EIP and into
 *   the SEH record (next-SEH pointer + SE handler pointer) further up the
 *   stack. Triggering an exception (e.g. forcing a null write or memcpy
 *   beyond the segment) hands control to the attacker-controlled handler.
 *
 *   Classic exploit chain:
 *     1. Overflow buffer until SEH is overwritten with POP POP RET gadget.
 *     2. Next-SEH points to a short JMP backwards into shellcode.
 *     3. Trigger exception -> handler runs gadget -> RET into JMP -> shellcode.
 *
 *   Mitigations: SafeSEH, SEHOP, /GS, ASLR. This binary is built without them
 *   on purpose (linker flag --no-seh) for lab study only.
 */

#include <stdio.h>
#include <string.h>
#include <windows.h>

void vulnerable(const char *input) {
    char buffer[128];
    strcpy(buffer, input);  /* unbounded */
    /* Force a write that may dereference garbage to trigger SEH dispatch. */
    *(volatile char *)buffer = buffer[0];
    printf("[*] echoed %u bytes\n", (unsigned)strlen(buffer));
}

int main(int argc, char **argv) {
    setbuf(stdout, NULL);
    if (argc < 2) {
        fprintf(stderr, "usage: %s <input>\n", argv[0]);
        return 1;
    }
    __try {
        vulnerable(argv[1]);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        puts("[*] handler caught (default)");
    }
    return 0;
}
