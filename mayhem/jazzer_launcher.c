/*
 * Mayhem only runs an ELF as a target, and a Jazzer.js target is a Node script. This launcher is
 * the ELF: it replaces itself with `node jazzer <bundle> --sync -- <args>`, so Jazzer.js's
 * libFuzzer sees the arguments Mayhem passes. Paths and the extra libFuzzer flags are set by
 * build.sh with -DNODE_BIN, -DJAZZER_CLI, -DBUNDLE and -DEXTRA_FLAG (optional).
 */
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(int argc, char **argv) {
    char **args = calloc((size_t)argc + 8, sizeof *args);
    if (!args) return 1;
    int n = 0;
    args[n++] = (char *)NODE_BIN;
    args[n++] = (char *)JAZZER_CLI;
    args[n++] = (char *)BUNDLE;
    args[n++] = (char *)"--sync";
    args[n++] = (char *)"--";
#ifdef EXTRA_FLAG
    args[n++] = (char *)EXTRA_FLAG;
#endif
    for (int i = 1; i < argc; i++) args[n++] = argv[i];
    args[n] = NULL;
    execv(NODE_BIN, args);
    perror("execv " NODE_BIN);
    return 127;
}
