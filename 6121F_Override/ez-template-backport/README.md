# EZ-Template 3.2.2 with odom and boomerang fixes backported

Three files in this project are no longer stock EZ-Template 3.2.2:

- `firmware/EZ-Template.a`
- `include/EZ-Template/PID.hpp`
- `include/EZ-Template/drive/drive.hpp`

They are EZ-Template v3.2.2 plus the thirteen patches in `patches/`. All but 0013 come from EZ-Template's `dev` branch (the 4.0 betas), which has no 3.x release. The public API is unchanged, so no robot code had to change.

The library and the two headers must stay in step: `Drive` has different private members now, so mixing a stock header with the patched library (or the other way round) will misbehave without a compile error.

## What the patches fix

| Patch | Upstream commit | What it fixes |
|---|---|---|
| 0001 | `97197b3` | Slew setup for odom paths read one element past the end of the path, and the first segment used the previous motion's sensor start values. |
| 0002 | `7c2c6b8` | PID state (derivative, integral) carried over from the previous motion into the first pass of the next one, which gave the motors a one-pass kick at the start of drive, turn, swing and odom motions. `interfered` was never set back to false. |
| 0003 | `8f7b0a7` | Path smoothing wrote past fixed 500-point arrays on long paths. |
| 0004 | `c2c68d8`, `6d8cd9c`, `f719547` | After a boomerang, the stored heading was the bearing to the last carrot point, not the angle asked for, so the next `pid_drive_set()` or relative `pid_odom_set()` used the wrong heading. Also picks boomerang or normal angular constants from the motion itself, not from the previous motion. |
| 0005 | `aaa81e0` | An odom move or turn-to-point aimed at the robot's own position (within 0.1 in) faced the robot backwards. |
| 0006 | `6382e1a` | Odom moves could spin when the bearing to the point crossed 180 degrees from the starting heading. |
| 0007 | `18ab571` | The drive D term in odom motions was computed from the robot's position relative to the field origin, so the same motion behaved differently in different places and could start by driving the wrong way. Hand-ported: upstream's version depends on code 3.2.2 does not have. |
| 0008 | `8200b08` | Path smoothing moved the lead-out point after a mid-path boomerang target. Upstream has this on a branch, not yet merged (issue #619). |
| 0009 | `ee10529` (part) | Setting a heading other than 0 or 180 degrees (`odom_xyt_set()`, `odom_theta_set()`, `drive_angle_set()`) made the tracked position jump on the next pass, by up to twice the tracking wheel's offset. Only the sign fix is taken; see below. |
| 0010 | `3ce02a1` | Setting a heading ignored the IMU scaler (`drive_imu_scaler_set()`), but reading it back didn't: `odom_theta_set(270_deg)` with a scaler of 0.993 read back as 268.1. Headings of 0, and a scaler of 1, were not affected. Hand-ported: 3.2.2 has one scaler, upstream has one for each IMU. |
| 0011 | `6ad3b59`, `190734b` | `odom_theta_get()` kept the old heading for one pass after a heading was set, so an odom motion started right after `odom_xyt_set()` or `odom_theta_set()` kicked the motors for one pass if the robot wasn't already at that heading. |
| 0012 | `8cf40f0` | `pid_wait_until(angle)` looked for the angle the short way around, so on a cw, ccw or longest turn close to 180 degrees or more it could miss it and wait for the whole turn. |
| 0013 | none, written here | `pid_wait()` never returned if the robot got stuck partway through a `pid_odom_set()` path while its heading was right. It now also ends, and sets `interfered`, once the robot has stayed within half an inch and 2 degrees for twice the odom velocity exit time (1.5 seconds with this project's exit conditions). |

Patches 0001 to 0009 carry the full upstream commit message and a note on anything changed to fit 3.2.2. Patches 0010 to 0012 describe the change in their own words.

## What they do not fix

- **Boomerang stopping short (upstream issue #448, still open).** Until the robot is within half the look-ahead distance of the target, the drive error in a boomerang is measured to the carrot point, not the target, so `odom_boomerang_dlead_set()` scales how hard the robot pushes on the approach. A high dlead can leave too little push to get there, and the wait then ends on its velocity timeout with the robot short of the target. The boomerang controller is the same code in 3.2.2, this backport and 4.0.0-beta.6.
- **Heading after a boomerang that stopped short.** Patch 0004 sets the heading for the next motion when the wait returns. If the robot is still more than half the look-ahead distance from the target at that point, the boomerang keeps running until the next motion is set and can put the bearing to the carrot back, as stock 3.2.2 does.
- **Position jump when odom is switched back on.** After `odom_enable(false)` then `odom_enable(true)`, 3.2.2 adds everything the sensors counted in between to the position. Upstream fixes this in the rest of `ee10529`, which also changes what happens right after `drive_sensor_reset()` at the start of every autonomous run. That part has not been tried on a robot with 3.2.2, so it is left out.
- **`pid_wait()` on a multi-point path keeping an early angle exit (upstream `bf9d7e5`).** The wait can end before the robot faces its final heading. Upstream's fix was tried and left out. In simulation, on 400 clear paths it changed one wait by 10 ms. On 400 paths where the robot was blocked for a moment, 46 ended more than an inch further from the target and 29 ended closer. On 400 where it was blocked for good, waits that never returned went from 119 to 45. Patch 0013 takes those to 0 and leaves the other 800 unchanged.
- **`pid_wait_quick_chain()` after a turn to a point (upstream `3b19625`).** 3.2.2 prints "Not in a supported drive mode!" and returns at once, so the turn is skipped. Use `pid_wait()` or `pid_wait_quick()` after a turn to a point instead.
- **Smoothing pulling a fwd/rev reversal waypoint inward (upstream issue #621).** Open upstream with no fix yet.

## After installing

Patch 0007 changes the D term for every odom motion, so check the odom drive constants (`pid_drive_constants_set` kD) and the boomerang constants on the robot before trusting old routes.

Patch 0002 removes a one-pass kick from the start of every motion, plain `pid_drive_set()`, `pid_turn_set()` and `pid_swing_set()` included. Nothing else about those motions changes, but a route tuned on the stock library can start a motion slightly differently. In simulation the one case where this showed was a turn of only a few degrees: the kick sometimes pushed the robot over static friction, and without it the turn ended about 3 degrees short. If small turns stop short on the robot, that is turn kP being too low for them, not the library.

Patch 0009 changes where odom thinks the robot is after a heading other than 0 or 180 degrees is set. Routes that set such a heading and were tuned around the jump need their coordinates checked.

Patch 0010 changes nothing until `drive_imu_scaler_set()` is called. "IMU scale test" in the auton selector measures the number for it, turning both ways so a drifting IMU isn't mistaken for a wrong scale.

Patches 0011 to 0013 were run against the real autons in a drive simulator: with nothing in the way, every wait returned at the same time as before.

## Rebuilding

```
bash ez-template-backport/build.sh
```

It clones EZ-Template v3.2.2, applies the patches, builds the library with the PROS toolchain and copies the three files into the project.

The committed `EZ-Template.a` was built with arm-none-eabi-gcc 13.2.1. The stock 3.2.2 library was built with Arm GNU Toolchain 13.3.Rel1. Rebuild with the script if you want it built by your own PROS toolchain. A rebuild has the same code but is not byte-for-byte the same file, because the debug information records the folder it was built in, so git shows `EZ-Template.a` as modified after every run.

`project.pros` still lists EZ-Template 3.2.2. Re-applying or upgrading the EZ-Template template with the PROS CLI overwrites these three files with stock ones. To go back to stock on purpose, revert the commit that added this folder.
