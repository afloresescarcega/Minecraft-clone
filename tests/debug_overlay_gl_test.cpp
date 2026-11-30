#include <gtest/gtest.h>

#ifndef GLM_ENABLE_EXPERIMENTAL
#define GLM_ENABLE_EXPERIMENTAL
#endif

#include <GL/glew.h>
#include <jpegio.h>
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
    GLenum read_buffer = 0;
    GLenum pixel_store_pname = 0;
    GLint pixel_store_param = 0;
    GLenum read_format = 0;
    GLenum read_type = 0;
    GLsizei read_width = 0;
    GLsizei read_height = 0;
    bool save_jpeg_result = true;
    std::string saved_path;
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

void glReadBuffer(GLenum mode)
{
    glState().read_buffer = mode;
}

void glPixelStorei(GLenum pname, GLint param)
{
    glState().pixel_store_pname = pname;
    glState().pixel_store_param = param;
}

void glReadPixels(GLint /*x*/, GLint /*y*/, GLsizei width, GLsizei height,
                  GLenum format, GLenum type, void* /*pixels*/)
{
    glState().read_width = width;
    glState().read_height = height;
    glState().read_format = format;
    glState().read_type = type;
}

} // extern "C"

bool SaveJPEG(const std::string& filename,
              int /*image_width*/,
              int /*image_height*/,
              const unsigned char* /*pixels*/)
{
    glState().saved_path = filename;
    return glState().save_jpeg_result;
}

RenderDataInput::RenderDataInput() = default;
RenderDataInput::~RenderDataInput() = default;

void RenderDataInput::assign(int /*position*/,
                             const std::string& name,
                             const float* /*data*/,
                             size_t /*nelements*/,
                             size_t /*element_length*/,
                             int /*element_type*/)
{
    glState().assigned_attrib_name = name;
}

RenderPass::RenderPass(int vao,
                       const RenderDataInput& /*input*/,
                       const std::vector<const char*>& /*shaders*/,
                       const std::vector<ShaderUniformPtr>& /*uniforms*/,
                       const std::vector<const char*>& /*output*/)
    : vao_(vao)
{
    ++glState().created_passes;
}

RenderPass::~RenderPass() = default;

void RenderPass::updateVBO(int /*position*/, const float* /*data*/, size_t nelement)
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

TEST_F(DebugOverlayGlTest, SavesFramebufferScreenshotAndValidatesDimensions)
{
    EXPECT_FALSE(saveFramebufferScreenshot("/tmp/bad.jpg", 0, 600)); // NOSONAR - mocked SaveJPEG; no filesystem I/O
    EXPECT_FALSE(saveFramebufferScreenshot("/tmp/bad.jpg", 800, 0)); // NOSONAR - mocked SaveJPEG; no filesystem I/O
    EXPECT_TRUE(glState().saved_path.empty());

    glState().save_jpeg_result = true;
    EXPECT_TRUE(saveFramebufferScreenshot("/tmp/good.jpg", 4, 3)); // NOSONAR - mocked SaveJPEG; no filesystem I/O
    EXPECT_EQ(glState().read_buffer, GL_BACK);
    EXPECT_EQ(glState().pixel_store_pname, GL_PACK_ALIGNMENT);
    EXPECT_EQ(glState().pixel_store_param, 1);
    EXPECT_EQ(glState().read_width, 4);
    EXPECT_EQ(glState().read_height, 3);
    EXPECT_EQ(glState().read_format, GL_RGB);
    EXPECT_EQ(glState().read_type, GL_UNSIGNED_BYTE);
    EXPECT_EQ(glState().saved_path, "/tmp/good.jpg"); // NOSONAR - mocked SaveJPEG; no filesystem I/O

    glState().save_jpeg_result = false;
    EXPECT_FALSE(saveFramebufferScreenshot("/tmp/fail.jpg", 2, 2)); // NOSONAR - mocked SaveJPEG; no filesystem I/O
    EXPECT_EQ(glState().saved_path, "/tmp/fail.jpg"); // NOSONAR - mocked SaveJPEG; no filesystem I/O
}

TEST(RenderPassHeaderTest, FloatBufferDataHandlesEmptyAndNonEmptyVectors)
{
    const std::vector<glm::vec3> empty3;
    const std::vector<glm::vec3> non_empty3 = {{1.0f, 2.0f, 3.0f}};
    const std::vector<glm::vec4> empty4;
    const std::vector<glm::vec4> non_empty4 = {{4.0f, 5.0f, 6.0f, 1.0f}};

    EXPECT_EQ(floatBufferData(empty3), nullptr);
    EXPECT_EQ(floatBufferData(non_empty3), &non_empty3.front().x);
    EXPECT_EQ(floatBufferData(empty4), nullptr);
    EXPECT_EQ(floatBufferData(non_empty4), &non_empty4.front().x);
}
