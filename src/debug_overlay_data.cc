#include "debug_overlay_data.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <utility>

namespace {

constexpr double kStallThresholdMs = 100.0;
constexpr double kEmaAlpha = 0.15;

using GlyphBitmap = std::array<unsigned char, 7>;

constexpr std::array<GlyphBitmap, 26> kLetters = {{
    {{14, 17, 17, 31, 17, 17, 17}}, // A
    {{30, 17, 17, 30, 17, 17, 30}}, // B
    {{14, 17, 16, 16, 16, 17, 14}}, // C
    {{30, 17, 17, 17, 17, 17, 30}}, // D
    {{31, 16, 16, 30, 16, 16, 31}}, // E
    {{31, 16, 16, 30, 16, 16, 16}}, // F
    {{14, 17, 16, 23, 17, 17, 15}}, // G
    {{17, 17, 17, 31, 17, 17, 17}}, // H
    {{14,  4,  4,  4,  4,  4, 14}}, // I
    {{ 7,  2,  2,  2, 18, 18, 12}}, // J
    {{17, 18, 20, 24, 20, 18, 17}}, // K
    {{16, 16, 16, 16, 16, 16, 31}}, // L
    {{17, 27, 21, 21, 17, 17, 17}}, // M
    {{17, 25, 21, 19, 17, 17, 17}}, // N
    {{14, 17, 17, 17, 17, 17, 14}}, // O
    {{30, 17, 17, 30, 16, 16, 16}}, // P
    {{14, 17, 17, 17, 21, 18, 13}}, // Q
    {{30, 17, 17, 30, 20, 18, 17}}, // R
    {{15, 16, 16, 14,  1,  1, 30}}, // S
    {{31,  4,  4,  4,  4,  4,  4}}, // T
    {{17, 17, 17, 17, 17, 17, 14}}, // U
    {{17, 17, 17, 17, 17, 10,  4}}, // V
    {{17, 17, 17, 21, 21, 21, 10}}, // W
    {{17, 17, 10,  4, 10, 17, 17}}, // X
    {{17, 17, 10,  4,  4,  4,  4}}, // Y
    {{31,  1,  2,  4,  8, 16, 31}}, // Z
}};

constexpr std::array<GlyphBitmap, 10> kDigits = {{
    {{14, 17, 19, 21, 25, 17, 14}}, // 0
    {{ 4, 12,  4,  4,  4,  4, 14}}, // 1
    {{14, 17,  1,  2,  4,  8, 31}}, // 2
    {{30,  1,  1, 14,  1,  1, 30}}, // 3
    {{ 2,  6, 10, 18, 31,  2,  2}}, // 4
    {{31, 16, 16, 30,  1,  1, 30}}, // 5
    {{14, 16, 16, 30, 17, 17, 14}}, // 6
    {{31,  1,  2,  4,  8,  8,  8}}, // 7
    {{14, 17, 17, 14, 17, 17, 14}}, // 8
    {{14, 17, 17, 15,  1,  1, 14}}, // 9
}};

constexpr GlyphBitmap kDot     = {{ 0,  0,  0,  0,  0, 12, 12}};
constexpr GlyphBitmap kComma   = {{ 0,  0,  0,  0,  4,  4,  8}};
constexpr GlyphBitmap kColon   = {{ 0,  4,  4,  0,  4,  4,  0}};
constexpr GlyphBitmap kMinus   = {{ 0,  0,  0, 14,  0,  0,  0}};
constexpr GlyphBitmap kPlus    = {{ 0,  4,  4, 31,  4,  4,  0}};
constexpr GlyphBitmap kSlash   = {{ 1,  2,  2,  4,  8,  8, 16}};
constexpr GlyphBitmap kPercent = {{25, 26,  2,  4,  8, 11, 19}};
constexpr GlyphBitmap kHash    = {{10, 10, 31, 10, 31, 10, 10}};
constexpr GlyphBitmap kLParen  = {{ 2,  4,  8,  8,  8,  4,  2}};
constexpr GlyphBitmap kRParen  = {{ 8,  4,  2,  2,  2,  4,  8}};
constexpr GlyphBitmap kLBrack  = {{14,  8,  8,  8,  8,  8, 14}};
constexpr GlyphBitmap kRBrack  = {{14,  2,  2,  2,  2,  2, 14}};
constexpr GlyphBitmap kPipe    = {{ 4,  4,  4,  4,  4,  4,  4}};
constexpr GlyphBitmap kUnder   = {{ 0,  0,  0,  0,  0,  0, 31}};
constexpr GlyphBitmap kEqual   = {{ 0,  0, 31,  0, 31,  0,  0}};
constexpr GlyphBitmap kBang    = {{ 4,  4,  4,  4,  4,  0,  4}};
constexpr GlyphBitmap kQuest   = {{14, 17,  1,  2,  4,  0,  4}};

struct OverlayCanvas {
    float inv_width;
    float inv_height;
    float scale;
};

bool allReadoutValuesFinite(const DebugReadout& readout)
{
    const std::array<double, 14> values = {{
        readout.camera.eye.x,
        readout.camera.eye.y,
        readout.camera.eye.z,
        readout.camera.displacement.x,
        readout.camera.displacement.y,
        readout.camera.displacement.z,
        readout.camera.look.x,
        readout.camera.look.y,
        readout.camera.look.z,
        readout.camera.yaw,
        readout.camera.pitch,
        readout.physics.vertical_speed,
        readout.physics.ground_y,
        readout.frame.frame_ms,
    }};
    return std::all_of(values.begin(), values.end(), [](double v) { return std::isfinite(v); });
}

float wrapYawDegrees(float yaw)
{
    if (!std::isfinite(yaw)) {
        return yaw;
    }
    const float wrapped = std::remainder(yaw, 360.0f);
    return std::fabs(wrapped) < 1e-4f ? 0.0f : wrapped;
}

const char* keyLabelOrDash(const char* last_key)
{
    if (last_key != nullptr && last_key[0] != '\0') {
        return last_key;
    }
    return "-";
}

const char* groundStateLabel(bool first_person, bool grounded, bool uppercase)
{
    if (!first_person) {
        return "-";
    }
    if (grounded) {
        return uppercase ? "YES" : "yes";
    }
    return uppercase ? "NO" : "no";
}

double effectiveAvgMs(const FrameMetrics& frame)
{
    return frame.avg_frame_ms > 0.0 ? frame.avg_frame_ms : frame.frame_ms;
}

double effectiveMaxMs(const FrameMetrics& frame)
{
    return frame.max_frame_ms > 0.0 ? frame.max_frame_ms : frame.frame_ms;
}

std::string joinTokens(const std::vector<std::string>& tokens, const char* sep)
{
    std::string out;
    for (std::size_t i = 0; i < tokens.size(); ++i) {
        if (i > 0) {
            out += sep;
        }
        out += tokens[i];
    }
    return out;
}

std::string formatGlErrorWarning(unsigned int code)
{
    std::array<char, 32> buf{};
    std::snprintf(buf.data(), buf.size(), "GL_ERR(0X%X)", code);
    return std::string(buf.data());
}

std::string formatJumpOverlayLine(const JumpReadout& jump)
{
    std::array<char, 96> buf{};
    if (jump.state == JumpReadout::State::None) {
        std::snprintf(buf.data(), buf.size(), "JUMP #%zu -", jump.count);
    } else if (jump.state == JumpReadout::State::Airborne) {
        std::snprintf(buf.data(), buf.size(), "JUMP #%zu AIR  S %.2f P %.2f L -",
                      jump.count, jump.takeoff, jump.peak);
    } else {
        std::snprintf(buf.data(), buf.size(), "JUMP #%zu LAND S %.2f P %.2f L %.2f",
                      jump.count, jump.takeoff, jump.peak, jump.landing);
    }
    return std::string(buf.data());
}

std::string formatJumpTelemetry(const JumpReadout& jump)
{
    std::array<char, 96> buf{};
    if (jump.state == JumpReadout::State::None) {
        std::snprintf(buf.data(), buf.size(), "#%zu:none", jump.count);
    } else if (jump.state == JumpReadout::State::Airborne) {
        std::snprintf(buf.data(), buf.size(), "#%zu:air(%.2f,%.2f,-)",
                      jump.count, jump.takeoff, jump.peak);
    } else {
        std::snprintf(buf.data(), buf.size(), "#%zu:land(%.2f,%.2f,%.2f)",
                      jump.count, jump.takeoff, jump.peak, jump.landing);
    }
    return std::string(buf.data());
}

void appendRect(std::vector<glm::vec3>& vertices,
                const OverlayCanvas& canvas,
                float x,
                float y,
                float w,
                float h,
                DebugLineTone tone_enum)
{
    const auto tone = static_cast<float>(static_cast<int>(tone_enum));
    const float left = 2.0f * x * canvas.scale * canvas.inv_width - 1.0f;
    const float right = 2.0f * (x + w) * canvas.scale * canvas.inv_width - 1.0f;
    const float top = 1.0f - 2.0f * y * canvas.scale * canvas.inv_height;
    const float bottom = 1.0f - 2.0f * (y + h) * canvas.scale * canvas.inv_height;
    vertices.emplace_back(left, top, tone);
    vertices.emplace_back(left, bottom, tone);
    vertices.emplace_back(right, bottom, tone);
    vertices.emplace_back(left, top, tone);
    vertices.emplace_back(right, bottom, tone);
    vertices.emplace_back(right, top, tone);
}

void appendGlyphRow(std::vector<glm::vec3>& vertices,
                    const OverlayCanvas& canvas,
                    float x,
                    float y,
                    unsigned char bits,
                    DebugLineTone tone)
{
    int col = 0;
    while (col < 5) {
        if ((bits & (1 << (4 - col))) == 0) {
            ++col;
            continue;
        }
        const int run_start = col;
        while (col < 5 && (bits & (1 << (4 - col))) != 0) {
            ++col;
        }
        appendRect(vertices,
                   canvas,
                   x + static_cast<float>(run_start),
                   y,
                   static_cast<float>(col - run_start),
                   1.0f,
                   tone);
    }
}

void appendTextLine(std::vector<glm::vec3>& vertices,
                    const OverlayCanvas& canvas,
                    float start_x,
                    float y,
                    float letter_step,
                    const DebugOverlayLine& line)
{
    float x = start_x;
    for (const char ch : line.text) {
        for (int row = 0; row < 7; ++row) {
            const unsigned char bits = debugGlyphRow(ch, row);
            if (bits != 0) {
                appendGlyphRow(vertices, canvas, x, y + static_cast<float>(row), bits, line.tone);
            }
        }
        x += letter_step;
    }
}

void appendLine(std::vector<DebugOverlayLine>& lines,
                const char* text,
                DebugLineTone tone,
                bool divider_before = false)
{
    DebugOverlayLine line;
    line.text = text;
    line.tone = tone;
    line.divider_before = divider_before;
    lines.push_back(std::move(line));
}

} // namespace

DebugCliOptions parseDebugCliOptions(int argc, const char* const* argv)
{
    DebugCliOptions options;
    int i = 1;
    while (i < argc) {
        const char* arg = argv[i];
        if (std::strcmp(arg, "--debug-overlay") == 0) {
            options.debug_overlay = true;
        } else if (std::strcmp(arg, "--free-cursor") == 0) {
            options.free_cursor = true;
        } else if (std::strcmp(arg, "--no-debug-overlay") == 0) {
            options.debug_overlay = false;
        } else if (std::strcmp(arg, "--no-debug-log") == 0) {
            options.debug_log = false;
        } else if (std::strcmp(arg, "--debug-log") == 0) {
            options.debug_log = true;
        } else if (std::strcmp(arg, "--screenshot-dir") == 0 && i + 1 < argc) {
            ++i;
            options.screenshot_dir = argv[i];
        } else if (std::strcmp(arg, "--help") == 0 || std::strcmp(arg, "-h") == 0) {
            options.show_help = true;
        }
        ++i;
    }
    return options;
}

bool shouldLogDebugTelemetry(bool enabled, std::size_t frame_count, bool overlay_toggled)
{
    if (!enabled) {
        return false;
    }
    return frame_count == 1 || frame_count % 60 == 0 || overlay_toggled;
}

std::string buildScreenshotPath(const std::string& dir, std::size_t index)
{
    return dir + "/frame_" + std::to_string(index) + ".jpg";
}

void JumpTracker::onTakeoff(float eye_y)
{
    ++readout_.count;
    readout_.state = JumpReadout::State::Airborne;
    readout_.takeoff = eye_y;
    readout_.peak = eye_y;
    readout_.landing = 0.0f;
}

void JumpTracker::update(bool fps_mode, bool jumped_this_frame, bool feet_above_ground, float eye_y)
{
    if (readout_.state != JumpReadout::State::Airborne) {
        return;
    }
    if (!fps_mode) {
        readout_.state = JumpReadout::State::None;
        return;
    }
    readout_.peak = std::max(readout_.peak, eye_y);
    // Gravity evaluates the previous frame height before takeoff raises eye_y.
    if (!jumped_this_frame && !feet_above_ground) {
        readout_.state = JumpReadout::State::Landed;
        readout_.landing = eye_y;
    }
}

FrameTimingTracker::FrameTimingTracker(std::size_t window_size)
    : window_size_(std::max<std::size_t>(1, window_size))
{
}

void FrameTimingTracker::recordFrame(double frame_ms)
{
    ++frame_count_;
    last_frame_ms_ = frame_ms;

    if (!std::isfinite(frame_ms) || frame_ms < 0.0) {
        return;
    }

    if (recent_ms_.empty()) {
        avg_frame_ms_ = frame_ms;
    } else {
        avg_frame_ms_ = (1.0 - kEmaAlpha) * avg_frame_ms_ + kEmaAlpha * frame_ms;
    }

    recent_ms_.push_back(frame_ms);
    if (recent_ms_.size() > window_size_) {
        recent_ms_.pop_front();
    }

    double current_max = 0.0;
    for (const double sample : recent_ms_) {
        current_max = std::max(current_max, sample);
    }
    max_frame_ms_ = current_max;
}

double FrameTimingTracker::fps() const
{
    if (avg_frame_ms_ <= 0.0 || !std::isfinite(avg_frame_ms_)) {
        return 0.0;
    }
    return 1000.0 / avg_frame_ms_;
}

std::vector<std::string> evaluateDebugWarnings(const DebugReadout& readout)
{
    std::vector<std::string> warnings;
    if (!allReadoutValuesFinite(readout)) {
        warnings.emplace_back("NAN");
    }
    if (readout.scene.gl_error_count > 0) {
        warnings.emplace_back(formatGlErrorWarning(readout.scene.last_gl_error));
    }
    if (readout.scene.draw_floor && readout.scene.terrain_ebo_capacity > 0 &&
        readout.scene.terrain_triangles > readout.scene.terrain_ebo_capacity) {
        warnings.emplace_back("EBO_OVERFLOW");
    }
    if (readout.scene.draw_floor && readout.scene.terrain_ebo_capacity == 0) {
        warnings.emplace_back("ZERO_TERRAIN");
    }
    if (readout.frame.frame_count > 1 && readout.frame.frame_ms > kStallThresholdMs) {
        warnings.emplace_back("STALL");
    }
    return warnings;
}

std::vector<DebugOverlayLine> formatDebugOverlayLines(const DebugReadout& readout, bool compact)
{
    std::vector<DebugOverlayLine> lines;
    lines.reserve(11);

    const std::vector<std::string> warnings = evaluateDebugWarnings(readout);
    const char* key_label = keyLabelOrDash(readout.input.last_key);
    std::array<char, 160> buf{};

    if (compact) {
        appendLine(lines, "F3 HIDE | F4 DETAILS | J SHOT", DebugLineTone::Muted);
        const auto status = warnings.empty() ? "STATUS: OK" : "WARN: " + joinTokens(warnings, " ");
        appendLine(lines, status.c_str(), warnings.empty() ? DebugLineTone::Ok : DebugLineTone::Warning);
        std::snprintf(buf.data(), buf.size(), "MODE %s  %.0f FPS  KEY %s  %s",
            readout.camera.first_person ? "FPS" : "ORBIT", readout.frame.fps, key_label,
            readout.input.last_move_blocked ? "BLOCKED" : "CLEAR");
        appendLine(lines, buf.data(), readout.input.last_move_blocked ? DebugLineTone::Warning : DebugLineTone::Normal);
        std::snprintf(buf.data(), buf.size(), "TRVL %.1f, %.1f  Y %.1f  %s",
            readout.camera.displacement.x, readout.camera.displacement.z, readout.camera.eye.y,
            groundStateLabel(readout.camera.first_person, readout.physics.grounded, true));
        appendLine(lines, buf.data(), DebugLineTone::Normal);
        return lines;
    }
    appendLine(lines, "DEBUG [F3 HIDE | F4 COMPACT | J SHOT]", DebugLineTone::Muted);
    if (warnings.empty()) {
        appendLine(lines, "STATUS: OK", DebugLineTone::Ok);
    } else {
        const std::string warn_text = "WARN: " + joinTokens(warnings, " ");
        appendLine(lines, warn_text.c_str(), DebugLineTone::Warning);
    }

    std::snprintf(buf.data(), buf.size(), "FB %dX%d  FPS %.1f  %.1fMS (MAX %.1f)  F#%zu",
                  readout.frame.fb_width, readout.frame.fb_height, readout.frame.fps,
                  effectiveAvgMs(readout.frame), effectiveMaxMs(readout.frame),
                  readout.frame.frame_count);
    appendLine(lines, buf.data(), DebugLineTone::Normal, true);

    if (readout.input.last_move_blocked) {
        std::snprintf(buf.data(), buf.size(), "MODE %s  KEY %s  MOVE BLOCKED (#%zu)",
                      readout.camera.first_person ? "FPS" : "ORBIT",
                      key_label, readout.input.blocked_move_count);
        appendLine(lines, buf.data(), DebugLineTone::Warning);
    } else {
        std::snprintf(buf.data(), buf.size(), "MODE %s  KEY %s  MOVE CLEAR",
                      readout.camera.first_person ? "FPS" : "ORBIT", key_label);
        appendLine(lines, buf.data(), DebugLineTone::Normal);
    }

    std::snprintf(buf.data(), buf.size(), "EYE  %.2f, %.2f, %.2f  GND %.2f",
                  readout.camera.eye.x, readout.camera.eye.y, readout.camera.eye.z,
                  readout.physics.ground_y);
    appendLine(lines, buf.data(), DebugLineTone::Normal);

    std::snprintf(buf.data(), buf.size(), "TRVL %.2f, %.2f, %.2f",
                  readout.camera.displacement.x, readout.camera.displacement.y,
                  readout.camera.displacement.z);
    appendLine(lines, buf.data(), DebugLineTone::Normal);

    std::snprintf(buf.data(), buf.size(), "YAW %.1f  PITCH %.1f  LOOK %.2f,%.2f,%.2f",
                  wrapYawDegrees(readout.camera.yaw), readout.camera.pitch,
                  readout.camera.look.x, readout.camera.look.y, readout.camera.look.z);
    appendLine(lines, buf.data(), DebugLineTone::Normal);

    std::snprintf(buf.data(), buf.size(), "GROUND %s  VY %.2f U/S",
                  groundStateLabel(readout.camera.first_person, readout.physics.grounded, true),
                  readout.physics.vertical_speed);
    appendLine(lines, buf.data(), DebugLineTone::Normal);

    const std::string jump_line = formatJumpOverlayLine(readout.physics.jump);
    appendLine(lines, jump_line.c_str(), DebugLineTone::Normal);

    std::snprintf(buf.data(), buf.size(), "TERRAIN %zu/%zu TRI  CLOUDS %zu/%zu",
                  readout.scene.terrain_triangles, readout.scene.terrain_ebo_capacity,
                  readout.scene.cloud_triangles, readout.scene.cloud_total_triangles);
    appendLine(lines, buf.data(), DebugLineTone::Normal, true);

    std::snprintf(buf.data(), buf.size(), "SKY %s %.0f%%  T %.2f  SAT %zu TRI",
                  readout.scene.sun_active ? "SUN" : "MOON",
                  readout.scene.sky_progress * 100.0f,
                  readout.scene.sky_time,
                  readout.scene.satellite_triangles);
    appendLine(lines, buf.data(), DebugLineTone::Normal);

    appendLine(lines, "BUILD WORLD-MESH-V4 " __DATE__ " " __TIME__, DebugLineTone::Muted);
    std::snprintf(buf.data(), buf.size(), "MESH %016llX  TERRAIN/CLOUDS FRUSTUM",
                  static_cast<unsigned long long>(readout.scene.terrain_fingerprint));
    appendLine(lines, buf.data(), DebugLineTone::Normal);
    appendLine(lines, "WORLD X/Z 0..100 Y 0..50 | NEAR .1 FAR 1000", DebugLineTone::Muted);
    return lines;
}

std::string formatDebugTelemetryLine(const DebugReadout& readout)
{
    const std::vector<std::string> warnings = evaluateDebugWarnings(readout);
    std::string status = "OK";
    if (!warnings.empty()) {
        status = "WARN:" + joinTokens(warnings, ",");
    }
    const std::string jump_str = formatJumpTelemetry(readout.physics.jump);
    std::array<char, 768> buf{};

    std::snprintf(
        buf.data(), buf.size(),
        "[DEBUG] frame=%zu fb=%dx%d fps=%.1f ms=%.1f max_ms=%.1f mode=%s "
        "eye=%.2f,%.2f,%.2f gnd=%.2f trvl=%.2f,%.2f,%.2f "
        "yaw=%.1f pitch=%.1f look=%.2f,%.2f,%.2f ground=%s vy=%.2f "
        "jump=%s key=%s blocked=%zu terrain=%zu/%zu clouds=%zu/%zu sky=%s:%.0f%% status=%s mesh=%016llx build=WORLD-MESH-V4",
        readout.frame.frame_count,
        readout.frame.fb_width,
        readout.frame.fb_height,
        readout.frame.fps,
        effectiveAvgMs(readout.frame),
        effectiveMaxMs(readout.frame),
        readout.camera.first_person ? "FPS" : "ORBIT",
        readout.camera.eye.x, readout.camera.eye.y, readout.camera.eye.z,
        readout.physics.ground_y,
        readout.camera.displacement.x, readout.camera.displacement.y, readout.camera.displacement.z,
        wrapYawDegrees(readout.camera.yaw), readout.camera.pitch,
        readout.camera.look.x, readout.camera.look.y, readout.camera.look.z,
        groundStateLabel(readout.camera.first_person, readout.physics.grounded, false),
        readout.physics.vertical_speed,
        jump_str.c_str(),
        keyLabelOrDash(readout.input.last_key),
        readout.input.blocked_move_count,
        readout.scene.terrain_triangles,
        readout.scene.terrain_ebo_capacity,
        readout.scene.cloud_triangles,
        readout.scene.cloud_total_triangles,
        readout.scene.sun_active ? "sun" : "moon",
        readout.scene.sky_progress * 100.0f,
        status.c_str(),
        static_cast<unsigned long long>(readout.scene.terrain_fingerprint));
    return std::string(buf.data());
}

unsigned char debugGlyphRow(char ch, int row)
{
    if (row < 0 || row >= 7) {
        return 0;
    }
    const auto row_idx = static_cast<std::size_t>(row);
    if (ch >= 'a' && ch <= 'z') {
        ch = static_cast<char>(ch - 'a' + 'A');
    }
    if (ch >= 'A' && ch <= 'Z') {
        return kLetters[static_cast<std::size_t>(ch - 'A')][row_idx];
    }
    if (ch >= '0' && ch <= '9') {
        return kDigits[static_cast<std::size_t>(ch - '0')][row_idx];
    }

    switch (ch) {
        case '.': return kDot[row_idx];
        case ',': return kComma[row_idx];
        case ':': return kColon[row_idx];
        case '-': return kMinus[row_idx];
        case '+': return kPlus[row_idx];
        case '/': return kSlash[row_idx];
        case '%': return kPercent[row_idx];
        case '#': return kHash[row_idx];
        case '(': return kLParen[row_idx];
        case ')': return kRParen[row_idx];
        case '[': return kLBrack[row_idx];
        case ']': return kRBrack[row_idx];
        case '|': return kPipe[row_idx];
        case '_': return kUnder[row_idx];
        case '=': return kEqual[row_idx];
        case '!': return kBang[row_idx];
        case '?': return kQuest[row_idx];
        default:  return 0;
    }
}

std::vector<glm::vec3> buildDebugOverlayVertices(
    int width, int height, const std::vector<DebugOverlayLine>& lines)
{
    std::vector<glm::vec3> vertices;
    if (width <= 0 || height <= 0 || lines.empty()) {
        return vertices;
    }

    constexpr float glyph_width = 5.0f;
    constexpr float glyph_height = 7.0f;
    constexpr float letter_step = glyph_width + 1.0f;
    constexpr float line_step = glyph_height + 4.0f;
    constexpr float section_gap = 5.0f;
    constexpr float margin = 8.0f;
    constexpr float padding = 10.0f;

    std::size_t columns = lines.size() <= 4 ? 32 : 44;
    std::size_t dividers = 0;
    for (const auto& line : lines) {
        columns = std::max(columns, line.text.size());
        if (line.divider_before) {
            ++dividers;
        }
    }

    const float panel_width =
        2.0f * padding + letter_step * static_cast<float>(columns - 1) + glyph_width;
    const float panel_height =
        2.0f * padding + line_step * static_cast<float>(lines.size() - 1) + glyph_height +
        section_gap * static_cast<float>(dividers);
    const auto width_f = static_cast<float>(width);
    const auto height_f = static_cast<float>(height);
    const auto preferred_scale = static_cast<float>(std::max(1, std::min(width / 520, 3)));
    const float fit = std::min(
        preferred_scale,
        std::min(width_f / (panel_width + 2.0f * margin),
                 height_f / (panel_height + 2.0f * margin)));
    const OverlayCanvas canvas{
        1.0f / width_f,
        1.0f / height_f,
        fit >= 1.0f ? std::floor(fit) : fit,
    };

    appendRect(vertices, canvas, margin, margin, panel_width, panel_height,
               DebugLineTone::Background);
    appendRect(vertices, canvas, margin, margin, panel_width, 1.0f, DebugLineTone::Muted);
    appendRect(vertices, canvas, margin, margin + panel_height - 1.0f, panel_width, 1.0f,
               DebugLineTone::Muted);
    appendRect(vertices, canvas, margin, margin, 1.0f, panel_height, DebugLineTone::Muted);
    appendRect(vertices, canvas, margin + panel_width - 1.0f, margin, 1.0f, panel_height,
               DebugLineTone::Muted);

    float y = margin + padding;
    for (const auto& line : lines) {
        if (line.divider_before) {
            appendRect(vertices, canvas, margin + padding, y - 3.0f,
                       panel_width - 2.0f * padding, 1.0f, DebugLineTone::Muted);
            y += section_gap;
        }
        appendTextLine(vertices, canvas, margin + padding, y, letter_step, line);
        y += line_step;
    }

    return vertices;
}
