#include "debug_overlay_data.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr double kStallThresholdMs = 100.0;
constexpr double kEmaAlpha = 0.15;

constexpr unsigned char kLetters[26][7] = {
    {14, 17, 17, 31, 17, 17, 17}, // A
    {30, 17, 17, 30, 17, 17, 30}, // B
    {14, 17, 16, 16, 16, 17, 14}, // C
    {30, 17, 17, 17, 17, 17, 30}, // D
    {31, 16, 16, 30, 16, 16, 31}, // E
    {31, 16, 16, 30, 16, 16, 16}, // F
    {14, 17, 16, 23, 17, 17, 15}, // G
    {17, 17, 17, 31, 17, 17, 17}, // H
    {14,  4,  4,  4,  4,  4, 14}, // I
    { 7,  2,  2,  2, 18, 18, 12}, // J
    {17, 18, 20, 24, 20, 18, 17}, // K
    {16, 16, 16, 16, 16, 16, 31}, // L
    {17, 27, 21, 21, 17, 17, 17}, // M
    {17, 25, 21, 19, 17, 17, 17}, // N
    {14, 17, 17, 17, 17, 17, 14}, // O
    {30, 17, 17, 30, 16, 16, 16}, // P
    {14, 17, 17, 17, 21, 18, 13}, // Q
    {30, 17, 17, 30, 20, 18, 17}, // R
    {15, 16, 16, 14,  1,  1, 30}, // S
    {31,  4,  4,  4,  4,  4,  4}, // T
    {17, 17, 17, 17, 17, 17, 14}, // U
    {17, 17, 17, 17, 17, 10,  4}, // V
    {17, 17, 17, 21, 21, 21, 10}, // W
    {17, 17, 10,  4, 10, 17, 17}, // X
    {17, 17, 10,  4,  4,  4,  4}, // Y
    {31,  1,  2,  4,  8, 16, 31}, // Z
};

constexpr unsigned char kDigits[10][7] = {
    {14, 17, 19, 21, 25, 17, 14}, // 0
    { 4, 12,  4,  4,  4,  4, 14}, // 1
    {14, 17,  1,  2,  4,  8, 31}, // 2
    {30,  1,  1, 14,  1,  1, 30}, // 3
    { 2,  6, 10, 18, 31,  2,  2}, // 4
    {31, 16, 16, 30,  1,  1, 30}, // 5
    {14, 16, 16, 30, 17, 17, 14}, // 6
    {31,  1,  2,  4,  8,  8,  8}, // 7
    {14, 17, 17, 14, 17, 17, 14}, // 8
    {14, 17, 17, 15,  1,  1, 14}, // 9
};

bool isFiniteVec3(const glm::vec3& v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

bool isFiniteDVec3(const glm::dvec3& v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

float wrapYawDegrees(float yaw)
{
    if (!std::isfinite(yaw)) {
        return yaw;
    }
    const float wrapped = std::remainder(yaw, 360.0f);
    return std::fabs(wrapped) < 1e-4f ? 0.0f : wrapped;
}

template <typename... Args>
std::string formatLine(const char* fmt, Args... args)
{
    const int needed = std::snprintf(nullptr, 0, fmt, args...);
    if (needed <= 0) {
        return {};
    }
    std::string out(static_cast<std::size_t>(needed), '\0');
    std::snprintf(&out[0], out.size() + 1, fmt, args...);
    return out;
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

} // namespace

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
    for (double sample : recent_ms_) {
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
    if (!isFiniteVec3(readout.eye) || !isFiniteDVec3(readout.displacement) ||
        !isFiniteVec3(readout.look) || !std::isfinite(readout.yaw) ||
        !std::isfinite(readout.pitch) || !std::isfinite(readout.vertical_speed) ||
        !std::isfinite(readout.ground_y) || !std::isfinite(readout.frame_ms)) {
        warnings.push_back("NAN");
    }
    if (readout.gl_error_count > 0) {
        warnings.push_back(formatLine("GL_ERR(0X%X)", readout.last_gl_error));
    }
    if (readout.draw_floor && readout.terrain_ebo_capacity > 0 &&
        readout.terrain_triangles > readout.terrain_ebo_capacity) {
        warnings.push_back("EBO_OVERFLOW");
    }
    if (readout.draw_floor && readout.terrain_triangles == 0) {
        warnings.push_back("ZERO_TERRAIN");
    }
    if (readout.frame_count > 1 && readout.frame_ms > kStallThresholdMs) {
        warnings.push_back("STALL");
    }
    return warnings;
}

std::vector<DebugOverlayLine> formatDebugOverlayLines(const DebugReadout& readout)
{
    std::vector<DebugOverlayLine> lines;
    lines.reserve(11);

    const std::vector<std::string> warnings = evaluateDebugWarnings(readout);
    const char* key_label = (readout.last_key && readout.last_key[0] != '\0')
                                ? readout.last_key
                                : "-";

    lines.push_back({"DEBUG [F3 HIDE | J SHOT]", DebugLineTone::Muted, false});
    if (warnings.empty()) {
        lines.push_back({"STATUS: OK", DebugLineTone::Ok, false});
    } else {
        lines.push_back({"WARN: " + joinTokens(warnings, " "), DebugLineTone::Warning, false});
    }

    lines.push_back({
        formatLine("FB %dX%d  FPS %.1f  %.1fMS (MAX %.1f)  F#%zu",
                   readout.fb_width, readout.fb_height, readout.fps,
                   readout.avg_frame_ms > 0.0 ? readout.avg_frame_ms : readout.frame_ms,
                   readout.max_frame_ms > 0.0 ? readout.max_frame_ms : readout.frame_ms,
                   readout.frame_count),
        DebugLineTone::Normal,
        true,
    });

    if (readout.last_move_blocked) {
        lines.push_back({
            formatLine("MODE %s  KEY %s  MOVE BLOCKED (#%zu)",
                       readout.first_person ? "FPS" : "ORBIT",
                       key_label, readout.blocked_move_count),
            DebugLineTone::Warning,
            false,
        });
    } else {
        lines.push_back({
            formatLine("MODE %s  KEY %s  MOVE CLEAR",
                       readout.first_person ? "FPS" : "ORBIT",
                       key_label),
            DebugLineTone::Normal,
            false,
        });
    }

    lines.push_back({
        formatLine("EYE  %.2f, %.2f, %.2f  GND %.2f",
                   readout.eye.x, readout.eye.y, readout.eye.z, readout.ground_y),
        DebugLineTone::Normal,
        false,
    });

    lines.push_back({
        formatLine("TRVL %.2f, %.2f, %.2f",
                   readout.displacement.x, readout.displacement.y, readout.displacement.z),
        DebugLineTone::Normal,
        false,
    });

    lines.push_back({
        formatLine("YAW %.1f  PITCH %.1f  LOOK %.2f,%.2f,%.2f",
                   wrapYawDegrees(readout.yaw), readout.pitch,
                   readout.look.x, readout.look.y, readout.look.z),
        DebugLineTone::Normal,
        false,
    });

    lines.push_back({
        formatLine("GROUND %s  VY %.2f U/S",
                   !readout.first_person ? "-" : (readout.grounded ? "YES" : "NO"),
                   readout.vertical_speed),
        DebugLineTone::Normal,
        false,
    });

    if (readout.jump.state == JumpReadout::State::None) {
        lines.push_back({
            formatLine("JUMP #%zu -", readout.jump.count),
            DebugLineTone::Normal,
            false,
        });
    } else if (readout.jump.state == JumpReadout::State::Airborne) {
        lines.push_back({
            formatLine("JUMP #%zu AIR  S %.2f P %.2f L -",
                       readout.jump.count, readout.jump.takeoff, readout.jump.peak),
            DebugLineTone::Normal,
            false,
        });
    } else {
        lines.push_back({
            formatLine("JUMP #%zu LAND S %.2f P %.2f L %.2f",
                       readout.jump.count, readout.jump.takeoff, readout.jump.peak,
                       readout.jump.landing),
            DebugLineTone::Normal,
            false,
        });
    }

    lines.push_back({
        formatLine("TERRAIN %zu/%zu TRI  CLOUDS %zu TRI",
                   readout.terrain_triangles, readout.terrain_ebo_capacity,
                   readout.cloud_triangles),
        DebugLineTone::Normal,
        true,
    });

    lines.push_back({
        formatLine("SKY %s %.0f%%  T %.2f  SAT %zu TRI",
                   readout.sun_active ? "SUN" : "MOON",
                   readout.sky_progress * 100.0f,
                   readout.sky_time,
                   readout.satellite_triangles),
        DebugLineTone::Normal,
        false,
    });

    return lines;
}

std::string formatDebugTelemetryLine(const DebugReadout& readout)
{
    const std::vector<std::string> warnings = evaluateDebugWarnings(readout);
    const std::string status = warnings.empty() ? "OK" : ("WARN:" + joinTokens(warnings, ","));
    const char* key_label = (readout.last_key && readout.last_key[0] != '\0')
                                ? readout.last_key
                                : "-";

    std::string jump_str;
    if (readout.jump.state == JumpReadout::State::None) {
        jump_str = formatLine("#%zu:none", readout.jump.count);
    } else if (readout.jump.state == JumpReadout::State::Airborne) {
        jump_str = formatLine("#%zu:air(%.2f,%.2f,-)",
                              readout.jump.count, readout.jump.takeoff, readout.jump.peak);
    } else {
        jump_str = formatLine("#%zu:land(%.2f,%.2f,%.2f)",
                              readout.jump.count, readout.jump.takeoff, readout.jump.peak,
                              readout.jump.landing);
    }

    return formatLine(
        "[DEBUG] frame=%zu fb=%dx%d fps=%.1f ms=%.1f max_ms=%.1f mode=%s "
        "eye=%.2f,%.2f,%.2f gnd=%.2f trvl=%.2f,%.2f,%.2f "
        "yaw=%.1f pitch=%.1f look=%.2f,%.2f,%.2f ground=%s vy=%.2f "
        "jump=%s key=%s blocked=%zu terrain=%zu/%zu clouds=%zu sky=%s:%.0f%% status=%s",
        readout.frame_count,
        readout.fb_width,
        readout.fb_height,
        readout.fps,
        readout.avg_frame_ms > 0.0 ? readout.avg_frame_ms : readout.frame_ms,
        readout.max_frame_ms > 0.0 ? readout.max_frame_ms : readout.frame_ms,
        readout.first_person ? "FPS" : "ORBIT",
        readout.eye.x, readout.eye.y, readout.eye.z,
        readout.ground_y,
        readout.displacement.x, readout.displacement.y, readout.displacement.z,
        wrapYawDegrees(readout.yaw), readout.pitch,
        readout.look.x, readout.look.y, readout.look.z,
        !readout.first_person ? "-" : (readout.grounded ? "yes" : "no"),
        readout.vertical_speed,
        jump_str.c_str(),
        key_label,
        readout.blocked_move_count,
        readout.terrain_triangles,
        readout.terrain_ebo_capacity,
        readout.cloud_triangles,
        readout.sun_active ? "sun" : "moon",
        readout.sky_progress * 100.0f,
        status.c_str());
}

unsigned char debugGlyphRow(char ch, int row)
{
    if (row < 0 || row >= 7) {
        return 0;
    }
    if (ch >= 'a' && ch <= 'z') {
        ch = static_cast<char>(ch - 'a' + 'A');
    }
    if (ch >= 'A' && ch <= 'Z') {
        return kLetters[ch - 'A'][row];
    }
    if (ch >= '0' && ch <= '9') {
        return kDigits[ch - '0'][row];
    }

    static constexpr unsigned char kDot[7]     = { 0,  0,  0,  0,  0, 12, 12};
    static constexpr unsigned char kComma[7]   = { 0,  0,  0,  0,  4,  4,  8};
    static constexpr unsigned char kColon[7]   = { 0,  4,  4,  0,  4,  4,  0};
    static constexpr unsigned char kMinus[7]   = { 0,  0,  0, 14,  0,  0,  0};
    static constexpr unsigned char kPlus[7]    = { 0,  4,  4, 31,  4,  4,  0};
    static constexpr unsigned char kSlash[7]   = { 1,  2,  2,  4,  8,  8, 16};
    static constexpr unsigned char kPercent[7] = {25, 26,  2,  4,  8, 11, 19};
    static constexpr unsigned char kHash[7]    = {10, 10, 31, 10, 31, 10, 10};
    static constexpr unsigned char kLParen[7]  = { 2,  4,  8,  8,  8,  4,  2};
    static constexpr unsigned char kRParen[7]  = { 8,  4,  2,  2,  2,  4,  8};
    static constexpr unsigned char kLBrack[7]  = {14,  8,  8,  8,  8,  8, 14};
    static constexpr unsigned char kRBrack[7]  = {14,  2,  2,  2,  2,  2, 14};
    static constexpr unsigned char kPipe[7]    = { 4,  4,  4,  4,  4,  4,  4};
    static constexpr unsigned char kUnder[7]   = { 0,  0,  0,  0,  0,  0, 31};
    static constexpr unsigned char kEqual[7]   = { 0,  0, 31,  0, 31,  0,  0};
    static constexpr unsigned char kBang[7]    = { 4,  4,  4,  4,  4,  0,  4};
    static constexpr unsigned char kQuest[7]   = {14, 17,  1,  2,  4,  0,  4};

    switch (ch) {
        case '.': return kDot[row];
        case ',': return kComma[row];
        case ':': return kColon[row];
        case '-': return kMinus[row];
        case '+': return kPlus[row];
        case '/': return kSlash[row];
        case '%': return kPercent[row];
        case '#': return kHash[row];
        case '(': return kLParen[row];
        case ')': return kRParen[row];
        case '[': return kLBrack[row];
        case ']': return kRBrack[row];
        case '|': return kPipe[row];
        case '_': return kUnder[row];
        case '=': return kEqual[row];
        case '!': return kBang[row];
        case '?': return kQuest[row];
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

    std::size_t columns = 44;
    std::size_t dividers = 0;
    for (const auto& line : lines) {
        columns = std::max(columns, line.text.size());
        if (line.divider_before) {
            ++dividers;
        }
    }

    const float panel_width = 2.0f * padding + letter_step * (columns - 1) + glyph_width;
    const float panel_height = 2.0f * padding + line_step * (lines.size() - 1) + glyph_height +
                               section_gap * dividers;
    const float preferred_scale = static_cast<float>(std::max(1, std::min(width / 520, 3)));
    const float fit = std::min({
        preferred_scale,
        static_cast<float>(width) / (panel_width + 2.0f * margin),
        static_cast<float>(height) / (panel_height + 2.0f * margin),
    });
    const float scale = fit >= 1.0f ? std::floor(fit) : fit;

    auto emitRect = [&](float x, float y, float w, float h, DebugLineTone tone_enum) {
        const float tone = static_cast<float>(static_cast<int>(tone_enum));
        const float left = 2.0f * x * scale / width - 1.0f;
        const float right = 2.0f * (x + w) * scale / width - 1.0f;
        const float top = 1.0f - 2.0f * y * scale / height;
        const float bottom = 1.0f - 2.0f * (y + h) * scale / height;
        vertices.insert(vertices.end(), {
            {left, top, tone}, {left, bottom, tone}, {right, bottom, tone},
            {left, top, tone}, {right, bottom, tone}, {right, top, tone},
        });
    };

    // Panel background and crisp 1px border.
    emitRect(margin, margin, panel_width, panel_height, DebugLineTone::Background);
    emitRect(margin, margin, panel_width, 1.0f, DebugLineTone::Muted);
    emitRect(margin, margin + panel_height - 1.0f, panel_width, 1.0f, DebugLineTone::Muted);
    emitRect(margin, margin, 1.0f, panel_height, DebugLineTone::Muted);
    emitRect(margin + panel_width - 1.0f, margin, 1.0f, panel_height, DebugLineTone::Muted);

    float y = margin + padding;
    for (const auto& line : lines) {
        if (line.divider_before) {
            emitRect(margin + padding, y - 3.0f, panel_width - 2.0f * padding, 1.0f,
                     DebugLineTone::Muted);
            y += section_gap;
        }
        float x = margin + padding;
        for (char ch : line.text) {
            for (int row = 0; row < 7; ++row) {
                const unsigned char bits = debugGlyphRow(ch, row);
                if (bits == 0) {
                    continue;
                }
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
                    emitRect(x + run_start, y + row, static_cast<float>(col - run_start), 1.0f,
                             line.tone);
                }
            }
            x += letter_step;
        }
        y += line_step;
    }

    return vertices;
}
