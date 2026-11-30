#include <gtest/gtest.h>

#ifndef GLM_ENABLE_EXPERIMENTAL
#define GLM_ENABLE_EXPERIMENTAL
#endif

#include <GL/glew.h>
#include "debug_overlay.h"

#include <string>
#include <vector>

struct RenderInputMeta {};

namespace {

struct MockGlState {
    bool depth_test = true;
    bool cull_face = true;
    bool blend = true;
    GLenum blend_src = 0;
    GLenum blend_dst = 0;
    int draw_calls = 0;
    GLenum last_draw_mode = 0;
    GLsizei last_draw_count = 0;
    int setup_calls = 0;
    int vbo_updates = 0;
    std::size_t last_vbo_elements = 0;
    std::string assigned_attrib_name;
    int created_passes = 0;
};

MockGlState& glState()
{
    static MockGlState state;
    return state;
}

} // namespace

extern "C" {

GLboolean glIsEnabled(GLenum cap)
{
    if (cap == GL_DEPTH_TEST) return glState().depth_test ? GL_TRUE : GL_FALSE;
    if (cap == GL_CULL_FACE) return glState().cull_face ? GL_TRUE : GL_FALSE;
    if (cap == GL_BLEND) return glState().blend ? GL_TRUE : GL_FALSE;
    return GL_FALSE;
}

void glEnable(GLenum cap)
{
    if (cap == GL_DEPTH_TEST) glState().depth_test = true;
    if (cap == GL_CULL_FACE) glState().cull_face = true;
    if (cap == GL_BLEND) glState().blend = true;
}

void glDisable(GLenum cap)
{
    if (cap == GL_DEPTH_TEST) glState().depth_test = false;
    if (cap == GL_CULL_FACE) glState().cull_face = false;
    if (cap == GL_BLEND) glState().blend = false;
}

void glBlendFunc(GLenum sfactor, GLenum dfactor)
{
    glState().blend_src = sfactor;
    glState().blend_dst = dfactor;
}

void glDrawArrays(GLenum mode, GLint /*first*/, GLsizei count)
{
    ++glState().draw_calls;
    glState().last_draw_mode = mode;
    glState().last_draw_count = count;
}

} // extern "C"

RenderDataInput::RenderDataInput() = default;
RenderDataInput::~RenderDataInput() = default;

void RenderDataInput::assign(int /*position*/,
                             const std::string& name,
                             const void* /*data*/,
                             size_t /*nelements*/,
                             size_t /*element_length*/,
                             int /*element_type*/)
{
    glState().assigned_attrib_name = name;
}

RenderPass::RenderPass(int vao,
                       const RenderDataInput& /*input*/,
                       const std::vector<const char*> /*shaders*/,
                       const std::vector<ShaderUniformPtr> /*uniforms*/,
                       const std::vector<const char*> /*output*/)
    : vao_(vao), sampler2d_(0)
{
    ++glState().created_passes;
}

RenderPass::~RenderPass() = default;

void RenderPass::updateVBO(int /*position*/, const void* /*data*/, size_t nelement)
{
    ++glState().vbo_updates;
    glState().last_vbo_elements = nelement;
}

void RenderPass::setup()
{
    ++glState().setup_calls;
}

class DebugOverlayGlTest : public ::testing::Test {
protected:
    void SetUp() override
    {
        glState() = MockGlState{};
    }
};

TEST_F(DebugOverlayGlTest, ConstructsPassAndSkipsInvalidViewports)
{
    DebugOverlay overlay;
    EXPECT_EQ(glState().created_passes, 1);
    EXPECT_EQ(glState().assigned_attrib_name, "overlay_vertex");

    DebugReadout readout;
    overlay.draw(0, 600, readout);
    overlay.draw(800, 0, readout);
    EXPECT_EQ(glState().draw_calls, 0);
    EXPECT_EQ(glState().vbo_updates, 0);
}

TEST_F(DebugOverlayGlTest, DrawsOverlayAndRestoresEnabledGlState)
{
    glState().depth_test = true;
    glState().cull_face = true;
    glState().blend = true;

    DebugOverlay overlay;
    DebugReadout readout;
    readout.frame.fb_width = 1600;
    readout.frame.fb_height = 1200;

    overlay.draw(1600, 1200, readout);

    EXPECT_EQ(glState().vbo_updates, 1);
    EXPECT_EQ(glState().setup_calls, 1);
    EXPECT_EQ(glState().draw_calls, 1);
    EXPECT_EQ(glState().last_draw_mode, GL_TRIANGLES);
    EXPECT_GT(glState().last_draw_count, 0);
    EXPECT_EQ(glState().last_vbo_elements, static_cast<std::size_t>(glState().last_draw_count));
    EXPECT_EQ(glState().blend_src, GL_SRC_ALPHA);
    EXPECT_EQ(glState().blend_dst, GL_ONE_MINUS_SRC_ALPHA);
    EXPECT_TRUE(glState().depth_test);
    EXPECT_TRUE(glState().cull_face);
    EXPECT_TRUE(glState().blend);
}

TEST_F(DebugOverlayGlTest, RestoresDisabledGlStateAfterDraw)
{
    glState().depth_test = false;
    glState().cull_face = false;
    glState().blend = false;

    DebugOverlay overlay;
    DebugReadout readout;
    overlay.draw(800, 600, readout);

    EXPECT_EQ(glState().draw_calls, 1);
    EXPECT_FALSE(glState().depth_test);
    EXPECT_FALSE(glState().cull_face);
    EXPECT_FALSE(glState().blend);
}
