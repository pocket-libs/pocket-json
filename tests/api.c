/* tests/api.c: what's valid, what's not - & the API */
#define PJ_IMPLEMENTATION
#include "../pocketjson.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { printf("%s:%d: %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static int valid(const char *s, unsigned flags) {
    pj_doc *d = pj_parse(s, (size_t)-1, flags, NULL);
    pj_free(d);
    return d != NULL;
}

static char *roundtrip(const char *s, int indent) {
    pj_doc *d = pj_parse(s, (size_t)-1, PJ_LENIENT, NULL);
    if (!d) return NULL;
    pj_writer w;
    pj_writer_init(&w, indent, 0);
    pj_write_node(&w, pj_root(d));
    pj_free(d);
    return pj_writer_finish(&w, NULL);
}

int main(void) {
    const char *good[] = {
        "0", "-0", "1.5e10", "-1.5E-10", "1e+2", "\"\"", "\"a\\u00e9\\ud83d\\ude00\"", "true", "false", "null",
        "[]", "{}", " [ 1 , 2 ] ", "{\"a\":{\"b\":[{}]}}", "[\"\\\"\\\\\\/\\b\\f\\n\\r\\t\"]",
        "123456789012345678901234567890", "-9223372036854775808", "9223372036854775807", "\"\xc3\xa9\""
    };
    const char *bad[] = {
        "", " ", "01", "1.", ".5", "-", "+1", "1e", "1e+", "--1", "0x10", "[1,]", "{\"a\":1,}", "[1 2]",
        "{\"a\" 1}", "{a:1}", "{\"a\":}", "[", "]", "{", "\"abc", "\"\\x\"", "\"\\u12\"", "\"\\u12G4\"",
        "tru", "nul", "falsey", "[1]x", "// c\n1", "\"a\tb\"", "NaN", "Infinity", "'a'", "[1,,2]", "{,}", "[,]"
    };
    for (size_t i = 0; i < sizeof good / sizeof *good; i++) {
        if (!valid(good[i], PJ_STRICT)) { printf("should be valid: %s\n", good[i]); failures++; }
    }
    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) {
        if (valid(bad[i], PJ_STRICT)) { printf("should be invalid: %s\n", bad[i]); failures++; }
    }
    /* lenient: comments, trailing commas, raw control characters */
    CHECK(valid("// c\n[1, /* x */ 2,] // end", PJ_LENIENT));
    CHECK(valid("{\"a\":1,}", PJ_LENIENT));
    CHECK(valid("\"a\tb\"", PJ_LENIENT));
    CHECK(!valid("[1,,2]", PJ_LENIENT));
    CHECK(!valid("/* never ends", PJ_LENIENT));

    /* errors: where */
    {
        pj_error e;
        CHECK(pj_parse("{\n  \"a\": [1, 2,\n  x]\n}", (size_t)-1, PJ_STRICT, &e) == NULL);
        CHECK(e.line == 3 && e.column == 3);
        CHECK(e.msg && strcmp(e.msg, "unexpected character") == 0);
        /* (counted in the text as it was - not as unescaped) */
        CHECK(pj_parse("[\"a\\nb\\nc\", x]", (size_t)-1, PJ_STRICT, &e) == NULL && e.line == 1 && e.column == 13);
    }

    /* the API */
    {
        const char *src = "{\"name\": \"Ann\", \"tags\": [\"a\", [1, 2], {\"x\": null}], \"n\": 42, \"f\": 2.5,"
                          " \"big\": 123456789012345678901234567890, \"name\": \"Bob\", \"t\": true}";
        pj_doc *d = pj_parse(src, (size_t)-1, PJ_STRICT, NULL);
        const pj_node *root = pj_root(d);
        CHECK(pj_type_of(root) == PJ_OBJECT && pj_len(root) == 7);
        CHECK(strcmp(pj_str(pj_get(root, "name", (size_t)-1), NULL), "Bob") == 0);   /* the last one */
        const pj_node *tags = pj_get(root, "tags", 4);
        CHECK(pj_type_of(tags) == PJ_ARRAY && pj_len(tags) == 3);
        CHECK(pj_len(pj_at(tags, 1)) == 2 && pj_int(pj_at(pj_at(tags, 1), 1)) == 2);
        CHECK(pj_type_of(pj_get(pj_at(tags, 2), "x", 1)) == PJ_NULL);
        CHECK(pj_at(tags, 3) == NULL);
        CHECK(pj_int(pj_get(root, "n", 1)) == 42 && pj_float(pj_get(root, "f", 1)) == 2.5);
        size_t bl;
        const char *big = pj_str(pj_get(root, "big", 3), &bl);
        CHECK(pj_type_of(pj_get(root, "big", 3)) == PJ_BIGINT && bl == 30 && memcmp(big, "123456789012345678901234567890", 30) == 0);
        CHECK(pj_bool(pj_get(root, "t", 1)));
        /* walking: keys & values, by pj_next */
        int count = 0;
        for (const pj_node *k = pj_child(root); k; k = pj_next(pj_next(k))) count++;
        CHECK(count == 7);
        count = 0;
        for (const pj_node *c = pj_child(tags); c; c = pj_next(c)) count++;
        CHECK(count == 3);
        CHECK(pj_next(root) == NULL);
        CHECK(pj_child(pj_get(pj_at(tags, 2), "x", 1)) == NULL);
        pj_free(d);
    }

    /* in place */
    {
        char buf[] = "[\"a\\nb\", 1]";
        pj_doc *d = pj_parse_insitu(buf, strlen(buf), PJ_STRICT, NULL);
        size_t l;
        const char *s = pj_str(pj_at(pj_root(d), 0), &l);
        CHECK(l == 3 && s >= buf && s < buf + sizeof buf && memcmp(s, "a\nb", 3) == 0);
        pj_free(d);
    }

    /* ...just a part of something longer: nothing past it counts, or changes */
    {
        char lines[] = "[1]\n[2]", digits[] = "12345", open[] = "[1 ]";
        pj_doc *d = pj_parse_insitu(lines, 3, PJ_STRICT, NULL);
        CHECK(d && pj_len(pj_root(d)) == 1 && strcmp(lines, "[1]\n[2]") == 0);
        pj_free(d);
        d = pj_parse_insitu(digits, 3, PJ_STRICT, NULL);
        CHECK(d && pj_int(pj_root(d)) == 123 && strcmp(digits, "12345") == 0);
        pj_free(d);
        CHECK(pj_parse_insitu(open, 3, PJ_STRICT, NULL) == NULL && strcmp(open, "[1 ]") == 0);
    }
    /* floats, as integers: the closest one, if they don't fit */
    {
        pj_doc *d = pj_parse("[1e300, -1e300, -2.9, 9223372036854775807.0]", (size_t)-1, PJ_STRICT, NULL);
        const pj_node *r = pj_root(d);
        CHECK(pj_int(pj_at(r, 0)) == INT64_MAX && pj_int(pj_at(r, 1)) == INT64_MIN);
        CHECK(pj_int(pj_at(r, 2)) == -2 && pj_int(pj_at(r, 3)) == INT64_MAX);
        pj_free(d);
    }
    /* more digits than the slow way keeps: before the point, or after it */
    {
        static char s[3000];
        for (int zeros = 700; zeros < 1200; zeros += 50) {
            double v = 0;
            /* (2^53 + 1, a tie - & a bit more, that far away) */
            int n = snprintf(s, sizeof s, "9007199254740993.");
            memset(s + n, '0', (size_t)zeros); n += zeros;
            strcpy(s + n, "1");
            CHECK(pj_parse_double(s, strlen(s), &v) && v == 9007199254740994.0);
            /* (the same, times 10^zeros - & back) */
            n = snprintf(s, sizeof s, "9007199254740993");
            memset(s + n, '0', (size_t)zeros); n += zeros;
            snprintf(s + n, sizeof s - (size_t)n, "1e-%d", zeros + 1);
            CHECK(pj_parse_double(s, strlen(s), &v) && v == 9007199254740994.0);
        }
    }

    /* writing */
    {
        char *o = roundtrip("{\"a\": [1, {}, []], \"b\": {\"c\": \"x\\u000by\"}}", 2);
        CHECK(o && strcmp(o, "{\n  \"a\": [\n    1,\n    {},\n    []\n  ],\n  \"b\": {\n    \"c\": \"x\\u000by\"\n  }\n}") == 0);
        free(o);
        o = roundtrip("[1.0, 0.1, 1e21, 1e-7, 1e-8, -0.0, 100]", 0);
        CHECK(o && strcmp(o, "[1.0,0.1,1e+21,0.0000001,1e-8,-0.0,100]") == 0);
        free(o);
        pj_writer w;
        pj_writer_init(&w, 0, PJ_W_JS_FLOATS | PJ_W_ASCII | PJ_W_SLASH);
        pj_begin_array(&w);
        pj_double(&w, 1.0); pj_double(&w, 1e21); pj_double(&w, 1e-7); pj_double(&w, NAN);
        pj_string(&w, "é😀/", (size_t)-1);
        pj_int64(&w, INT64_MIN); pj_uint64(&w, UINT64_MAX);
        pj_end_array(&w);
        o = pj_writer_finish(&w, NULL);
        CHECK(o && strcmp(o, "[1,1e+21,1e-7,null,\"\\u00E9\\uD83D\\uDE00\\/\",-9223372036854775808,18446744073709551615]") == 0);
        if (o && failures) printf("%s\n", o);
        free(o);
    }
    /* as ASCII, what's not UTF-8: U+FFFD - & what's after it, still there */
    {
        pj_writer w;
        pj_writer_init(&w, 0, PJ_W_ASCII);
        pj_string(&w, "caf\xe9 \"x \xf0\x9f\x98 \xf7\xbf\xbf\xbf.", (size_t)-1);
        char *o = pj_writer_finish(&w, NULL);
        CHECK(o && strcmp(o, "\"caf\\uFFFD \\\"x \\uFFFD\\uFFFD\\uFFFD \\uFFFD\\uFFFD\\uFFFD\\uFFFD.\"") == 0);
        free(o);
    }
    /* as deep as it can be read: it can be written, too */
    {
        size_t n = 1024;
        char *deep = (char *)malloc(2 * n + 1);
        memset(deep, '[', n); memset(deep + n, ']', n); deep[2 * n] = 0;
        char *o = roundtrip(deep, 0);
        CHECK(o && strcmp(o, deep) == 0);
        free(o);
        free(deep);
    }
    /* deep nesting: refused past PJ_MAX_DEPTH, not a crash */
    {
        size_t n = 100000;
        char *deep = (char *)malloc(2 * n + 1);
        memset(deep, '[', n); memset(deep + n, ']', n); deep[2 * n] = 0;
        pj_error e;
        CHECK(pj_parse(deep, 2 * n, PJ_STRICT, &e) == NULL && strcmp(e.msg, "nested too deep") == 0);
        free(deep);
    }
    printf("%s: %d failures\n", failures ? "FAILED" : "ok", failures);
    return failures != 0;
}
