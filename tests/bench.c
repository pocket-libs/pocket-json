/* tests/bench.c <file>...: how fast PocketJSON reads & writes them */
#define _POSIX_C_SOURCE 199309L
#define PJ_IMPLEMENTATION
#include "../pocketjson.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static char *slurp(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb");
    fseek(f, 0, SEEK_END); *n = (size_t)ftell(f); fseek(f, 0, SEEK_SET);
    char *b = malloc(*n + 1);
    if (fread(b, 1, *n, f) != *n) exit(1);
    fclose(f); b[*n] = 0;
    return b;
}
/* (the best of several runs: MB/s) */
#define BEST(label, mb, body) do { double best = 1e9; for (int r = 0; r < 7; r++) { double t0 = now(); body; double t = now() - t0; if (t < best) best = t; } printf("  %-22s %8.0f MB/s\n", label, (mb) / best); } while (0)

int main(int argc, char **argv) {
    for (int a = 1; a < argc; a++) {
        size_t n;
        char *text = slurp(argv[a], &n);
        double mb = n / 1e6;
        printf("%s (%.1f MB)\n", strrchr(argv[a], '/') ? strrchr(argv[a], '/') + 1 : argv[a], mb);
        BEST("pocketjson parse", mb, { pj_doc *d = pj_parse(text, n, PJ_STRICT, NULL); if (!d) { puts("fail"); exit(1); } pj_free(d); });
        pj_doc *d = pj_parse(text, n, PJ_STRICT, NULL);
        BEST("pocketjson write", mb, { pj_writer w; pj_writer_init(&w, 0, 0); pj_write_node(&w, pj_root(d)); free(pj_writer_finish(&w, NULL)); });
        BEST("pocketjson pretty", mb, { pj_writer w; pj_writer_init(&w, 4, 0); pj_write_node(&w, pj_root(d)); free(pj_writer_finish(&w, NULL)); });
        pj_free(d);
        free(text);
    }
    return 0;
}
