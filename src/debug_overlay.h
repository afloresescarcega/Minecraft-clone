#ifndef DEBUG_OVERLAY_H
#define DEBUG_OVERLAY_H

#include "debug_overlay_data.h"
#include "render_pass.h"

#include <memory>

class DebugOverlay {
public:
    DebugOverlay();
    void draw(int width, int height, const DebugReadout& readout);

private:
    std::unique_ptr<RenderPass> pass_;
};

#endif
