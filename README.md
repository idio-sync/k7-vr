# killer7-vr

![Dan Smith walks down a hallway, raises his revolver in first person and shoots a Heaven Smile's weak point](media/demo.gif)

A VR mod for Killer7 on PC (Steam), played through SteamVR. The world is in stereo 3D and you
can look around it, your character's own gun follows your right controller when you aim, and
menus appear on a large virtual screen.

**Early and experimental:** it has been tested through the opening of the first chapter (Target
00, Angel).

## Install

1. Download the zip from [Releases](https://github.com/idio-sync/k7-vr/releases).
2. Extract it into the game folder, next to `Killer7Win.exe` (in Steam: right-click Killer7 >
   Manage > Browse local files).
3. Start the game with your headset connected. Sit facing forward; hold both stick clicks for a
   second to recentre.

To play flat, hold Shift while the game starts. To uninstall, delete `XINPUT1_3.dll`,
`openvr_api.dll` and the `k7vr` folder. It can't be combined with other mods that use
`XINPUT1_3.dll`.

## Controls

| | right hand | left hand |
|---|---|---|
| trigger | fire | walk (hold) |
| grip | aim (hold), then point the controller | scan |
| A / X | accept | map |
| B / Y | back / turn around | special |
| stick click | reload | menu / skip |

## Settings

`k7vr\k7vr.ini` in the game folder (created on the first start). The ones you're most likely to
want:

| setting | default | what it does |
|---|---|---|
| `mode` | auto | `off` always plays flat |
| `eye_scale` | 1.0 | lower it (e.g. 0.8) if the game stutters |
| `unit_m` | 0.25 | the size of the world |
| `aim_laser` | 0 | 1 draws a laser from the gun while aiming |
| `rumble` | 1 | controller rumble strength, 0 to 1 |

## Known issues

- Only the start of the first chapter has been checked.
- The game's scenes are built for fixed cameras, so looking far to the side or behind you shows
  black.
- Harman's TV can appear as a flat picture with the 3D scene around it.

## Problems and development

If something goes wrong, send `k7vr\k7vr.log` from right after it happened (the next start
replaces it). Building, the test harness and every setting are in
[docs/development.md](docs/development.md).
