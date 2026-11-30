#ifndef PERFORMANCE_RUN_H
#define PERFORMANCE_RUN_H

#include <fstream>
#include <stdexcept>
#include "debug_overlay_data.h"

class GUI;

class BenchmarkError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Replays real movement input through GUI::update while rendering every frame.
// Only --benchmark enables fixed simulation steps; normal presentation and vsync stay enabled.
// --culling-route replaces movement with ten fixed camera poses for rendering comparisons.
class PerformanceRun {
public:
    PerformanceRun(int argc, char* argv[]);
    bool enabled() const { return output_.is_open(); }
    bool profile() const { return profile_; }
    void input(GUI& gui) const;
    void record(double frame_ms, double cloud_cull_ms, double terrain_ms,
                double cloud_ms, const DebugReadout& readout);
    bool complete() const { return enabled() && frame_ >= 660; }
    bool capture() const {
        return enabled() && profile_ && (culling_route_ ? frame_ >= 60 && frame_ % 60 == 59 :
            frame_ == 120 || frame_ == 360 || frame_ == 659);
    }
    std::string capturePath() const;
private:
    std::ofstream output_;
    std::string path_;
    bool profile_ = false;
    bool culling_route_ = false;
    int frame_ = 0;
};

#endif
