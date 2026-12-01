#include <gtest/gtest.h>

#include "debug_overlay_data.h"

#include <cmath>
#include <limits>
#include <string>

namespace {

DebugReadout makeHealthyReadout()
{
    DebugReadout r;
    r.frame.fb_width = 1600;
    r.frame.fb_height = 1200;
    r.frame.frame_count = 120;
    r.frame.frame_ms = 16.5;
    r.frame.avg_frame_ms = 16.7;
    r.frame.max_frame_ms = 20.1;
    r.frame.fps = 60.0;
    r.camera.eye = glm::vec3(50.0f, 65.0f, 50.0f);
    r.camera.displacement = glm::dvec3(1.5, 0.0, -2.5);
    r.camera.look = glm::vec3(0.0f, 0.0f, -1.0f);
    r.camera.yaw = 370.0f;
    r.camera.pitch = -12.5f;
    r.camera.first_person = true;
    r.physics.grounded = true;
    r.physics.ground_y = 55.0f;
    r.physics.vertical_speed = 0.0f;
    r.input.last_key = "W";
    r.scene.draw_floor = true;
    r.scene.terrain_triangles = 12000;
    r.scene.terrain_ebo_capacity = 14000;
    r.scene.cloud_triangles = 2800;
    r.scene.satellite_triangles = 12;
    r.scene.sun_active = true;
    r.scene.sky_progress = 0.42f;
    r.scene.sky_time = 0.42f;
    return r;
}

} // namespace

TEST(DebugCliOptionsTest, ParsesAllFlagsAndHandlesEdgeCases)
{
    const char* default_argv[] = {"memecraft"};
    const auto defaults = parseDebugCliOptions(1, default_argv);
    EXPECT_TRUE(defaults.debug_overlay);
    EXPECT_TRUE(defaults.debug_log);
    EXPECT_FALSE(defaults.show_help);
    EXPECT_FALSE(defaults.free_cursor);
    const char* free_cursor_argv[] = {"memecraft", "--free-cursor"};
    EXPECT_TRUE(parseDebugCliOptions(2, free_cursor_argv).free_cursor);
    EXPECT_EQ(defaults.screenshot_dir, ".");

    const char* quiet_argv[] = {"memecraft", "--no-debug-overlay", "--no-debug-log"};
    const auto quiet = parseDebugCliOptions(3, quiet_argv);
    EXPECT_FALSE(quiet.debug_overlay);
    EXPECT_FALSE(quiet.debug_log);

    const char* full_argv[] = {
        "memecraft", "--debug-overlay", "--debug-log", "--screenshot-dir",
        "/tmp/shots", // NOSONAR - string-only test fixture; no filesystem I/O
        "--unknown"
    };
    const auto parsed = parseDebugCliOptions(6, full_argv);
    EXPECT_TRUE(parsed.debug_overlay);
    EXPECT_TRUE(parsed.debug_log);
    EXPECT_FALSE(parsed.show_help);
    EXPECT_EQ(parsed.screenshot_dir, "/tmp/shots"); // NOSONAR - string-only test fixture; no filesystem I/O

    const char* help_long[] = {"memecraft", "--help"};
    EXPECT_TRUE(parseDebugCliOptions(2, help_long).show_help);

    const char* help_short[] = {"memecraft", "-h"};
    EXPECT_TRUE(parseDebugCliOptions(2, help_short).show_help);

    const char* dangling_dir[] = {"memecraft", "--screenshot-dir"};
    EXPECT_EQ(parseDebugCliOptions(2, dangling_dir).screenshot_dir, ".");
}

TEST(DebugHelpersTest, TelemetryCadenceAndScreenshotPath)
{
    EXPECT_FALSE(shouldLogDebugTelemetry(false, 1, true));
    EXPECT_TRUE(shouldLogDebugTelemetry(true, 1, false));
    EXPECT_TRUE(shouldLogDebugTelemetry(true, 60, false));
    EXPECT_TRUE(shouldLogDebugTelemetry(true, 17, true));
    EXPECT_FALSE(shouldLogDebugTelemetry(true, 17, false));

    EXPECT_EQ(buildScreenshotPath("/tmp/ev", 3), "/tmp/ev/frame_3.jpg"); // NOSONAR - string-only test fixture; no filesystem I/O

    const std::string long_dir(600, 'a');
    EXPECT_EQ(buildScreenshotPath(long_dir, 42), long_dir + "/frame_42.jpg");
}

TEST(JumpTrackerTest, TracksTakeoffPeakLandingAndCounter)
{
    JumpTracker tracker;
    EXPECT_EQ(tracker.readout().state, JumpReadout::State::None);
    EXPECT_EQ(tracker.readout().count, 0u);

    // Updating while idle is a no-op.
    tracker.update(true, false, false, 62.5f);
    EXPECT_EQ(tracker.readout().state, JumpReadout::State::None);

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
    EXPECT_DOUBLE_EQ(timing.lastFrameMs(), 10.0);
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

    // Zero window size clamps safely to 1.
    FrameTimingTracker clamped(0);
    clamped.recordFrame(20.0);
    clamped.recordFrame(10.0);
    EXPECT_DOUBLE_EQ(clamped.maxFrameMs(), 10.0);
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

    // Floor disabled suppresses terrain-related warnings; frame 1 suppresses stall.
    DebugReadout startup = makeHealthyReadout();
    startup.scene.draw_floor = false;
    startup.scene.terrain_triangles = 0;
    startup.scene.terrain_ebo_capacity = 0;
    startup.frame.frame_count = 1;
    startup.frame.frame_ms = 250.0;
    EXPECT_TRUE(evaluateDebugWarnings(startup).empty());

    DebugReadout sky = makeHealthyReadout();
    sky.scene.terrain_triangles = 0;
    EXPECT_TRUE(evaluateDebugWarnings(sky).empty());
}

TEST(DebugWarningsTest, SurfacesAllAnomalyConditions)
{
    DebugReadout r = makeHealthyReadout();
    r.camera.eye.y = std::numeric_limits<float>::quiet_NaN();
    r.scene.gl_error_count = 2;
    r.scene.last_gl_error = 0x0500;
    r.scene.terrain_triangles = 15000;
    r.scene.terrain_ebo_capacity = 14000;
    r.frame.frame_ms = 125.0;

    const auto warnings = evaluateDebugWarnings(r);
    ASSERT_EQ(warnings.size(), 4u);
    EXPECT_EQ(warnings[0], "NAN");
    EXPECT_EQ(warnings[1], "GL_ERR(0X500)");
    EXPECT_EQ(warnings[2], "EBO_OVERFLOW");
    EXPECT_EQ(warnings[3], "STALL");

    DebugReadout zero = makeHealthyReadout();
    zero.scene.terrain_triangles = 0;
    zero.scene.terrain_ebo_capacity = 0;
    const auto zero_warnings = evaluateDebugWarnings(zero);
    ASSERT_EQ(zero_warnings.size(), 1u);
    EXPECT_EQ(zero_warnings[0], "ZERO_TERRAIN");
}

TEST(DebugFormattingTest, FormatsOverlayLinesAndTelemetryWithoutTruncation)
{
    DebugReadout r = makeHealthyReadout();
    r.input.last_move_blocked = true;
    r.input.blocked_move_count = 3;
    r.physics.jump = {JumpReadout::State::Landed, 2, 62.5f, 72.5f, 62.5f};

    const auto lines = formatDebugOverlayLines(r);
    ASSERT_EQ(lines.size(), 14u);
    EXPECT_EQ(lines[1].text, "STATUS: OK");
    EXPECT_NE(lines[11].text.find("BUILD WORLD-MESH-V4"), std::string::npos);
    EXPECT_NE(lines[12].text.find("CLOUDS FRUSTUM"), std::string::npos);
    EXPECT_EQ(lines[1].tone, DebugLineTone::Ok);
    EXPECT_NE(lines[3].text.find("MOVE BLOCKED (#3)"), std::string::npos);
    EXPECT_EQ(lines[3].tone, DebugLineTone::Warning);
    EXPECT_NE(lines[6].text.find("YAW 10.0"), std::string::npos);
    EXPECT_NE(lines[7].text.find("GROUND YES"), std::string::npos);
    EXPECT_NE(lines[8].text.find("JUMP #2 LAND"), std::string::npos);
    EXPECT_NE(lines[9].text.find("TERRAIN 12000/14000 TRI"), std::string::npos);
    EXPECT_NE(lines[10].text.find("SKY SUN 42%"), std::string::npos);

    const std::string telemetry = formatDebugTelemetryLine(r);
    EXPECT_NE(telemetry.find("[DEBUG] frame=120"), std::string::npos);
    EXPECT_NE(telemetry.find("ground=yes"), std::string::npos);
    EXPECT_NE(telemetry.find("jump=#2:land(62.50,72.50,62.50)"), std::string::npos);
    EXPECT_NE(telemetry.find("terrain=12000/14000"), std::string::npos);
    EXPECT_NE(telemetry.find("sky=sun:42%"), std::string::npos);
    EXPECT_NE(telemetry.find("status=OK"), std::string::npos);
}

TEST(DebugFormattingTest, FormatsOrbitModeMoonAirborneAndFallbackValues)
{
    DebugReadout r = makeHealthyReadout();
    r.frame.avg_frame_ms = 0.0;
    r.frame.max_frame_ms = 0.0;
    r.camera.first_person = false;
    r.camera.yaw = std::numeric_limits<float>::quiet_NaN();
    r.input.last_key = nullptr;
    r.scene.sun_active = false;
    r.scene.sky_progress = 0.75f;
    r.scene.sky_time = 1.75f;
    r.physics.jump = {JumpReadout::State::Airborne, 1, 60.0f, 70.0f, 0.0f};
    r.scene.terrain_triangles = 16000;

    const auto lines = formatDebugOverlayLines(r);
    EXPECT_EQ(lines[1].text, "WARN: NAN EBO_OVERFLOW");
    EXPECT_EQ(lines[1].tone, DebugLineTone::Warning);
    EXPECT_NE(lines[3].text.find("MODE ORBIT  KEY -"), std::string::npos);
    EXPECT_NE(lines[7].text.find("GROUND -"), std::string::npos);
    EXPECT_NE(lines[8].text.find("JUMP #1 AIR"), std::string::npos);
    EXPECT_NE(lines[10].text.find("SKY MOON 75%"), std::string::npos);

    const std::string telemetry = formatDebugTelemetryLine(r);
    EXPECT_NE(telemetry.find("mode=ORBIT"), std::string::npos);
    EXPECT_NE(telemetry.find("ground=-"), std::string::npos);
    EXPECT_NE(telemetry.find("jump=#1:air(60.00,70.00,-)"), std::string::npos);
    EXPECT_NE(telemetry.find("sky=moon:75%"), std::string::npos);
    EXPECT_NE(telemetry.find("status=WARN:NAN,EBO_OVERFLOW"), std::string::npos);

    // Also cover first_person + grounded == false, empty key string, near-zero yaw, and Jump::None.
    DebugReadout air = makeHealthyReadout();
    air.camera.yaw = -0.00001f;
    air.physics.grounded = false;
    air.input.last_key = "";
    air.physics.jump = {};
    const auto air_lines = formatDebugOverlayLines(air);
    EXPECT_NE(air_lines[3].text.find("KEY -"), std::string::npos);
    EXPECT_NE(air_lines[6].text.find("YAW 0.0"), std::string::npos);
    EXPECT_NE(air_lines[7].text.find("GROUND NO"), std::string::npos);
    EXPECT_NE(air_lines[8].text.find("JUMP #0 -"), std::string::npos);

    const std::string air_telemetry = formatDebugTelemetryLine(air);
    EXPECT_NE(air_telemetry.find("ground=no"), std::string::npos);
    EXPECT_NE(air_telemetry.find("jump=#0:none"), std::string::npos);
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

    // Out-of-range rows and unsupported characters return 0.
    EXPECT_EQ(debugGlyphRow('A', -1), 0);
    EXPECT_EQ(debugGlyphRow('A', 7), 0);
    EXPECT_EQ(debugGlyphRow('@', 3), 0);

    // Digits and supported punctuation render non-empty bitmaps.
    const std::string symbols = "0123456789.,:-+/%#()[]|_=!?";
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

TEST(DebugGeometryTest, BuildsValidNdcTrianglesAndHandlesSmallAndZeroViewports)
{
    const auto lines = formatDebugOverlayLines(makeHealthyReadout());
    EXPECT_TRUE(buildDebugOverlayVertices(0, 600, lines).empty());
    EXPECT_TRUE(buildDebugOverlayVertices(800, 0, lines).empty());
    EXPECT_TRUE(buildDebugOverlayVertices(800, 600, {}).empty());

    for (const auto dims : std::vector<std::pair<int, int>>{{1600, 1200}, {120, 80}}) {
        const auto vertices = buildDebugOverlayVertices(dims.first, dims.second, lines);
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
}

TEST(DebugFormattingTest, CompactOverlayKeepsWarningsAndInputVisible) {
    auto readout = makeHealthyReadout();
    readout.input.last_move_blocked = true;
    readout.input.last_key = "W";
    readout.scene.gl_error_count = 1;
    const auto lines = formatDebugOverlayLines(readout, true);
    ASSERT_EQ(lines.size(), 4u);
    EXPECT_NE(lines[0].text.find("F4 DETAILS"), std::string::npos);
    EXPECT_NE(lines[1].text.find("WARN:"), std::string::npos);
    EXPECT_NE(lines[2].text.find("MODE FPS"), std::string::npos);
    EXPECT_NE(lines[2].text.find("BLOCKED"), std::string::npos);
    EXPECT_EQ(lines[2].tone, DebugLineTone::Warning);
}
