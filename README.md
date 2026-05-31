# sim-char-anim-nathan-walk

Character Animation course project. A **closed-library** (compiled `.dll`) sim plugin that drives
**10 joints** of the NathanHuman character with a forward-kinematics walk cycle.
Joint angles only — no forces, no dynamics, no contact physics.

Built on the same contract as the official `sim-char-anim-nathan-idle-breathing` sample.

## The 10 joints

`leftHip, rightHip, leftKnee, rightKnee, leftAnkle, rightAnkle,
leftShoulder, rightShoulder, leftElbow, rightElbow`

All angles are **parent-relative rotations in radians**, computed from sine waves of the
simulation time inside `evaluateWalkCycle()` (`src/SimCharAnimNathanWalkPlugin.cpp`).

## How it plugs in

- `create_plugin` / `get_plugin_signature` (`"ARKHEON_PLUGIN_V1"`) expose the DLL to the engine.
- `initialize()` grabs the `animationModelNathanHuman` prototype and calls
  `registerAnimation("Walk Cycle", evaluateWalkCycle)`.
- Each frame the engine calls `evaluateWalkCycle()` and applies the returned joint overrides.

## Build

1. Open a terminal in the N8RO release root (the folder with `setup.cmd`) and run:
   ```bat
   call setup.cmd
   ```
2. Then build this project the easy way:
   ```bat
   open-solution.cmd
   ```
   (Requires Visual Studio 2022 Insiders, Release | x64. Build the project.)

Output DLL auto-deploys to: `%N8RO_RELEASE_USER_SIM_PLUGINS%` (i.e. `C:\N8RO\userPlugins\sim\`).

## Register & verify the "Walk Cycle" animation

Because `Walk Cycle` is a new animation code, register it on the model profile once:

1. In N8RO open the `AnimationModelNathanHuman` profile (Scenario Editor / schema editor).
2. Under `supportedAnimationList`, add an entry with `animationCode = "Walk Cycle"`
   (loopDefault = true, speedScaleDefault = 1.0, blendSecondsDefault = 0.1).
3. Make sure the civilian entity uses the `componentAnimation` profile that binds this model.
4. Request it: set the active animation to `Walk Cycle` — either set
   `componentAnimation/config/defaultAnimation = "Walk Cycle"`, or call
   `animation.setAnimation(entityId, "Walk Cycle")` from the mission script.

Then: load `GenericCivilianPresence`, **Run**, press **G** (top-right) → **GLB**, and watch Nathan walk.

## Tuning

The gait constants at the top of `evaluateWalkCycle()` (`kHipSwing`, `kKneeBend`, `kArmSwing`, …)
are meant to be tweaked after the first GLB playback. If a limb swings sideways instead of
forward/back, move that joint's value from `xRad` to `yRad`/`zRad` (the rig's axis convention is
only confirmed by watching the viewer).
