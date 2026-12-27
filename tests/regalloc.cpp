// Run from the repository root:
// ftlc -std=c++23 -Isrc tests/regalloc.cpp -o regalloc && ./regalloc
#include "support/hash.h"
#include "backend/regalloc.cpp"

int main() {
    using namespace Ftl::Backend;
    // A phi copy makes local_scan decline. Two values are live across
    // a call, with just one preserved register. At -O0 the AArch64
    // allocator has frequency weights but no interval splitting data.
    RegisterFile rf;
    rf.all = {0, 1};
    rf.all_mask = 3;
    rf.caller_saved = 1;
    Vec<i32> calls = {5};
    RegAllocConfig cfg(rf);
    cfg.clobbers = &calls;
    cfg.whole_costs = true;
    Vec<LiveInterval> ivs(3);
    for (auto& iv : ivs) {
        iv.allowed = rf.all_mask;
        iv.weight = 1;
    }
    ivs[0].add_range(0, 9);
    ivs[1].add_range(1, 8);
    ivs[2].add_range(9, 12);
    ivs[0].copies.push_back({2, 1});
    ivs[2].copies.push_back({0, 1});
    join_groups(ivs, 0, 2);
    Vec<i32> loc(ivs.size(), no_loc);
    if (local_scan(ivs, cfg, loc) >= 0) return 1;
    if (linear_scan(ivs, cfg, loc) != 1) return 2;
    if (!((loc[0] == 1 && loc[1] == -1) || (loc[1] == 1 && loc[0] == -1))) return 3;

    // A highly fragmented interval skips try_split. Eviction must still
    // initialize the spill costs before pricing the existing register.
    SplitInfo split;
    split.ctx = &split;
    split.build = [](void* ctx, int) {
        auto& info = *static_cast<SplitInfo*>(ctx);
        info.spill_cost = [](void*, i32 v) { return v == 0 ? 100.0f : 1.0f; };
    };
    cfg.clobbers = nullptr;
    cfg.split = &split;
    Vec<LiveInterval> fragmented(2);
    fragmented[0].allowed = fragmented[1].allowed = 1;
    fragmented[0].weight = 1;
    fragmented[0].add_range(0, 201);
    fragmented[1].weight = 10;
    for (int i = 1; i < 200; i += 2) fragmented[1].ranges.push_back({i, i + 1});
    loc.assign(2, no_loc);
    if (linear_scan(fragmented, cfg, loc) != 1) return 4;
    if (loc[0] != 0 || loc[1] != -1) return 5;
    return 0;
}
