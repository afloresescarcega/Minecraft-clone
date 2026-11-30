#include <GL/glew.h>

#include "debug_overlay.h"

#include <jpegio.h>
#include <vector>

namespace {

constexpr const char* kVertexShader = R"(
#version 330 core
in vec3 overlay_vertex;
out float tone;
void main() {
    gl_Position = vec4(overlay_vertex.xy, 0.0, 1.0);
    tone = overlay_vertex.z;
}
)";

constexpr const char* kFragmentShader = R"(
#version 330 core
in float tone;
out vec4 fragment_color;
void main() {
    if (tone < 0.5) {
        fragment_color = vec4(0.04, 0.065, 0.095, 0.82);
    } else if (tone < 1.5) {
        fragment_color = vec4(0.94, 0.97, 1.0, 1.0);
    } else if (tone < 2.5) {
        fragment_color = vec4(0.56, 0.72, 0.84, 1.0);
    } else if (tone < 3.5) {
        fragment_color = vec4(1.0, 0.52, 0.30, 1.0);
    } else {
        fragment_color = vec4(0.42, 0.92, 0.62, 1.0);
    }
}
)";

} // namespace

DebugOverlay::DebugOverlay()
{
    RenderDataInput input;
    input.assign(0, "overlay_vertex", nullptr, 0, 3, GL_FLOAT);
    pass_ = std::make_unique<RenderPass>(
        -1, input, std::vector<const char*>{kVertexShader, nullptr, kFragmentShader},
        std::vector<ShaderUniformPtr>{}, std::vector<const char*>{"fragment_color"});
}

void DebugOverlay::draw(int width, int height, const DebugReadout& readout, bool compact)
{
    if (width <= 0 || height <= 0 || !pass_) {
        return;
    }

    const std::vector<DebugOverlayLine> lines = formatDebugOverlayLines(readout, compact);
    const std::vector<glm::vec3> vertices = buildDebugOverlayVertices(width, height, lines);

    const GLboolean depth_enabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean cull_enabled = glIsEnabled(GL_CULL_FACE);
    const GLboolean blend_enabled = glIsEnabled(GL_BLEND);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    pass_->updateVBO(0, floatBufferData(vertices), vertices.size());
    pass_->setup();
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));

    if (depth_enabled) {
        glEnable(GL_DEPTH_TEST);
    }
    if (cull_enabled) {
        glEnable(GL_CULL_FACE);
    }
    if (!blend_enabled) {
        glDisable(GL_BLEND);
    }
}

bool saveFramebufferScreenshot(const std::string& path, int width, int height)
{
    if (width <= 0 || height <= 0) {
        return false;
    }
    std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * height * 3);
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    return SaveJPEG(path, width, height, pixels.data());
}
