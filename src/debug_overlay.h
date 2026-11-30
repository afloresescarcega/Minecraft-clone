#ifndef DEBUG_OVERLAY_H
#define DEBUG_OVERLAY_H

#include "debug_overlay_data.h"
#include "render_pass.h"

class DebugOverlay {
public:
    DebugOverlay();
    void draw(int width, int height, const DebugReadout& readout);

private:
    RenderPass pass_;
};

#endif
