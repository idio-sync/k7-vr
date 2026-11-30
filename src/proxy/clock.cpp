// The game's clock for recordings (`clock fixed` / `clock real`, control.cpp). Killer7 moves by
// the time QueryPerformanceCounter says has passed, so a recording that slows the game down
// (saving frames, `pair`, `freeze`) would play back fast and jump wherever it stalled. With the
// fixed clock the game's counter advances exactly 1/60 s per presented frame; within a frame it
// follows real time up to that 1/60 s, so anything in the game that waits on it still gets there.
// Only the game's own calls (its import) are affected; the mod's timing stays real.
#include "common.h"

#include <mutex>

namespace k7 {

using QPC_t = BOOL(WINAPI*)(LARGE_INTEGER*);
static QPC_t o_QueryPerformanceCounter;
static std::mutex g_clock_mx;
static bool g_fixed;
static LONGLONG g_freq;
static LONGLONG g_frame_virtual;  // the game's counter at the start of this frame (fixed clock)
static LONGLONG g_frame_real;     // the real counter then
static LONGLONG g_offset;         // real clock: what is added to the real counter (keeps it increasing)

static LONGLONG real_now() {
    LARGE_INTEGER t;
    o_QueryPerformanceCounter(&t);
    return t.QuadPart;
}

static LONGLONG game_now_locked() {
    const LONGLONG real = real_now();
    if (!g_fixed) return real + g_offset;
    const LONGLONG step = g_freq / 60;
    return g_frame_virtual + std::min(real - g_frame_real, step);
}

static BOOL WINAPI hk_QueryPerformanceCounter(LARGE_INTEGER* out) {
    if (!out) return FALSE;
    std::lock_guard lock(g_clock_mx);
    out->QuadPart = game_now_locked();
    return TRUE;
}

void install_clock_hook() {
    if (!fake_pad_enabled()) return;  // the harness only (players' games keep the real clock untouched)
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_freq = f.QuadPart;
    patch_import(GetModuleHandleW(nullptr), "KERNEL32.dll", "QueryPerformanceCounter",
                 reinterpret_cast<void*>(&hk_QueryPerformanceCounter), reinterpret_cast<void**>(&o_QueryPerformanceCounter));
    if (!o_QueryPerformanceCounter) o_QueryPerformanceCounter = &QueryPerformanceCounter;
}

void set_fixed_clock(bool fixed) {
    std::lock_guard lock(g_clock_mx);
    if (!g_freq) {
        logf("clock: not hooked (the harness's [probe] fake_pad=1 turns it on)");
        return;
    }
    if (fixed == g_fixed) return;
    const LONGLONG now = game_now_locked();  // the game's time goes on from where it is
    g_fixed = fixed;
    if (fixed) {
        g_frame_virtual = now;
        g_frame_real = real_now();
    } else {
        g_offset = now - real_now();
    }
    logf("clock: %s", fixed ? "fixed (1/60 s per frame)" : "real");
}

void clock_frame() {
    if (!g_freq) return;
    std::lock_guard lock(g_clock_mx);
    if (!g_fixed) return;
    g_frame_virtual += g_freq / 60;
    g_frame_real = real_now();
}

}  // namespace k7
