#include <cassert>
#include <cstdio>
#include "gap_counter.hpp"

static void test_normal_run() {
    GapCounter gc;
    for(uint32_t seq = 0; seq <= 10; seq++){
        gc.observe(0x081, seq);
    }

    GapStats s = gc.stats(0x081);
    assert(s.received == 11);
    assert(s.lost == 0);
    assert(s.duplicates == 0);
}

static void test_wrap() {
    GapCounter gc;
    gc.observe(0x081, 254);
    gc.observe(0x081, 255);
    gc.observe(0x081, 0);
    gc.observe(0x081, 1);

    GapStats s = gc.stats(0x081);
    assert(s.received == 4);
    assert(s.lost == 0);
}

static void test_skip() {
    GapCounter gc;
    gc.observe(0x081, 3);
    gc.observe(0x081, 7);

    GapStats s = gc.stats(0x081);
    assert(s.received == 2);
    assert(s.lost == 3);
}

static void test_duplicate() {
    GapCounter gc;
    gc.observe(0x081, 5);
    gc.observe(0x081, 5);

    GapStats s = gc.stats(0x081);
    assert(s.duplicates == 1);
    assert(s.lost == 0);
    assert(s.received == 2);
}

static void test_independent_ids() {
    GapCounter gc;
    gc.observe(0x080, 10);
    gc.observe(0x081, 20);
    gc.observe(0x082, 30);

    gc.observe(0x080, 11);
    gc.observe(0x081, 22);
    gc.observe(0x082, 31);

    assert(gc.stats(0x080).lost == 0);
    assert(gc.stats(0x081).lost == 1);
    assert(gc.stats(0x082).lost == 0);
    assert(gc.stats(0x080).received == 2);

}

static void test_first_baseline() {
    GapCounter gc;
    gc.observe(0x081, 100);

    GapStats s = gc.stats(0x081);
    assert(s.lost == 0);
    assert(s.received == 1);
}

static void test_unknown_id() {
    GapCounter gc;

    GapStats s = gc.stats(0x123);
    assert(s.received == 0);
    assert(s.lost == 0);
    assert(s.duplicates == 0);
}

static void test_wrap_16bit(){
    GapCounter gc(65536);
    gc.observe(0x100, 65534);
    gc.observe(0x100, 65535);
    gc.observe(0x100, 0);
    assert(gc.stats(0x100).lost == 0);
}

int main() {
    test_normal_run();
    test_wrap();
    test_skip();
    test_duplicate();
    test_independent_ids();
    test_first_baseline();
    test_unknown_id();
    test_wrap_16bit();
    std::printf("All tests passed\n");
    return 0;
}