/* tests/roundtrip.c <file> <indent>: read a JSON file (leniently), write it back */
#define PJ_IMPLEMENTATION
#include "../pocketjson.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    FILE *f = fopen(argv[1], "rb");
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *buf = malloc((size_t)n + 1);
    fread(buf, 1, (size_t)n, f); fclose(f);
    pj_error err;
    pj_doc *doc = pj_parse(buf, (size_t)n, PJ_LENIENT, &err);
    if (!doc) { printf("error: %s (%zu:%zu)\n", err.msg, err.line, err.column); return 1; }
    pj_writer w;
    pj_writer_init(&w, argc > 2 ? atoi(argv[2]) : 0, 0);
    pj_write_node(&w, pj_root(doc));
    size_t len;
    char *out = pj_writer_finish(&w, &len);
    fwrite(out, 1, len, stdout);
    free(out); pj_free(doc); free(buf);
    return 0;
}
