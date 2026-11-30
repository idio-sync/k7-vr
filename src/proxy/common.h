#pragma once
// Shared declarations for the probe DLL.
#include <windows.h>
#include <d3d11.h>
#include <cstdint>
#include <string>
#include <vector>

struct _XINPUT_STATE;

namespace k7 {

// Paths: the game folder and our k7vr\ folder inside it.
extern std::wstring g_game_dir;
extern std::wstring g_dir;
void init_paths();
std::wstring path_in(const wchar_t* name);  // g_dir + L"\\" + name

void log_open();

// Crash reports in k7vr.log (crash.cpp).
void install_crash_log();
void log_exit(bool process_exit);
void crash_test();  // the `crashtest` command: crashes the game on purpose
void logf(const char* fmt, ...);
// `waitlog`: watch for the next log line containing `text` (log_watch_hit turns true once).
void log_watch(const std::string& text);
bool log_watch_hit();

// Import and vtable patching.
bool patch_import(HMODULE module, const char* dll, const char* func, void* hook, void** orig);
bool patch_vtbl(void* object, int index, void* hook, void** orig);

// Hook installers (called from DllMain).
void install_d3d_hooks();
void install_compile_hook();
void install_folder_hook();
void install_file_hooks();
// The game's clock (clock.cpp): `clock fixed` makes it advance 1/60 s per presented frame.
void install_clock_hook();
void set_fixed_clock(bool fixed);
void clock_frame();  // once per presented frame (hooks_d3d.cpp)
void install_vr_profile();  // VR: the game's killer7.ini from k7vr\ with the controllers' bindings
void start_audio_mute();

// Memory probing (memscan.cpp), run from the command file on the render thread.
void mem_scanf(float lo, float hi);
void mem_rescanf(float lo, float hi);
void mem_peekf(uintptr_t addr);
void mem_peekd(uintptr_t addr);
void mem_pokef(uintptr_t addr, float value);
void mem_pokehits(float value);
void mem_scanpair(float a, float b, float tol, int window);
void mem_watch(uintptr_t addr, int hits, bool rw = false);  // rw: reads too
void mem_watchhit(size_t index, int hits);
void mem_patch(uintptr_t addr, const std::vector<uint8_t>& bytes);
void mem_dumpf(uintptr_t addr, int count, const std::string& tag);
void scan_projection();  // hooks_d3d.cpp

// FOV inflation (fov_inflate.cpp): the game culls with a wider FOV; shaders restore framing.
void set_fov_inflate(float degrees);  // 0 = off
float fov_inflate_intended();         // the game's intended FOV this frame, 0 when not inflating
float fov_inflate_current();          // the inflated FOV the game projects with, 0 when not inflating

// DXBC checksum (first 8 bytes of the container's MD5), used to name shaders.
uint64_t dxbc_hash(const void* bytecode, size_t size);

bool save_png(const std::wstring& path, UINT width, UINT height, UINT pitch, const uint8_t* bgra);

// Command file (k7vr\cmd.txt) and scripted pad.
struct Requests {
    bool capture = false;
    bool shot = false;
    bool pair = false;       // save the next two frames (left and right eye in stereo mode)
    float stereo = -1;       // >= 0: new eye separation in GX eye-space units (0 = off)
    bool view = false;       // new free-look angles from the game camera
    float yaw = 0, pitch = 0;
    bool sweep = false;      // `sweep`: capture the next frame for this head direction
    float sweep_yaw = 0, sweep_pitch = 0;
};
// Our own shaders (entry point "main"), through the real compiler; null on failure (logged).
ID3DBlob* compile_hlsl(const char* src, const char* target, const char* name);

// Aim mode (aim.cpp).
bool aim_mode_now();                          // the render camera is the first-person aim camera
bool aim_camera(float eye[3], float target[3]);  // the render camera's eye and look-at target (world)
void aim_set(float yaw, float pitch);         // aim angles (radians), velocities zeroed
bool aim_widen_clamp(float limit_rad);        // the game's pitch limit (36 degrees) -> +-limit
// Laser-pointer screens (aim.cpp): the silhouette shot that starts a target.
bool pointer_install();
bool pointer_active(float* plane_distance);  // the dot updated since the last call; its plane's distance (game units)
void pointer_set(bool on, float x, float y);  // steer the dot (game camera eye space, units) from the next update
void request_scan_point();  // `scanpoint`: scan memory for the next single-point draw's x,y
void request_aim_trace(int frames);  // `aimtrace N`: log aim/camera yaws for N aim-mode frames
void request_hud_log(int frames);    // `hudlog N`: log the draws routed to the HUD overlay for N frames
// `expect KIND MS`: check how the next MS of frames go to the headset (hooks_d3d.cpp, g_expect)
void request_expect(const std::string& kind, unsigned ms);
// `record N [STEP [DIV]]`: save the next N frames' left eye, every STEP-th, at 1/DIV size (rec_*.png)
void request_record(unsigned frames, unsigned step, unsigned div);
void set_gun_param(const std::string& name, const float v[3]);  // `gun` command: scale/pivot/clip/converge/depth/hudmask

Requests control_poll();      // once per frame
void set_capture_snaps(std::vector<unsigned> draws);  // next capture also saves the RT after these draws
bool fake_pad_enabled();
void install_xinput_hook();  // the game's XInputGetStateEx lookup gets the mod's pad (xinput.cpp)
void pad_apply(_XINPUT_STATE* state);  // ORs scripted input into player 1's state

// Scripted keyboard through raw input (hooks_input.cpp).
void install_input_hook();
void set_game_window(HWND hwnd);
void post_key(UINT vk, bool down);
void post_activate();
void post_mouse(USHORT ri_button_flags, LONG dx, LONG dy);
void set_fake_cursor(int x, int y);  // window client coordinates
bool restored_client_size(HWND hwnd, LONG* w, LONG* h);  // false unless hwnd is the minimized game window

}  // namespace k7
