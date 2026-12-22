/* tests/halfway.c: decimal text exactly at (or right by) the middle of two doubles */
#define PJ_IMPLEMENTATION
#include "../pocketjson.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "r");
    static char line[8192];
    long n = 0, bad = 0;
    while (fgets(line, sizeof line, f)) {
        char *sp = strrchr(line, ' ');
        *sp = 0;
        unsigned long long want = strtoull(sp + 1, NULL, 10);
        double d;
        pj_parse_double(line, strlen(line), &d);
        unsigned long long got;
        memcpy(&got, &d, 8);
        n++;
        if (got != want && bad++ < 5) printf("%.60s...: %llx vs %llx\n", line, got, want);
    }
    printf("%s: %ld of %ld\n", bad ? "FAILED" : "ok", bad, n);
    return bad != 0;
}
