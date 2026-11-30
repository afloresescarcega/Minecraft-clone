#include <gtest/gtest.h>

#include "debug_overlay_data.h"

#include <cmath>
#include <limits>
#include <string>

namespace {

DebugReadout makeHealthyReadout()
{
    DebugReadout r;
    r.fb_width = 1600;
    r.fb_height = 1200;
    r.frame_count = 120;
    r.frame_ms = 16.5;
    r.avg_frame_ms = 16.7;
    r.max_frame_ms = 20.1;
    r.fps = 60.0;
    r.eye = glm::vec3(50.0f, 65.0f, 50.0f);
    r.displacement = glm::dvec3(1.5, 0.0, -2.5);
    r.look = glm::vec3(0.0f, 0.0f, -1.0f);
    r.yaw = 370.0f;
    r.pitch = -12.5f;
    r.first_person = true;
    r.grounded = true;
    r.ground_y = 55.0f;
    r.vertical_speed = 0.0f;
    r.last_key = "W";
    r.draw_floor = true;
    r.terrain_triangles = 12000;
    r.terrain_ebo_capacity = 14000;
    r.cloud_triangles = 2800;
    r.satellite_triangles = 12;
    r.sun_active = true;
    r.sky_progress = 0.42f;
    r.sky_time = 0.42f;
    return r;
}

} // namespace

TEST(JumpTrackerTest, TracksTakeoffPeakLandingAndCounter)
{
    JumpTracker tracker;
    EXPECT_EQ(tracker.readout().state, JumpReadout::State::None);
    EXPECT_EQ(tracker.readout().count, 0u);

    tracker.onTakeoff(62.5f);
    tracker.update(true, true, false, 72.5f);
    EXPECT_EQ(tracker.readout().state, JumpReadout::State::Airborne);
    EXPECT_EQ(tracker.readout().count, 1u);
    EXPECT_FLOAT_EQ(tracker.readout().takeoff, 62.5f);
    EXPECT_FLOAT_EQ(tracker.readout().peak, 72.5f);

    tracker.update(true, false, true, 70.0f);
    EXPECT_EQ(tracker.readout().state, JumpReadout::State::Airborne);
    EXPECT_FLOAT_EQ(tracker.readout().peak, 72.5f);

    tracker.update(true, false, false, 62.5f);
    EXPECT_EQ(tracker.readout().state, JumpReadout::State::Landed);
    EXPECT_FLOAT_EQ(tracker.readout().landing, 62.5f);

    // Second jump increments count so identical heights remain distinguishable.
    tracker.onTakeoff(62.5f);
    tracker.update(true, true, false, 72.5f);
    EXPECT_EQ(tracker.readout().count, 2u);
    EXPECT_EQ(tracker.readout().state, JumpReadout::State::Airborne);
}

TEST(JumpTrackerTest, ResetsAirborneJumpWhenLeavingFirstPerson)
{
    JumpTracker tracker;
    tracker.onTakeoff(62.5f);
    tracker.update(false, false, true, 72.5f);
    EXPECT_EQ(tracker.readout().state, JumpReadout::State::None);
}

TEST(FrameTimingTrackerTest, ComputesEmaFpsAndRollingMax)
{
    FrameTimingTracker timing(3);
    EXPECT_EQ(timing.frameCount(), 0u);
    EXPECT_DOUBLE_EQ(timing.fps(), 0.0);

    timing.recordFrame(10.0);
    EXPECT_EQ(timing.frameCount(), 1u);
    EXPECT_DOUBLE_EQ(timing.avgFrameMs(), 10.0);
    EXPECT_DOUBLE_EQ(timing.maxFrameMs(), 10.0);
    EXPECT_NEAR(timing.fps(), 100.0, 1e-6);

    timing.recordFrame(50.0);
    EXPECT_DOUBLE_EQ(timing.maxFrameMs(), 50.0);

    timing.recordFrame(10.0);
    timing.recordFrame(10.0);
    timing.recordFrame(10.0);
    // 50.0 spike rotated out of the 3-frame window.
    EXPECT_DOUBLE_EQ(timing.maxFrameMs(), 10.0);
    EXPECT_GT(timing.fps(), 50.0);
}

TEST(FrameTimingTrackerTest, IgnoresNonFiniteOrNegativeSamplesForStats)
{
    FrameTimingTracker timing(5);
    timing.recordFrame(16.0);
    timing.recordFrame(std::numeric_limits<double>::quiet_NaN());
    timing.recordFrame(-5.0);
    EXPECT_EQ(timing.frameCount(), 3u);
    EXPECT_DOUBLE_EQ(timing.avgFrameMs(), 16.0);
}

TEST(DebugWarningsTest, HealthyReadoutProducesNoWarnings)
{
    const auto warnings = evaluateDebugWarnings(makeHealthyReadout());
    EXPECT_TRUE(warnings.empty());
}

TEST(DebugWarningsTest, SurfacesAllAnomalyConditions)
{
    DebugReadout r = makeHealthyReadout();
    r.eye.y = std::numeric_limits<float>::quiet_NaN();
    r.gl_error_count = 2;
    r.last_gl_error = 0x0500;
    r.terrain_triangles = 15000;
    r.terrain_ebo_capacity = 14000;
    r.frame_ms = 125.0;

    const auto warnings = evaluateDebugWarnings(r);
    ASSERT_EQ(warnings.size(), 4u);
    EXPECT_EQ(warnings[0], "NAN");
    EXPECT_EQ(warnings[1], "GL_ERR(0X500)");
    EXPECT_EQ(warnings[2], "EBO_OVERFLOW");
    EXPECT_EQ(warnings[3], "STALL");

    DebugReadout zero = makeHealthyReadout();
    zero.terrain_triangles = 0;
    const auto zero_warnings = evaluateDebugWarnings(zero);
    ASSERT_EQ(zero_warnings.size(), 1u);
    EXPECT_EQ(zero_warnings[0], "ZERO_TERRAIN");
}

TEST(DebugFormattingTest, FormatsOverlayLinesAndTelemetryWithoutTruncation)
{
    DebugReadout r = makeHealthyReadout();
    r.last_move_blocked = true;
    r.blocked_move_count = 3;
    r.jump = {JumpReadout::State::Landed, 2, 62.5f, 72.5f, 62.5f};

    const auto lines = formatDebugOverlayLines(r);
    ASSERT_EQ(lines.size(), 11u);
    EXPECT_EQ(lines[1].text, "STATUS: OK");
    EXPECT_EQ(lines[1].tone, DebugLineTone::Ok);
    EXPECT_NE(lines[3].text.find("MOVE BLOCKED (#3)"), std::string::npos);
    EXPECT_EQ(lines[3].tone, DebugLineTone::Warning);
    EXPECT_NE(lines[6].text.find("YAW 10.0"), std::string::npos);
    EXPECT_NE(lines[8].text.find("JUMP #2 LAND"), std::string::npos);
    EXPECT_NE(lines[9].text.find("TERRAIN 12000/14000 TRI"), std::string::npos);
    EXPECT_NE(lines[10].text.find("SKY SUN 42%"), std::string::npos);

    const std::string telemetry = formatDebugTelemetryLine(r);
    EXPECT_NE(telemetry.find("[DEBUG] frame=120"), std::string::npos);
    EXPECT_NE(telemetry.find("terrain=12000/14000"), std::string::npos);
    EXPECT_NE(telemetry.find("sky=sun:42%"), std::string::npos);
    EXPECT_NE(telemetry.find("status=OK"), std::string::npos);
}

TEST(DebugFormattingTest, FormatsOrbitModeMoonAndAirborneJump)
{
    DebugReadout r = makeHealthyReadout();
    r.first_person = false;
    r.sun_active = false;
    r.sky_progress = 0.75f;
    r.sky_time = 1.75f;
    r.jump = {JumpReadout::State::Airborne, 1, 60.0f, 70.0f, 0.0f};
    r.terrain_triangles = 16000;

    const auto lines = formatDebugOverlayLines(r);
    EXPECT_EQ(lines[1].text, "WARN: EBO_OVERFLOW");
    EXPECT_EQ(lines[1].tone, DebugLineTone::Warning);
    EXPECT_NE(lines[3].text.find("MODE ORBIT"), std::string::npos);
    EXPECT_NE(lines[7].text.find("GROUND -"), std::string::npos);
    EXPECT_NE(lines[8].text.find("JUMP #1 AIR"), std::string::npos);
    EXPECT_NE(lines[10].text.find("SKY MOON 75%"), std::string::npos);
}

TEST(DebugGlyphTest, LowercaseFoldsAndPunctuationRenders)
{
    // Lowercase letters must match uppercase so "nan"/"inf" are never invisible.
    for (int row = 0; row < 7; ++row) {
        EXPECT_EQ(debugGlyphRow('n', row), debugGlyphRow('N', row));
        EXPECT_EQ(debugGlyphRow('a', row), debugGlyphRow('A', row));
        EXPECT_EQ(debugGlyphRow('f', row), debugGlyphRow('F', row));
    }

    // Diagonal slash '/' should run from top-right (bit 0) to bottom-left (bit 4).
    EXPECT_EQ(debugGlyphRow('/', 0), 1);
    EXPECT_EQ(debugGlyphRow('/', 3), 4);
    EXPECT_EQ(debugGlyphRow('/', 6), 16);

    // Out-of-range rows return 0.
    EXPECT_EQ(debugGlyphRow('A', -1), 0);
    EXPECT_EQ(debugGlyphRow('A', 7), 0);

    // Supported punctuation renders non-empty bitmaps.
    const std::string symbols = ".,:-+/%#()[]|_=!?";
    for (char ch : symbols) {
        int lit_rows = 0;
        for (int row = 0; row < 7; ++row) {
            if (debugGlyphRow(ch, row) != 0) {
                ++lit_rows;
            }
        }
        EXPECT_GT(lit_rows, 0) << "Empty glyph for symbol: " << ch;
    }
}

TEST(DebugGeometryTest, BuildsValidNdcTrianglesAndHandlesZeroViewport)
{
    const auto lines = formatDebugOverlayLines(makeHealthyReadout());
    EXPECT_TRUE(buildDebugOverlayVertices(0, 600, lines).empty());
    EXPECT_TRUE(buildDebugOverlayVertices(800, 0, lines).empty());
    EXPECT_TRUE(buildDebugOverlayVertices(800, 600, {}).empty());

    const auto vertices = buildDebugOverlayVertices(1600, 1200, lines);
    ASSERT_FALSE(vertices.empty());
    EXPECT_EQ(vertices.size() % 3, 0u);
    for (const auto& v : vertices) {
        EXPECT_GE(v.x, -1.0f);
        EXPECT_LE(v.x, 1.0f);
        EXPECT_GE(v.y, -1.0f);
        EXPECT_LE(v.y, 1.0f);
        EXPECT_GE(v.z, 0.0f);
        EXPECT_LE(v.z, 4.0f);
    }
}
