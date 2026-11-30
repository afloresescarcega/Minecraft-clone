#ifndef DEBUG_OVERLAY_DATA_H
#define DEBUG_OVERLAY_DATA_H

#include <cstddef>
#include <deque>
#include <string>
#include <vector>

#include <glm/glm.hpp>

struct JumpReadout {
    enum class State { None, Airborne, Landed };

    State state = State::None;
    std::size_t count = 0;
    float takeoff = 0.0f;
    float peak = 0.0f;
    float landing = 0.0f;
};

class JumpTracker {
public:
    void onTakeoff(float eye_y);
    void update(bool fps_mode, bool jumped_this_frame, bool feet_above_ground, float eye_y);
    const JumpReadout& readout() const { return readout_; }

private:
    JumpReadout readout_;
};

class FrameTimingTracker {
public:
    explicit FrameTimingTracker(std::size_t window_size = 60);

    void recordFrame(double frame_ms);

    std::size_t frameCount() const { return frame_count_; }
    double lastFrameMs() const { return last_frame_ms_; }
    double avgFrameMs() const { return avg_frame_ms_; }
    double maxFrameMs() const { return max_frame_ms_; }
    double fps() const;

private:
    std::size_t window_size_;
    std::size_t frame_count_ = 0;
    double last_frame_ms_ = 0.0;
    double avg_frame_ms_ = 0.0;
    double max_frame_ms_ = 0.0;
    std::deque<double> recent_ms_;
};

struct DebugReadout {
    int fb_width = 0;
    int fb_height = 0;
    std::size_t frame_count = 0;
    double frame_ms = 0.0;
    double avg_frame_ms = 0.0;
    double max_frame_ms = 0.0;
    double fps = 0.0;
    glm::vec3 eye{0.0f};
    glm::dvec3 displacement{0.0};
    glm::vec3 look{0.0f, 0.0f, -1.0f};
    float yaw = 0.0f;
    float pitch = 0.0f;
    bool first_person = true;
    bool grounded = false;
    float ground_y = 0.0f;
    float vertical_speed = 0.0f;
    JumpReadout jump;
    const char* last_key = "-";
    bool last_move_blocked = false;
    std::size_t blocked_move_count = 0;
    bool draw_floor = true;
    std::size_t terrain_triangles = 0;
    std::size_t terrain_ebo_capacity = 0;
    std::size_t cloud_triangles = 0;
    std::size_t satellite_triangles = 0;
    bool sun_active = true;
    float sky_progress = 0.0f;
    float sky_time = 0.0f;
    std::size_t gl_error_count = 0;
    unsigned int last_gl_error = 0;
};

enum class DebugLineTone {
    Background = 0,
    Normal = 1,
    Muted = 2,
    Warning = 3,
    Ok = 4,
};

struct DebugOverlayLine {
    std::string text;
    DebugLineTone tone = DebugLineTone::Normal;
    bool divider_before = false;
};

std::vector<std::string> evaluateDebugWarnings(const DebugReadout& readout);
std::vector<DebugOverlayLine> formatDebugOverlayLines(const DebugReadout& readout);
std::string formatDebugTelemetryLine(const DebugReadout& readout);
unsigned char debugGlyphRow(char ch, int row);
std::vector<glm::vec3> buildDebugOverlayVertices(
    int width, int height, const std::vector<DebugOverlayLine>& lines);

#endif
