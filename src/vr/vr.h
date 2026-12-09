#pragma once
// The VR view: where each eye is and how it projects, from OpenVR or a simulated headset.
//
// k7vr.ini [vr]:
//   mode = auto | openvr | off | sim
//                               (default auto: OpenVR, starting SteamVR if needed, when a headset
//                               is connected, else flat; holding Shift while the game starts
//                               forces off, and so does OpenVR failing to start)
//   unit_m = 0.25               metres per game unit (world scale)
//   ipd_m = 0.064               simulated eye separation (OpenVR uses the headset's)
//   sim_fov = 100               simulated vertical FOV, degrees
//   fov_inflate = 150           FOV the game culls with while stereo is on (0 = off)
//   eye_res = auto              size of the game's 4:3 render targets while stereo is on:
//                               auto (OpenVR: the headset's recommended size x eye_scale;
//                               sim: unchanged), WxH, or game (unchanged)
//   eye_scale = 1.0             multiplier on the recommended size for eye_res=auto
//   destripe = 1                blend the game's alternating 1-pixel columns in the eye and screen images
//   hand_pitch = 0              degrees the aim direction is tilted up from the controller's -z axis
//   hand_offset = 0,0,0         grip point in the controller's frame, metres
//   hand_at = grip              the hand at the controller model's hand grip, or tip (its laser tip)
//   rumble = 1                  strength of the game's rumble on the controllers, 0..1 (0 = off)
#include <d3d11.h>

#include "headmath.h"

struct _XINPUT_GAMEPAD;

namespace k7::vr {

// The VR controllers as an XInput pad for the game's player 1 (input.cpp); false when no
// controller is connected (OpenVR mode only).
bool pad_state(_XINPUT_GAMEPAD* out);

// The game's rumble for player 1 (its XInputSetState): left = the strong motor, right = the weak
// one, 0..65535. Felt on the left and right controllers ([vr] rumble scales it, 0 = off).
void set_rumble(unsigned short left, unsigned short right);

// Matches the K7Stereo constant buffer the vertex shader patch declares (slot b12).
struct EyeConsts {
    float head[12];   // 3x4: game camera eye space -> this eye's space, game units
    float px[4];      // clip x row (used when flags[0] != 0)
    float py[4];      // clip y row
    float flags[4];   // [0] = replace the game's x/y projection rows for perspective draws
                      // [1] = texture generation from eye-space positions uses `ref`
    float ref[12];    // 3x4: game camera eye space -> a reference camera's (aim mode; game units)
};

enum class Mode { Off, Sim, OpenVR };

void init(ID3D11Device* device, ID3D11DeviceContext* context);
Mode mode();
bool stereo();  // drawing two eyes (Sim or OpenVR)

// Called once per frame before the game draws: waits for poses (OpenVR) and fills both eyes.
// game_xy_ratio = the game projection's y scale / x scale (its aspect), for sim and flat modes.
void begin_frame(float game_xy_ratio, EyeConsts eyes[2]);

// The game camera's own view: identity head and the game's intended projection (undoing FOV
// inflation). Used for the game-view pass that feeds the game's frame copies (CPU readbacks and
// screen effects).
void game_view(float game_xy_ratio, EyeConsts* out);

// Called once per frame after the game drew it. 3D frames: both eye images plus the HUD
// (transparent, on a world-locked panel). 2D frames (menus, FMVs, loading): eyes null (black)
// and `screen` is the game's mono image, shown on a larger opaque virtual screen.
void present(ID3D11Texture2D* left, ID3D11Texture2D* right, ID3D11Texture2D* hud, ID3D11Texture2D* screen);

// What present() sent this frame (0 left, 1 right, 2 screen; sim mode prepares them too), or null.
ID3D11Texture2D* submitted(int which);

// Diagnostics: the panels' own copies of what they show this frame (0 HUD, 1 screen; null when
// that panel is hidden; sim mode makes them too), and switching panels off live
// (`panels HUD SCREEN`, 1/0 each).
ID3D11Texture2D* panel_texture(int which);
void set_panels(bool hud, bool screen);
// How many textures the hand-off has made so far (a picture that changes shape every frame
// makes one per frame: `expect` checks this).
unsigned textures_made();

// The size the game's 4:3 render targets should be created at, or false to leave them alone.
bool eye_resolution(unsigned* width, unsigned* height);

// Aspect (width/height) of the picture inside HUD and screen textures, for the panels.
void set_content_aspect(float aspect);

// Aim mode (M4). The right controller's pose relative to the seated reference (metres, the
// anchor's frame), with [vr] hand_pitch / hand_offset applied; false when it isn't tracked.
// Sim mode: a scripted hand (set_sim_hand).
bool hand_pose(Pose* out);
void set_sim_hand(float yaw_deg, float pitch_deg);
void set_hand_pitch(float degrees);  // [vr] hand_pitch, also live (`handpitch D`)
// Rebuilds this frame's head transforms for a game camera at `cam_in_anchor` (metres; rotation
// and offset from the anchor), so the world stays put while the game camera turns.
void relock(const Pose& cam_in_anchor, EyeConsts eyes[2]);
float unit();

// The game camera's real FOV for a while (laser-pointer screens: the game projects the dot with
// its camera, and its hit test reads the frame, so both must use the FOV it really shows).
void suspend_inflation(bool suspend);

void recenter();
void set_mode(Mode m);  // Off <-> Sim from the command file; OpenVR only from the ini
void set_sim_view(float yaw_deg, float pitch_deg);
void set_ipd(float metres);
void set_unit(float metres_per_unit);

}  // namespace k7::vr
