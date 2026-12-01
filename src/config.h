#ifndef CONFIG_H
#define CONFIG_H

constexpr float kNear = 0.1f;
constexpr float kFar = 1000.0f;
constexpr float kFov = 45.0f;

constexpr float kTileLen = 5.0f;

// Player body, in Memecraft proportions: 1.8 blocks tall, eyes at 1.62, 0.6 wide.
constexpr float kPlayerHeight = 1.8f * kTileLen;
constexpr float kPlayerEyeHeight = 1.62f * kTileLen;
constexpr float kPlayerWidth = 0.6f * kTileLen;
constexpr float kMoveSpeed = 15.0f;
// Continuous vertical physics fitted to Memecraft's 20 Hz tick model (dv/dt = -kGravity - kAirDrag * v).
constexpr float kGravity = 26.8912f * kTileLen;
constexpr float kAirDrag = 0.343f;
constexpr float kJumpSpeed = 8.495292f * kTileLen;
constexpr double kSkyHalfCycleSeconds = 60.0;

#endif
