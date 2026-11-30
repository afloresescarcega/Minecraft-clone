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

constexpr float kPlayerEyeHeight = 1.75f;
constexpr float kMoveSpeed = 15.0f;
constexpr float kGravity = 30.0f;
constexpr float kJumpSpeed = 24.494897f;
constexpr double kSkyHalfCycleSeconds = 60.0;

// Floor info.
const float kTileLen = 5.0f;
const float kFloorEps = 0.5 * (0.025 + 0.0175);
const float kFloorXMin = -100.0f;
const float kFloorXMax = 100.0f;
const float kFloorZMin = -100.0f;
const float kFloorZMax = 100.0f;
const float kFloorY = -0.75617 - kFloorEps;

const float kScrollSpeed = 64.0f;

#endif
