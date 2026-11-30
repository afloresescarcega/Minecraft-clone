#ifndef DEBUG_OVERLAY_H
#define DEBUG_OVERLAY_H

#include "debug_overlay_data.h"
#include "render_pass.h"

#include <memory>
#include <string>

class DebugOverlay {
public:
    DebugOverlay();
    void draw(int width, int height, const DebugReadout& readout, bool compact = true);

private:
    std::unique_ptr<RenderPass> pass_;
};

bool saveFramebufferScreenshot(const std::string& path, int width, int height);

#endif
