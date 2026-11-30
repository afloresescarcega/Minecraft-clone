#include "performance_run.h"
#include "gui.h"
#include "config.h"
#include <cmath>
#include <iomanip>
#include <stdexcept>

PerformanceRun::PerformanceRun(int argc, char* argv[])
{
    int i = 1;
    while (i < argc) {
        const std::string arg(argv[i++]);
        if (arg == "--benchmark") {
            if (i == argc) throw BenchmarkError("--benchmark requires an output CSV path");
            path_ = argv[i++];
            output_.open(path_);
            if (!output_) throw BenchmarkError("Cannot open benchmark CSV: " + path_);
        } else if (arg == "--profile-render") {
            profile_ = true;
        } else if (arg == "--culling-route") {
            culling_route_ = true;
        }
    }
    if (enabled()) {
        output_ << "frame,frame_ms,cloud_cull_ms,terrain_ms,cloud_ms,eye_x,eye_y,eye_z,travel_x,travel_z,terrain_triangles,cloud_triangles,gl_errors,terrain_total_triangles\n";
        output_ << std::setprecision(9);
    }
}

void PerformanceRun::input(GUI& gui) const
{
    if (!enabled()) return;
    gui.resetInput();
    const int tick = frame_ - 60;
    if (tick < 0) return; // Warm the renderer before the measured route.
    if (culling_route_) {
        const int pose = tick / 60;
        const std::array<glm::vec3, 10> directions = {{
            {0,0,-1}, {0,1,-.05f}, {0,-1,-.05f}, {1,0,0}, {0,0,1}, {-1,0,0},
            {1,-.2f,1}, {-1,.2f,-1}, {1,-.5f,-1}, {0,1,-.05f}
        }};
        gui.fps_mode_ = false;
        gui.eye_ = {47.5f, 58.1f, 47.5f};
        // Empty cell with two solid neighbors in the seed-3000 world.
        if (pose == 6 || pose == 7) gui.eye_ = {32.5f, 17.5f, 72.5f};
        gui.world_origin_ = pose >= 8 ? glm::vec3(-100,0,200) : glm::vec3(0);
        gui.look_ = glm::normalize(directions.at(pose));
        gui.yaw = glm::degrees(std::atan2(-gui.look_.x, -gui.look_.z));
        gui.pitch = glm::degrees(std::asin(gui.look_.y));
        gui.tangent_ = glm::normalize(glm::cross(gui.look_, gui.up_));
        gui.center_ = gui.eye_ + gui.camera_distance_ * gui.look_;
        gui.play_time_ = kSkyHalfCycleSeconds * .5;
        gui.debug_overlay_compact = false;
        return;
    }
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
                << r.scene.terrain_triangles << ',' << r.scene.cloud_triangles << ',' << r.scene.gl_error_count << ','
                << r.scene.terrain_ebo_capacity << '\n';
    }
    ++frame_;
}

std::string PerformanceRun::capturePath() const
{
    return path_ + "." + std::to_string(frame_ - 60) + ".jpg";
}
