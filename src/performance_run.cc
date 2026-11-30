#include "performance_run.h"
#include "gui.h"
#include <cmath>
#include <iomanip>
#include <stdexcept>

PerformanceRun::PerformanceRun(int argc, char* argv[])
{
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (arg == "--benchmark") {
            if (++i == argc) throw std::runtime_error("--benchmark requires an output CSV path");
            path_ = argv[i];
            output_.open(path_);
            if (!output_) throw std::runtime_error("Cannot open benchmark CSV: " + path_);
        } else if (arg == "--profile-render") {
            profile_ = true;
        }
    }
    if (enabled()) {
        output_ << "frame,frame_ms,cloud_cull_ms,terrain_ms,cloud_ms,eye_x,eye_y,eye_z,travel_x,travel_z,terrain_triangles,cloud_triangles,gl_errors\n";
        output_ << std::setprecision(9);
    }
}

void PerformanceRun::input(GUI& gui) const
{
    if (!enabled()) return;
    gui.resetInput();
    const int tick = frame_ - 60;
    if (tick < 0) return; // Warm the renderer before the measured route.
    if (tick == 0) gui.play_time_ = 0;
    if (tick < 120) gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    if (tick == 0) gui.keyCallback(GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    if (tick >= 120 && tick < 180) gui.keyCallback(GLFW_KEY_D, 0, GLFW_PRESS, 0);
    if (tick == 180 || tick == 480) gui.keyCallback(GLFW_KEY_C, 0, GLFW_PRESS, 0);
    if (tick >= 180 && tick < 480) {
        gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
        if (tick < 300) gui.keyCallback(GLFW_KEY_UP, 0, GLFW_PRESS, 0);
        // Fly over terrain and turn across the cloud field, including its frustum edges.
        const float angle = glm::radians(static_cast<float>(tick - 180) * .3f);
        gui.look_ = glm::normalize(glm::vec3(std::sin(angle), .15f, -std::cos(angle)));
        gui.tangent_ = glm::cross(gui.look_, gui.up_);
    }
    if (tick >= 480) gui.keyCallback(GLFW_KEY_S, 0, GLFW_PRESS, 0);
}

void PerformanceRun::record(double frame_ms, double cull_ms, double terrain_ms,
                            double cloud_ms, const DebugReadout& r)
{
    if (!enabled()) return;
    if (frame_ >= 60) {
        output_ << frame_ - 60 << ',' << frame_ms << ',' << cull_ms << ',' << terrain_ms << ','
                << cloud_ms << ',' << r.camera.eye.x << ',' << r.camera.eye.y << ',' << r.camera.eye.z << ','
                << r.camera.displacement.x << ',' << r.camera.displacement.z << ','
                << r.scene.terrain_triangles << ',' << r.scene.cloud_triangles << ',' << r.scene.gl_error_count << '\n';
    }
    ++frame_;
}

std::string PerformanceRun::capturePath() const
{
    return path_ + "." + std::to_string(frame_ - 60) + ".jpg";
}
