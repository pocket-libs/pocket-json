/* tests/numbers.c: doubles -> shortest text -> doubles; text -> doubles (vs strtod) */
#define PJ_IMPLEMENTATION
#include "../pocketjson.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static uint64_t state = 88172645463325252ULL;
static uint64_t rnd(void) { state ^= state << 13; state ^= state >> 7; state ^= state << 17; return state; }

/* the fewest significant digits that read back as d (brute force) */
static int shortest_len(double d) {
    char b[64];
    for (int prec = 1; prec <= 17; prec++) {
        snprintf(b, sizeof b, "%.*e", prec - 1, d);
        if (strtod(b, NULL) == d) return prec;
    }
    return 17;
}

static int sig_digits(const char *s) {
    int n = 0, started = 0, trailing = 0;
    for (; *s && *s != 'e'; s++) {
        if (*s >= '0' && *s <= '9') {
            if (*s != '0') started = 1;
            if (started) { n++; if (*s == '0') trailing++; else trailing = 0; }
        }
    }
    return n - trailing;
}

static long failures = 0;
static void check_double(double d) {
    char b[40];
    pj_format_double(b, d, 0);
    double back;
    if (!pj_parse_double(b, strlen(b), &back) || memcmp(&back, &d, 8) != 0) {
        if (failures++ < 10) printf("roundtrip: %.17g -> %s -> %.17g\n", d, b, back);
        return;
    }
    if (strtod(b, NULL) != d) { if (failures++ < 10) printf("strtod disagrees: %s\n", b); return; }
    int want = shortest_len(d), got = sig_digits(b);
    if (d != 0 && got != want) { if (failures++ < 10) printf("not shortest: %.17g -> %s (%d vs %d)\n", d, b, got, want); }
}

static void check_text(const char *s) {
    double a, b = strtod(s, NULL);
    if (!pj_parse_double(s, strlen(s), &a)) { if (failures++ < 10) printf("didn't parse: %s\n", s); return; }
    if (memcmp(&a, &b, 8) != 0) { if (failures++ < 10) printf("parse: %s -> %.17g (strtod: %.17g)\n", s, a, b); }
}

int main(int argc, char **argv) {
    long n = argc > 1 ? atol(argv[1]) : 1000000;
    /* edge cases */
    double edges[] = {5e-324, 1e-323, 2.2250738585072009e-308, 2.2250738585072014e-308, 1.7976931348623157e308,
                      0.1, 0.2, 0.3, 1.0/3, 2.0/3, 1e21, 1e22, 1e23, 9007199254740993.0, 123456789012345680.0,
                      4.35, 0.000001, 1e-7, 100, 1e16, 1e17, 5e-310, 1.5, -0.0, 0.0};
    for (size_t i = 0; i < sizeof edges / sizeof *edges; i++) check_double(edges[i]);
    /* random bit patterns */
    for (long i = 0; i < n; i++) {
        uint64_t bits = rnd();
        double d;
        memcpy(&d, &bits, 8);
        if (isnan(d) || isinf(d)) continue;
        check_double(d);
    }
    /* "nice" numbers */
    for (long i = 0; i < n / 4; i++) check_double((double)(rnd() % 1000000) / (double)(1 + rnd() % 10000));
    /* random decimal text */
    char s[128];
    const char *fixed[] = {"0", "-0", "1e-400", "1e400", "2.4703282292062327e-324", "2.4703282292062328e-324",
        "4.9406564584124654e-324", "1.7976931348623158e308", "1.7976931348623159e308",
        "9007199254740993", "9007199254740992.5", "0.1000000000000000055511151231257827021181583404541015625",
        "2.2250738585072011e-308", "7.2057594037927933e16", "123456789012345678901234567890e-10",
        "0.000000000000000000000000000000000000000000001e300", "1e-342", "1e-343", "1e308", "1e309"};
    for (size_t i = 0; i < sizeof fixed / sizeof *fixed; i++) check_text(fixed[i]);
    for (long i = 0; i < n; i++) {
        int digits = 1 + (int)(rnd() % 30), k = 0;
        if (rnd() % 2) s[k++] = '-';
        s[k++] = (char)('1' + rnd() % 9);
        int dot = (int)(rnd() % (digits + 1));
        for (int j = 1; j < digits; j++) {
            if (j == dot) s[k++] = '.';
            s[k++] = (char)('0' + rnd() % 10);
        }
        if (rnd() % 2) k += snprintf(s + k, sizeof s - (size_t)k, "e%d", (int)(rnd() % 700) - 350);
        s[k] = 0;
        check_text(s);
    }
    /* halfway cases: exactly between two doubles (17+ digits) */
    for (long i = 0; i < n / 10; i++) {
        uint64_t bits = (rnd() % 0x7FE0000000000000ULL) & ~1ULL;
        double a, b;
        memcpy(&a, &bits, 8); bits++; memcpy(&b, &bits, 8);
        /* (the midpoint, to 40 digits - exact enough to test rounding near it) */
        snprintf(s, sizeof s, "%.40e", a + (b - a) / 2);
        check_text(s);
    }
    printf("%s: %ld failures\n", failures ? "FAILED" : "ok", failures);
    return failures != 0;
}
