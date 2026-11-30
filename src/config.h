#ifndef CONFIG_H
#define CONFIG_H

/*
 * Global variables go here.
 */
// int nesting_level_ = 0;

/*
 * Extra credit: what would happen if you set kNear to 1e-5? How to solve it?
 */
const float kNear = 0.1f;
const float kFar = 1000.0f;
const float kFov = 45.0f;

// Floor info.
constexpr float kTileLen = 5.0f;

// Player body, in Minecraft proportions: 1.8 blocks tall, eyes at 1.62, 0.6 wide.
constexpr float kPlayerHeight = 1.8f * kTileLen;
constexpr float kPlayerEyeHeight = 1.62f * kTileLen;
constexpr float kPlayerWidth = 0.6f * kTileLen;
constexpr float kMoveSpeed = 15.0f;
// Minecraft vertical physics. Minecraft runs at 20 ticks/s with v = (v - 0.08) * 0.98
// blocks/tick and a 0.42 blocks/tick jump. These continuous values are fitted to it:
// 1.252-block jump apex at 0.30 s, 0.61 s airtime, 10-block fall in 0.9 s, and a
// 78.4 blocks/s terminal speed. Velocity follows dv/dt = -kGravity - kAirDrag * v.
constexpr float kGravity = 26.8912f * kTileLen;
constexpr float kAirDrag = 0.343f;
constexpr float kJumpSpeed = 8.495292f * kTileLen;
constexpr double kSkyHalfCycleSeconds = 60.0;
const float kFloorEps = 0.5 * (0.025 + 0.0175);
const float kFloorXMin = -100.0f;
const float kFloorXMax = 100.0f;
const float kFloorZMin = -100.0f;
const float kFloorZMax = 100.0f;
const float kFloorY = -0.75617 - kFloorEps;

const float kScrollSpeed = 64.0f;

#endif
