#include <stdio.h>
#include <stdlib.h>
#ifdef defer
#error defer must come from stddefer.h
#endif
#include <stddefer.h>
#include <stddefer.h>
#if __STDC_DEFER_TS25755__ != 1 || __STDC_VERSION_STDDEFER_H__ != 202602L
#error missing defer feature macros
#endif

#define CHECK(x) do { if (!(x)) { printf("failed at line %d\n", __LINE__); return 1; } } while (0)
#define RECORD(x) _Defer record(x)

static unsigned log_value;
static void record(int x) { log_value = log_value * 10 + x; }
static void cleanup(int *x) { record(*x); }

static int result(int n) {
    int x = 1;
    RECORD(x);
    defer { record(2); x++; }
    if (n) return x++;
    defer record(3);
    return ++x;
}

static void loops(void) {
    defer record(9);
    for (int i = 1; i <= 4; ++i) {
        defer record(i);
        if (i == 1) continue;
        { defer record(5); if (i == 3) break; }
    }
}

static void jumps(void) {
    int n = 0;
again:
    defer record(++n);
    if (!n) goto again;
    { defer record(4); goto done; }
done:
    record(6);
}

static int local_labels(int early) {
    defer {
        int n = 0;
    top:
        record(++n);
        if (n < 2) goto top;
        defer record(3);
        for (int k = 0; k < 3; ++k) {
            if (k == 1) continue;
            if (k == 2) break;
            record(4);
        }
    }
    if (early) return 5;
    record(6);
    return 7;
}

static int memory(int early) {
    int *p = malloc(sizeof *p);
    if (!p) return -1;
    defer free(p);
    *p = 42;
    defer { record(*p / 10); *p = 0; }
    if (early) return *p;
    return *p + 1;
}

static void multi(int x) {
    defer record(8);
    switch (x) {
        case 1: { defer record(1); break; }
        case 2: { defer record(2); return; }
        default: { defer record(3); }
    }
    record(4);
}

static void by_scope(void) {
    int x = 1;
    if (x) defer record(x);
    for (int i = 2; i < 4; i++) defer record(i);
    defer if (x == 5) record(x);
    { int x = 4; defer record(x); }
    x = 5;
}

typedef struct { int x, y; } Pair;
static Pair pair(void) {
    Pair p = {4, 7};
    defer { p.x = 9; record(p.x); }
    return p;
}

int main(void) {
    CHECK(result(1) == 1 && log_value == 23);
    log_value = 0;
    CHECK(result(0) == 2 && log_value == 323);
    log_value = 0;
    loops();
    CHECK(log_value == 152539);
    log_value = 0;
    jumps();
    CHECK(log_value == 1462);
    log_value = 0;
    CHECK(local_labels(1) == 5 && log_value == 1243);
    log_value = 0;
    CHECK(local_labels(0) == 7 && log_value == 61243);
    log_value = 0;
    CHECK(memory(0) == 43 && memory(1) == 42 && log_value == 44);
    log_value = 0;
    multi(1); multi(2); multi(3);
    CHECK(log_value == 14828348);
    log_value = 0;
    by_scope();
    CHECK(log_value == 12345);
    log_value = 0;
    { RECORD(3); int x __attribute__((cleanup(cleanup))) = 2; defer record(1); }
    CHECK(log_value == 123);
    int x = 1, y = ({ defer x++; x; });
    CHECK(x == 2 && y == 1);
    log_value = 0;
    Pair p = pair();
    CHECK(p.x == 4 && p.y == 7 && log_value == 9);
    puts("defer ok");
    return 0;
}
