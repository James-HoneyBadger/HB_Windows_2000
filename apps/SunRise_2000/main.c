/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "reader.h"
#include <stdio.h>
static void report(void *ctx, const char *line) {
    (void)ctx;
    puts(line);
}
int main(int argc, char **argv) {
    if (argc != 2) {
        fputs("Usage: sunrise2000 file.mny\n", stderr);
        return 1;
    }
    return inspect_money(argv[1], report, 0);
}
