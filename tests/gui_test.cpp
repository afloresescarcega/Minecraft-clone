#include <gtest/gtest.h>
#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>
#include <glm/gtc/matrix_transform.hpp>

// Define GLM experimental features before including headers (check if not already defined)
#ifndef GLM_ENABLE_EXPERIMENTAL
#define GLM_ENABLE_EXPERIMENTAL
#endif

// Mock GLFW window structure
struct GLFWwindow {
    void* user_pointer = nullptr;
    int width = 800;
    int height = 600;
    bool should_close = false;
};

// Global callback pointers for testing
static void (*g_key_callback)(GLFWwindow*, int, int, int, int) = nullptr;
static void (*g_mouse_pos_callback)(GLFWwindow*, double, double) = nullptr;
static void (*g_mouse_button_callback)(GLFWwindow*, int, int, int) = nullptr;
static void (*g_scroll_callback)(GLFWwindow*, double, double) = nullptr;

// GLFW stub implementations
extern "C" {

void glfwSetWindowUserPointer(GLFWwindow* window, void* pointer) {
    window->user_pointer = pointer;
}

void* glfwGetWindowUserPointer(GLFWwindow* window) {
    return window->user_pointer;
}

void glfwSetKeyCallback(GLFWwindow* window, void (*callback)(GLFWwindow*, int, int, int, int)) {
    g_key_callback = callback;
}

void glfwSetCursorPosCallback(GLFWwindow* window, void (*callback)(GLFWwindow*, double, double)) {
    g_mouse_pos_callback = callback;
}

void glfwSetMouseButtonCallback(GLFWwindow* window, void (*callback)(GLFWwindow*, int, int, int)) {
    g_mouse_button_callback = callback;
}

void glfwSetScrollCallback(GLFWwindow* window, void (*callback)(GLFWwindow*, double, double)) {
    g_scroll_callback = callback;
}

void glfwGetWindowSize(GLFWwindow* window, int* width, int* height) {
    *width = window->width;
    *height = window->height;
}

void glfwSetWindowShouldClose(GLFWwindow* window, int value) {
    window->should_close = (value != 0);
}

} // extern "C"

// GLFW key and action constants
#define GLFW_KEY_ESCAPE 256
#define GLFW_KEY_F3 292
#define GLFW_KEY_J 74
#define GLFW_KEY_W 87
#define GLFW_KEY_A 65
#define GLFW_KEY_S 83
#define GLFW_KEY_D 68
#define GLFW_KEY_C 67
#define GLFW_KEY_T 84
#define GLFW_KEY_LEFT 263
#define GLFW_KEY_RIGHT 262
#define GLFW_KEY_UP 265
#define GLFW_KEY_DOWN 264
#define GLFW_KEY_SPACE 32
#define GLFW_KEY_LEFT_BRACKET 91
#define GLFW_KEY_RIGHT_BRACKET 93

#define GLFW_RELEASE 0
#define GLFW_PRESS 1
#define GLFW_REPEAT 2

#define GL_TRUE 1
#define GL_FALSE 0

// Include GUI header
#include "gui.h"
#include "procedure_geometry.h"
#include "performance_run.h"
#include <fstream>
#include <cstdio>
#include "config.h"

class GUITest : public ::testing::Test {
protected:
    GLFWwindow* window;
    PerlinNoise* pn;

    void SetUp() override {
        window = new GLFWwindow();
        pn = new PerlinNoise(12345);
    }

    void faceWall(GUI& gui, int key) {
        const glm::vec3 direction = key == GLFW_KEY_W ? glm::vec3(0,0,-1) :
            key == GLFW_KEY_S ? glm::vec3(0,0,1) :
            key == GLFW_KEY_A ? glm::vec3(-1,0,0) : glm::vec3(1,0,0);
        for (float y = 5; y < 45; y += kTileLen) {
            for (float x = 10; x < 90; x += kTileLen) {
                for (float z = 10; z < 90; z += kTileLen) {
                    const glm::vec3 cell(x,y,z);
                    if (terrain_cell_solid(cell, pn) && !terrain_cell_solid(cell - direction * kTileLen, pn)) {
                        gui.eye_ = cell + glm::vec3(2.5f,kPlayerEyeHeight,2.5f) -
                            direction * (2.5f + kPlayerWidth / 2 + .01f);
                        gui.look_ = {0,0,-1};
                        return;
                    }
                }
            }
        }
        FAIL() << "No wall fixture found";
    }

    void TearDown() override {
        delete window;
        delete pn;
    }
};

// Constructor tests
TEST_F(GUITest, ConstructorWithDefaultViewDimensions) {
    GUI gui(window, pn);
    EXPECT_EQ(gui.window_width_, 800);
    EXPECT_EQ(gui.window_height_, 600);
    EXPECT_EQ(gui.view_width_, 800);
    EXPECT_EQ(gui.view_height_, 600);
}

TEST_F(GUITest, ConstructorWithCustomViewDimensions) {
    GUI gui(window, pn, 1024, 768);
    EXPECT_EQ(gui.view_width_, 1024);
    EXPECT_EQ(gui.view_height_, 768);
}

TEST_F(GUITest, ConstructorWithNegativeViewDimensions) {
    GUI gui(window, pn, -1, -1);
    EXPECT_EQ(gui.view_width_, 800);
    EXPECT_EQ(gui.view_height_, 600);
}

TEST_F(GUITest, ConstructorSetsPerlinNoisePointer) {
    GUI gui(window, pn);
    EXPECT_EQ(gui.pn, pn);
}

TEST_F(GUITest, ConstructorSetsDefaultFPSMode) {
    GUI gui(window, pn);
    EXPECT_TRUE(gui.fps_mode_);
}

// Matrix operations tests
TEST_F(GUITest, GetMatrixPointers) {
    GUI gui(window, pn);
    MatrixPointers ptrs = gui.getMatrixPointers();
    EXPECT_NE(ptrs.projection, nullptr);
    EXPECT_NE(ptrs.model, nullptr);
    EXPECT_NE(ptrs.view, nullptr);
}

TEST_F(GUITest, UpdateMatricesInFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.eye_ = glm::vec3(10.0f, 20.0f, 30.0f);
    gui.look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    gui.camera_distance_ = 5.0f;

    gui.updateMatrices();

    glm::vec3 expected_center = gui.eye_ + gui.camera_distance_ * gui.look_;
    EXPECT_FLOAT_EQ(gui.center_.x, expected_center.x);
    EXPECT_FLOAT_EQ(gui.center_.y, expected_center.y);
    EXPECT_FLOAT_EQ(gui.center_.z, expected_center.z);
}

TEST_F(GUITest, UpdateMatricesNotInFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = false;
    gui.center_ = glm::vec3(10.0f, 20.0f, 30.0f);
    gui.look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    gui.camera_distance_ = 5.0f;

    gui.updateMatrices();

    glm::vec3 expected_eye = gui.center_ - gui.camera_distance_ * gui.look_;
    EXPECT_FLOAT_EQ(gui.eye_.x, expected_eye.x);
    EXPECT_FLOAT_EQ(gui.eye_.y, expected_eye.y);
    EXPECT_FLOAT_EQ(gui.eye_.z, expected_eye.z);
}

// Getter tests
TEST_F(GUITest, GetCenter) {
    GUI gui(window, pn);
    gui.center_ = glm::vec3(1.0f, 2.0f, 3.0f);
    glm::vec3 center = gui.getCenter();
    EXPECT_FLOAT_EQ(center.x, 1.0f);
    EXPECT_FLOAT_EQ(center.y, 2.0f);
    EXPECT_FLOAT_EQ(center.z, 3.0f);
}

TEST_F(GUITest, GetCamera) {
    GUI gui(window, pn);
    gui.eye_ = glm::vec3(4.0f, 5.0f, 6.0f);
    const glm::vec3& camera = gui.getCamera();
    EXPECT_FLOAT_EQ(camera.x, 4.0f);
    EXPECT_FLOAT_EQ(camera.y, 5.0f);
    EXPECT_FLOAT_EQ(camera.z, 6.0f);
}

TEST_F(GUITest, GetEyePos) {
    GUI gui(window, pn);
    gui.eye_ = glm::vec3(7.0f, 8.0f, 9.0f);
    const glm::vec3 eye = gui.getEyePos();
    EXPECT_FLOAT_EQ(eye.x, 7.0f);
    EXPECT_FLOAT_EQ(eye.y, 8.0f);
    EXPECT_FLOAT_EQ(eye.z, 9.0f);
}

TEST_F(GUITest, GetDisplacement) {
    GUI gui(window, pn);
    gui.displacement_ = glm::dvec3(1.5, 2.5, 3.5);
    const glm::dvec3 disp = gui.getDisplacement();
    EXPECT_DOUBLE_EQ(disp.x, 1.5);
    EXPECT_DOUBLE_EQ(disp.y, 2.5);
    EXPECT_DOUBLE_EQ(disp.z, 3.5);
}

TEST_F(GUITest, GetCurrentPlayTime) {
    GUI gui(window, pn);
    EXPECT_FLOAT_EQ(gui.getCurrentPlayTime(), 0.0f);
}

// Key callback tests
TEST_F(GUITest, EscapeKeyClosesWindow) {
    GUI gui(window, pn);
    gui.keyCallback(GLFW_KEY_ESCAPE, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);
    EXPECT_TRUE(window->should_close);
}

TEST_F(GUITest, CKeyTogglesFPSMode) {
    GUI gui(window, pn);
    bool initial_fps_mode = gui.fps_mode_;
    gui.keyCallback(GLFW_KEY_C, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);
    EXPECT_EQ(gui.fps_mode_, !initial_fps_mode);
}

TEST_F(GUITest, CKeyDoesNotToggleFPSModeOnRepeat) {
    GUI gui(window, pn);
    bool initial_fps_mode = gui.fps_mode_;
    gui.keyCallback(GLFW_KEY_C, 0, GLFW_REPEAT, 0);
    EXPECT_EQ(gui.fps_mode_, initial_fps_mode);
}

TEST_F(GUITest, CKeyDoesNotToggleOnRelease) {
    GUI gui(window, pn);
    bool initial_fps_mode = gui.fps_mode_;
    gui.keyCallback(GLFW_KEY_C, 0, GLFW_RELEASE, 0);
    EXPECT_EQ(gui.fps_mode_, initial_fps_mode);
}

// WASD movement tests
TEST_F(GUITest, WKeyMovesForwardInFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.eye_ = glm::vec3(50.0f, 60.0f, 50.0f);
    gui.look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    gui.tangent_ = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 initial_eye = gui.eye_;

    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);

    EXPECT_NE(gui.eye_.z, initial_eye.z);
}

TEST_F(GUITest, SKeyMovesBackwardInFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.eye_ = glm::vec3(50.0f, 60.0f, 50.0f);
    gui.look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    gui.tangent_ = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 initial_eye = gui.eye_;

    gui.keyCallback(GLFW_KEY_S, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);

    EXPECT_NE(gui.eye_.z, initial_eye.z);
}

TEST_F(GUITest, AKeyStrafesLeftInFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.eye_ = glm::vec3(50.0f, 60.0f, 50.0f);
    gui.look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    gui.tangent_ = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 initial_eye = gui.eye_;

    gui.keyCallback(GLFW_KEY_A, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);

    EXPECT_NE(gui.eye_.x, initial_eye.x);
}

TEST_F(GUITest, DKeyStrafesRightInFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.eye_ = glm::vec3(50.0f, 60.0f, 50.0f);
    gui.look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    gui.tangent_ = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 initial_eye = gui.eye_;

    gui.keyCallback(GLFW_KEY_D, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);

    EXPECT_NE(gui.eye_.x, initial_eye.x);
}

TEST_F(GUITest, SpaceKeyJumpInFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.feet_above_ground = false;

    gui.keyCallback(GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);

    EXPECT_GT(gui.y_velocity, 0);
    EXPECT_TRUE(gui.feet_above_ground);
}

TEST_F(GUITest, SpaceKeyDoesNotJumpWhenAlreadyInAir) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.feet_above_ground = true;
    gui.just_jumped = false;

    gui.keyCallback(GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);

    EXPECT_FALSE(gui.just_jumped);
}

TEST_F(GUITest, DownKeyInFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;

    gui.eye_.y = 65;
    bool result = gui.captureWASDUPDOWN(GLFW_KEY_DOWN, GLFW_PRESS);
    gui.update(1.0 / 30.0);

    EXPECT_TRUE(result);
    EXPECT_TRUE(gui.feet_above_ground);
    EXPECT_FLOAT_EQ(gui.y_velocity, 0.0f);
}

TEST_F(GUITest, UpKeyInFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    glm::vec3 initial_eye = gui.eye_;

    bool result = gui.captureWASDUPDOWN(GLFW_KEY_UP, GLFW_PRESS);
    gui.update(1.0 / 30.0);

    EXPECT_TRUE(result);
    EXPECT_NE(gui.eye_.y, initial_eye.y);
}

TEST_F(GUITest, MovingForwardFlagSet) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.eye_ = glm::vec3(50.0f, 60.0f, 50.0f);
    gui.look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    gui.tangent_ = glm::vec3(1.0f, 0.0f, 0.0f);

    gui.captureWASDUPDOWN(GLFW_KEY_W, GLFW_PRESS);
    gui.update(1.0 / 30.0);

    EXPECT_TRUE(gui.moving_forward);
}

// Mouse callback tests
TEST_F(GUITest, MousePosCallbackUpdatesPosition) {
    GUI gui(window, pn);
    gui.mousePosCallback(0, 0);
    gui.current_x_ = 100.0f;
    gui.current_y_ = 200.0f;

    gui.mousePosCallback(150.0, 250.0);

    EXPECT_FLOAT_EQ(gui.last_x_, 100.0f);
    EXPECT_FLOAT_EQ(gui.last_y_, 200.0f);
    EXPECT_FLOAT_EQ(gui.current_x_, 150.0f);
    EXPECT_FLOAT_EQ(gui.current_y_, 350.0f); // window_height - mouse_y
}

TEST_F(GUITest, MousePosCallbackUpdatesYaw) {
    GUI gui(window, pn);
    gui.mousePosCallback(0, 0);
    gui.current_x_ = 100.0f;
    gui.current_y_ = 100.0f;
    gui.yaw = 0.0f;  // Initialize yaw
    float initial_yaw = gui.yaw;

    gui.mousePosCallback(150.0, 100.0);

    EXPECT_NE(gui.yaw, initial_yaw);
}

TEST_F(GUITest, MousePosCallbackUpdatesPitch) {
    GUI gui(window, pn);
    gui.mousePosCallback(0, 0);
    gui.current_x_ = 100.0f;
    gui.current_y_ = 100.0f;
    gui.pitch = 0.0f;

    gui.mousePosCallback(100.0, 150.0);

    EXPECT_NE(gui.pitch, 0.0f);
}

TEST_F(GUITest, MousePosCallbackClampsPitch) {
    GUI gui(window, pn);
    gui.mousePosCallback(0, 0);
    gui.current_x_ = 100.0f;
    gui.current_y_ = 100.0f;
    gui.pitch = 88.0f;

    // Try to move pitch beyond limits
    gui.mousePosCallback(100.0, 0.0);

    EXPECT_LE(gui.pitch, 89.0f);
    EXPECT_GE(gui.pitch, -89.0f);
}

TEST_F(GUITest, MousePosCallbackUpdatesLookVector) {
    GUI gui(window, pn);
    gui.mousePosCallback(0, 0);
    gui.current_x_ = 100.0f;
    gui.current_y_ = 100.0f;
    gui.yaw = 0.0f;
    gui.pitch = 0.0f;
    gui.look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 initial_look = gui.look_;

    gui.mousePosCallback(150.0, 150.0);

    EXPECT_TRUE(gui.look_.x != initial_look.x || gui.look_.y != initial_look.y || gui.look_.z != initial_look.z);
}

TEST_F(GUITest, MousePosCallbackUpdatesTangent) {
    GUI gui(window, pn);
    gui.mousePosCallback(0, 0);
    gui.current_x_ = 100.0f;
    gui.current_y_ = 100.0f;
    gui.yaw = 0.0f;
    gui.pitch = 0.0f;
    gui.tangent_ = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 initial_tangent = gui.tangent_;

    gui.mousePosCallback(150.0, 100.0);

    EXPECT_TRUE(gui.tangent_.x != initial_tangent.x || gui.tangent_.y != initial_tangent.y || gui.tangent_.z != initial_tangent.z);
}

TEST_F(GUITest, MouseButtonCallbackDoesNotCrash) {
    GUI gui(window, pn);
    EXPECT_NO_THROW(gui.mouseButtonCallback(0, GLFW_PRESS, 0));
}

TEST_F(GUITest, MouseScrollCallbackDoesNotCrash) {
    GUI gui(window, pn);
    EXPECT_NO_THROW(gui.mouseScrollCallback(0.0, 1.0));
}

// Static callback tests
TEST_F(GUITest, StaticKeyCallback) {
    GUI gui(window, pn);
    ASSERT_NE(g_key_callback, nullptr);

    g_key_callback(window, GLFW_KEY_C, 0, GLFW_PRESS, 0);

    EXPECT_TRUE(!gui.fps_mode_);
}

TEST_F(GUITest, StaticMousePosCallback) {
    GUI gui(window, pn);
    ASSERT_NE(g_mouse_pos_callback, nullptr);

    gui.mousePosCallback(0, 0);
    gui.current_x_ = 100.0f;
    gui.current_y_ = 100.0f;

    g_mouse_pos_callback(window, 150.0, 150.0);

    EXPECT_FLOAT_EQ(gui.current_x_, 150.0f);
}

TEST_F(GUITest, StaticMouseButtonCallback) {
    GUI gui(window, pn);
    ASSERT_NE(g_mouse_button_callback, nullptr);

    EXPECT_NO_THROW(g_mouse_button_callback(window, 0, GLFW_PRESS, 0));
}

TEST_F(GUITest, StaticMouseScrollCallback) {
    GUI gui(window, pn);
    ASSERT_NE(g_scroll_callback, nullptr);

    EXPECT_NO_THROW(g_scroll_callback(window, 0.0, 1.0));
}

// Collision detection tests
TEST_F(GUITest, CollisionPreventsMovementThroughBlocks) {
    GUI gui(window, pn);
    faceWall(gui, GLFW_KEY_W);
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);
    EXPECT_TRUE(gui.last_move_blocked);
    EXPECT_DOUBLE_EQ(gui.getDisplacement().z, 0);
}

// Edge case tests
TEST_F(GUITest, LeftRightArrowKeysHandled) {
    GUI gui(window, pn);
    EXPECT_NO_THROW(gui.keyCallback(GLFW_KEY_LEFT, 0, GLFW_PRESS, 0));
    EXPECT_NO_THROW(gui.keyCallback(GLFW_KEY_RIGHT, 0, GLFW_PRESS, 0));
}

TEST_F(GUITest, LeftRightBracketKeysHandled) {
    GUI gui(window, pn);
    EXPECT_NO_THROW(gui.keyCallback(GLFW_KEY_LEFT_BRACKET, 0, GLFW_RELEASE, 0));
    EXPECT_NO_THROW(gui.keyCallback(GLFW_KEY_RIGHT_BRACKET, 0, GLFW_RELEASE, 0));
}

TEST_F(GUITest, TKeyHandled) {
    GUI gui(window, pn);
    EXPECT_NO_THROW(gui.keyCallback(GLFW_KEY_T, 0, GLFW_PRESS, 0));
}

TEST_F(GUITest, MovementInNonFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = false;
    gui.eye_ = glm::vec3(50.0f, 60.0f, 50.0f);
    gui.look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    gui.tangent_ = glm::vec3(1.0f, 0.0f, 0.0f);

    // Test all movement keys in non-FPS mode
    EXPECT_NO_THROW(gui.captureWASDUPDOWN(GLFW_KEY_W, GLFW_PRESS));
    EXPECT_NO_THROW(gui.captureWASDUPDOWN(GLFW_KEY_S, GLFW_PRESS));
    EXPECT_NO_THROW(gui.captureWASDUPDOWN(GLFW_KEY_A, GLFW_PRESS));
    EXPECT_NO_THROW(gui.captureWASDUPDOWN(GLFW_KEY_D, GLFW_PRESS));
}

TEST_F(GUITest, SpaceKeyInNonFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = false;
    glm::vec3 initial_center = gui.center_;

    gui.captureWASDUPDOWN(GLFW_KEY_SPACE, GLFW_PRESS);
    gui.update(1.0 / 30.0);

    EXPECT_NE(gui.center_.y, initial_center.y);
}

TEST_F(GUITest, DownKeyInNonFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = false;
    glm::vec3 initial_center = gui.center_;

    gui.captureWASDUPDOWN(GLFW_KEY_DOWN, GLFW_PRESS);
    gui.update(1.0 / 30.0);

    EXPECT_NE(gui.center_.y, initial_center.y);
}

TEST_F(GUITest, UpKeyInNonFPSMode) {
    GUI gui(window, pn);
    gui.fps_mode_ = false;
    glm::vec3 initial_center = gui.center_;

    gui.captureWASDUPDOWN(GLFW_KEY_UP, GLFW_PRESS);
    gui.update(1.0 / 30.0);

    EXPECT_NE(gui.center_.y, initial_center.y);
}

TEST_F(GUITest, BoundaryWrappingXLow) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.eye_ = glm::vec3(44.0f, 60.0f, 50.0f);
    gui.look_ = glm::vec3(-1.0f, 0.0f, 0.0f);
    gui.tangent_ = glm::vec3(0.0f, 0.0f, 1.0f);

    gui.captureWASDUPDOWN(GLFW_KEY_W, GLFW_PRESS);
    gui.update(1.0 / 30.0);

    // Eye should wrap to ~50.0f
    EXPECT_GT(gui.eye_.x, 45.0f);
}

TEST_F(GUITest, BoundaryWrappingXHigh) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.eye_ = glm::vec3(51.0f, 60.0f, 50.0f);
    gui.look_ = glm::vec3(1.0f, 0.0f, 0.0f);
    gui.tangent_ = glm::vec3(0.0f, 0.0f, -1.0f);

    gui.captureWASDUPDOWN(GLFW_KEY_W, GLFW_PRESS);
    gui.update(1.0 / 30.0);

    // Eye should wrap to ~45.0f
    EXPECT_LT(gui.eye_.x, 50.0f);
}

TEST_F(GUITest, BoundaryWrappingZLow) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.eye_ = glm::vec3(50.0f, 60.0f, 44.0f);
    gui.look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    gui.tangent_ = glm::vec3(1.0f, 0.0f, 0.0f);

    gui.captureWASDUPDOWN(GLFW_KEY_W, GLFW_PRESS);
    gui.update(1.0 / 30.0);

    // Eye should wrap to ~50.0f
    EXPECT_GT(gui.eye_.z, 45.0f);
}

TEST_F(GUITest, BoundaryWrappingZHigh) {
    GUI gui(window, pn);
    gui.fps_mode_ = true;
    gui.eye_ = glm::vec3(50.0f, 60.0f, 51.0f);
    gui.look_ = glm::vec3(0.0f, 0.0f, 1.0f);
    gui.tangent_ = glm::vec3(1.0f, 0.0f, 0.0f);

    gui.captureWASDUPDOWN(GLFW_KEY_W, GLFW_PRESS);
    gui.update(1.0 / 30.0);

    // Eye should wrap to ~45.0f
    EXPECT_LT(gui.eye_.z, 50.0f);
}

TEST_F(GUITest, UnknownKeyReturnsCorrectly) {
    GUI gui(window, pn);
    bool result = gui.captureWASDUPDOWN(999, GLFW_PRESS);
    EXPECT_FALSE(result);
}

TEST_F(GUITest, MouseMovementVerySmallDelta) {
    GUI gui(window, pn);
    gui.mousePosCallback(0, 0);
    gui.current_x_ = 100.0f;
    gui.current_y_ = 100.0f;

    // Very small movement should be ignored
    gui.mousePosCallback(100.0, 100.0);

    EXPECT_FLOAT_EQ(gui.current_x_, 100.0f);
}

TEST_F(GUITest, DestructorDoesNotCrash) {
    GUI* gui = new GUI(window, pn);
    EXPECT_NO_THROW(delete gui);
}

TEST_F(GUITest, F3KeyTogglesDebugOverlayOnlyOnPress) {
    GUI gui(window, pn);
    EXPECT_FALSE(gui.debug_overlay_visible);

    gui.keyCallback(GLFW_KEY_F3, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);
    EXPECT_TRUE(gui.debug_overlay_visible);
    EXPECT_STREQ(gui.last_key_name, "F3");

    gui.keyCallback(GLFW_KEY_F3, 0, GLFW_REPEAT, 0);
    EXPECT_TRUE(gui.debug_overlay_visible);

    gui.keyCallback(GLFW_KEY_F3, 0, GLFW_RELEASE, 0);
    EXPECT_TRUE(gui.debug_overlay_visible);

    gui.keyCallback(GLFW_KEY_F3, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);
    EXPECT_FALSE(gui.debug_overlay_visible);
}

TEST_F(GUITest, JKeyRequestsScreenshotOnRelease) {
    GUI gui(window, pn);
    EXPECT_FALSE(gui.screenshot_requested);

    gui.keyCallback(GLFW_KEY_J, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);
    EXPECT_FALSE(gui.screenshot_requested);
    EXPECT_STREQ(gui.last_key_name, "J");

    gui.keyCallback(GLFW_KEY_J, 0, GLFW_RELEASE, 0);
    EXPECT_TRUE(gui.screenshot_requested);
}

TEST_F(GUITest, CollisionUpdatesBlockedMoveTelemetry) {
    for (int key : {GLFW_KEY_W, GLFW_KEY_S, GLFW_KEY_A, GLFW_KEY_D}) {
        GUI gui(window, pn);
        faceWall(gui, key);
        gui.keyCallback(key, 0, GLFW_PRESS, 0);
        gui.update(1.0 / 30.0);
        EXPECT_TRUE(gui.last_move_blocked) << key;
        EXPECT_EQ(gui.blocked_move_count, 1u);
        EXPECT_NEAR(glm::length(gui.getDisplacement()), 0, 1e-6);
        gui.eye_.y = 80;
        gui.update(1.0 / 30.0);
        EXPECT_FALSE(gui.last_move_blocked);
    }
}

TEST_F(GUITest, RecordsLastKeyNameForAllMappedAndUnknownKeys) {
    GUI gui(window, pn);
    const std::pair<int, const char*> cases[] = {
        {GLFW_KEY_UP, "UP"},
        {GLFW_KEY_DOWN, "DOWN"},
        {GLFW_KEY_LEFT, "LEFT"},
        {GLFW_KEY_RIGHT, "RIGHT"},
        {GLFW_KEY_LEFT_BRACKET, "["},
        {GLFW_KEY_RIGHT_BRACKET, "]"},
        {GLFW_KEY_SPACE, "SPACE"},
        {GLFW_KEY_C, "C"},
        {GLFW_KEY_T, "T"},
        {999, "OTHER"},
    };
    for (const auto& entry : cases) {
        gui.keyCallback(entry.first, 0, GLFW_PRESS, 0);
        gui.update(1.0 / 30.0);
        EXPECT_STREQ(gui.last_key_name, entry.second);
    }
}

// Every base tile must remain sealed, including tiles in front of the camera.
TEST_F(GUITest, TerrainBaseHasNoHolesWhenLookingAcrossPlatformEdge) {
    GUI gui(window, pn);
    gui.eye_ = glm::vec3(47.5f, 12.5f, 47.5f);
    for (const glm::vec3 look : {glm::vec3(0, -0.5f, -1), glm::vec3(1, -0.5f, 0),
                                glm::vec3(0, -0.5f, 1), glm::vec3(-1, -0.5f, 0)}) {
        gui.look_ = glm::normalize(look);
        std::vector<glm::vec4> vertices;
        std::vector<glm::uvec3> faces;
        create_floor(vertices, faces, glm::vec3(0), pn);
        int base_top_triangles = 0;
        for (const auto face : faces) {
            const auto a = vertices[face.x], b = vertices[face.y], c = vertices[face.z];
            if (a.y == 5 && b.y == 5 && c.y == 5 &&
                glm::cross(glm::vec3(b-a), glm::vec3(c-a)).y > 0)
                ++base_top_triangles;
        }
        EXPECT_EQ(base_top_triangles, 20 * 20 * 2);
    }
}

TEST_F(GUITest, LookingUpAndDownDoesNotRemoveWorldGeometry) {
    GUI gui(window, pn);
    gui.eye_ = glm::vec3(50.0f, 65.0f, 50.0f);
    std::vector<glm::vec4> reference_vertices, vertices;
    std::vector<glm::uvec3> reference_faces, faces;
    const glm::vec3 displacement(0);
    create_floor(reference_vertices, reference_faces, displacement, pn);
    for (float pitch : {-89.0f, -45.0f, 0.0f, 20.0f, 45.0f, 89.0f}) {
        gui.look_ = glm::vec3(0, sin(glm::radians(pitch)), -cos(glm::radians(pitch)));
        create_floor(vertices, faces, displacement, pn);
        EXPECT_TRUE(vertices == reference_vertices) << "pitch=" << pitch;
        EXPECT_TRUE(faces == reference_faces) << "pitch=" << pitch;
        EXPECT_EQ(terrain_mesh_fingerprint(vertices, faces),
                  terrain_mesh_fingerprint(reference_vertices, reference_faces));
        for (const auto face : faces) {
            ASSERT_LT(face.x, vertices.size());
            ASSERT_LT(face.y, vertices.size());
            ASSERT_LT(face.z, vertices.size());
        }
    }
}

TEST_F(GUITest, TerrainFingerprintDetectsGeometryChanges) {
    std::vector<glm::vec4> vertices{glm::vec4(0, 0, 0, 1), glm::vec4(5, 0, 0, 1), glm::vec4(0, 5, 0, 1)};
    std::vector<glm::uvec3> faces{glm::uvec3(0, 1, 2)};
    const auto original = terrain_mesh_fingerprint(vertices, faces);
    vertices[0].x = 5;
    EXPECT_NE(original, terrain_mesh_fingerprint(vertices, faces));
    vertices[0].x = 0;
    faces[0] = glm::uvec3(0, 2, 1);
    EXPECT_NE(original, terrain_mesh_fingerprint(vertices, faces));
}

TEST_F(GUITest, HorizontalWalkingSpeedDoesNotDependOnPitch) {
    for (int key : {GLFW_KEY_W, GLFW_KEY_S}) {
        for (float pitch : {-89.0f, -60.0f, 0.0f, 60.0f, 89.0f}) {
            GUI gui(window, pn);
            gui.eye_ = glm::vec3(47.5f, 65.0f, 47.5f);
            const float p = glm::radians(pitch);
            gui.look_ = glm::vec3(-cos(p) / sqrt(2.0f), sin(p), -cos(p) / sqrt(2.0f));
            gui.keyCallback(key, 0, GLFW_PRESS, 0);
            gui.update(1.0 / 30.0);
            const auto travel = gui.getDisplacement();
            const double sign = key == GLFW_KEY_W ? -1.0 : 1.0;
            EXPECT_NEAR(travel.x, sign * gui.zoom_speed_ / sqrt(2.0), 1e-6) << pitch;
            EXPECT_NEAR(travel.z, sign * gui.zoom_speed_ / sqrt(2.0), 1e-6) << pitch;
            EXPECT_DOUBLE_EQ(travel.y, 0.0);
            EXPECT_LT(gui.eye_.y, 65.0f); // Gravity is independent of viewing pitch.
        }
    }
}

TEST_F(GUITest, ExactlyVerticalLookKeepsWalkingAlongYaw) {
    GUI gui(window, pn);
    gui.eye_ = glm::vec3(47.5f, 65.0f, 47.5f);
    gui.yaw = 90.0f;
    gui.look_ = glm::vec3(0, -1, 0);
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);
    EXPECT_NEAR(gui.getDisplacement().x, -gui.zoom_speed_, 1e-6);
    EXPECT_NEAR(gui.getDisplacement().z, 0, 1e-6);
    EXPECT_DOUBLE_EQ(gui.getDisplacement().y, 0);
}

TEST_F(GUITest, OrbitMovementMovesCameraWithoutChangingWorld) {
    GUI gui(window, pn);
    gui.keyCallback(GLFW_KEY_C, 0, GLFW_PRESS, 0);
    gui.look_ = {0, -0.8f, -0.6f};
    gui.updateMatrices();
    const auto before = gui.eye_ + gui.getWorldOrigin();
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    gui.update(1.0 / 30.0);
    const auto after = gui.eye_ + gui.getWorldOrigin();
    EXPECT_NEAR(after.x - before.x, 0, 1e-4);
    EXPECT_NEAR(after.y - before.y, -0.4, 1e-4);
    EXPECT_NEAR(after.z - before.z, -0.3, 1e-4);
    EXPECT_TRUE(gui.getDisplacement() == glm::dvec3(0));
}

TEST_F(GUITest, OrbitSpaceAndUpRiseIndependently) {
    GUI gui(window, pn);
    gui.keyCallback(GLFW_KEY_C, 0, GLFW_PRESS, 0);
    gui.keyCallback(GLFW_KEY_UP, 0, GLFW_PRESS, 0);
    gui.keyCallback(GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    gui.keyCallback(GLFW_KEY_SPACE, 0, GLFW_RELEASE, 0);
    float before = gui.center_.y;
    gui.update(0.1);
    EXPECT_GT(gui.center_.y, before) << "Up is still held after Space is released";

    gui.keyCallback(GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    gui.keyCallback(GLFW_KEY_UP, 0, GLFW_RELEASE, 0);
    before = gui.center_.y;
    gui.update(0.1);
    EXPECT_GT(gui.center_.y, before) << "Space is still held after Up is released";

    gui.keyCallback(GLFW_KEY_SPACE, 0, GLFW_RELEASE, 0);
    before = gui.center_.y;
    gui.update(0.1);
    EXPECT_FLOAT_EQ(gui.center_.y, before);
}

TEST_F(GUITest, CloudMeshDoesNotRenderFacesInsideConnectedClouds) {
    GUI gui(window, pn);
    std::vector<glm::vec4> vertices;
    std::vector<glm::uvec3> faces;
    create_clouds(vertices, faces, glm::vec3(0), pn);
    ASSERT_FALSE(faces.empty());
    std::set<std::tuple<int, int, int>> occupied;
    for (std::size_t i = 0; i < vertices.size(); i += 8) {
        const auto origin = vertices[i];
        occupied.emplace(int(origin.x), int(origin.y), int(origin.z));
    }
    std::size_t expected_faces = 0;
    const int neighbors[6][3] = {{0,0,-5}, {0,0,5}, {0,5,0}, {0,-5,0}, {5,0,0}, {-5,0,0}};
    for (const auto& cell : occupied) {
        for (const auto& n : neighbors) {
            if (!occupied.count({std::get<0>(cell) + n[0], std::get<1>(cell) + n[1], std::get<2>(cell) + n[2]}))
                expected_faces += 2;
        }
    }
    EXPECT_EQ(faces.size(), expected_faces);
    std::size_t internal_faces = 0;
    for (auto face : faces) {
        ASSERT_LT(face.x, vertices.size());
        ASSERT_LT(face.y, vertices.size());
        ASSERT_LT(face.z, vertices.size());
        const auto a = vertices[face.x], b = vertices[face.y], c = vertices[face.z];
        const auto normal = glm::normalize(glm::cross(glm::vec3(b-a), glm::vec3(c-a)));
        const auto neighbor = vertices[(face.x / 8) * 8] + glm::vec4(normal * kTileLen, 0);
        internal_faces += occupied.count({int(neighbor.x), int(neighbor.y), int(neighbor.z)});
    }
    EXPECT_EQ(internal_faces, 0u);
    gui.look_ = glm::vec3(0, 1, 0);
    std::vector<glm::vec4> turned_vertices;
    std::vector<glm::uvec3> turned_faces;
    create_clouds(turned_vertices, turned_faces, glm::vec3(0), pn);
    EXPECT_TRUE(vertices == turned_vertices);
    EXPECT_TRUE(faces == turned_faces);
}

TEST(CloudFrustumTest, IncludesScreenEdgesAndUsesHorizontalAspectRatio) {
    const auto wide = extract_frustum_planes(glm::perspective(glm::radians(45.0f), 2.5f, .1f, 1000.0f));
    const auto square = extract_frustum_planes(glm::perspective(glm::radians(45.0f), 1.0f, .1f, 1000.0f));
    EXPECT_TRUE(intersects_frustum(wide, {7,-.5f,-10}, {8,.5f,-9}));
    EXPECT_FALSE(intersects_frustum(square, {7,-.5f,-10}, {8,.5f,-9}));
    EXPECT_TRUE(intersects_frustum(square, {-100,-100,-10}, {100,100,-9}));
    EXPECT_TRUE(intersects_frustum(square, {3,-.5f,-10}, {5,.5f,-9}));
    EXPECT_FALSE(intersects_frustum(square, {20,-.5f,-10}, {25,.5f,-9}));
}

TEST(CloudFrustumTest, HandlesNearFarAndBehindCamera) {
    const auto planes = extract_frustum_planes(glm::perspective(glm::radians(45.0f), 1.0f, .1f, 1000.0f));
    EXPECT_TRUE(intersects_frustum(planes, {-.01f,-.01f,-.15f}, {.01f,.01f,-.05f}));
    EXPECT_FALSE(intersects_frustum(planes, {-.01f,-.01f,-.05f}, {.01f,.01f,-.01f}));
    EXPECT_FALSE(intersects_frustum(planes, {-1,-1,10}, {1,1,15}));
    EXPECT_FALSE(intersects_frustum(planes, {-1,-1,-1100}, {1,1,-1050}));
}

TEST_F(GUITest, CloudBatchesPreserveEverySurfaceAndEncloseTheirTriangles) {
    std::vector<glm::vec4> vertices;
    std::vector<glm::uvec3> faces;
    create_clouds(vertices, faces, glm::vec3(0), pn);
    auto original = faces;
    const auto batches = batch_cloud_faces(vertices, faces);
    ASSERT_FALSE(batches.empty());
    EXPECT_LT(batches.size(), 1000u);
    auto less = [](const glm::uvec3& a, const glm::uvec3& b) {
        return std::tie(a.x, a.y, a.z) < std::tie(b.x, b.y, b.z);
    };
    auto sorted = faces;
    std::sort(original.begin(), original.end(), less);
    std::sort(sorted.begin(), sorted.end(), less);
    EXPECT_TRUE(original == sorted);
    std::size_t next = 0;
    for (const auto& batch : batches) {
        EXPECT_EQ(batch.first_triangle, next);
        for (std::size_t i = next; i < next + batch.triangle_count; ++i) {
            for (int corner = 0; corner < 3; ++corner) {
                const auto v = glm::vec3(vertices[faces[i][corner]]);
                EXPECT_TRUE(glm::all(glm::greaterThanEqual(v, batch.minimum)));
                EXPECT_TRUE(glm::all(glm::lessThanEqual(v, batch.maximum)));
            }
        }
        next += batch.triangle_count;
    }
    EXPECT_EQ(next, faces.size());
}

TEST_F(GUITest, CloudBatchCullingKeepsAllVisibleCubesAcrossTurnsAndWorldShifts) {
    std::vector<glm::vec4> vertices;
    std::vector<glm::uvec3> faces;
    create_clouds(vertices, faces, glm::vec3(0), pn);
    const auto batches = batch_cloud_faces(vertices, faces);
    std::vector<MeshBatch> visible;
    const auto projection = glm::perspective(glm::radians(45.0f), 4.0f/3.0f, .1f, 1000.0f);
    const glm::vec3 eye(50,65,50);
    for (const auto origin : {glm::vec3(0), glm::vec3(-100,0,200)}) {
        for (const auto look : {glm::vec3(0,1,-.2f), glm::vec3(1,1,0), glm::vec3(0,-1,-.2f)}) {
            const auto clip = projection * glm::lookAt(eye, eye + look, glm::vec3(0,0,1)) *
                              glm::translate(glm::mat4(1), -origin);
            cull_mesh_batches(batches, clip, visible);
            if (look.y < 0) EXPECT_TRUE(visible.empty());
            else {
                EXPECT_FALSE(visible.empty());
                EXPECT_LT(visible.size(), batches.size());
            }
            const auto planes = extract_frustum_planes(clip);
            for (const auto& batch : batches) {
                const bool drawn = std::any_of(visible.begin(), visible.end(), [&](const MeshBatch& b) {
                    return b.first_triangle == batch.first_triangle;
                });
                if (drawn) continue;
                for (std::size_t i = batch.first_triangle; i < batch.first_triangle + batch.triangle_count; ++i) {
                    const auto cell = glm::vec3(vertices[(faces[i].x / 8) * 8]);
                    ASSERT_FALSE(intersects_frustum(planes, cell, cell + glm::vec3(kTileLen)));
                }
            }
        }
    }
}

TEST(CloudFrustumTest, EmptyCloudMeshHasNoDrawBatches) {
    std::vector<glm::uvec3> faces;
    const auto batches = batch_cloud_faces({}, faces);
    std::vector<MeshBatch> visible;
    cull_mesh_batches(batches, glm::mat4(1), visible);
    EXPECT_TRUE(visible.empty());
}

namespace {
void expect_batch_contains_triangles(const TerrainMeshCache& terrain, const MeshBatch& batch)
{
    for (std::size_t i = batch.first_triangle; i < batch.first_triangle + batch.triangle_count; ++i) {
        for (int corner = 0; corner < 3; ++corner) {
            const auto vertex = glm::vec3(terrain.vertices()[terrain.faces()[i][corner]]);
            EXPECT_TRUE(glm::all(glm::greaterThanEqual(vertex, batch.minimum)));
            EXPECT_TRUE(glm::all(glm::lessThanEqual(vertex, batch.maximum)));
        }
    }
}
}

TEST_F(GUITest, TerrainBatchesCoverEveryTriangleWithoutChangingTheMesh) {
    TerrainMeshCache terrain(pn);
    for (const auto origin : {glm::vec3(0), glm::vec3(-100,0,200)}) {
        ASSERT_TRUE(terrain.update(origin));
        std::vector<glm::vec4> original_vertices;
        std::vector<glm::uvec3> original_faces;
        create_floor(original_vertices, original_faces, origin, pn);
        EXPECT_TRUE(terrain.vertices() == original_vertices);
        EXPECT_TRUE(terrain.faces() == original_faces);
        std::size_t next_triangle = 0;
        for (const auto& batch : terrain.batches()) {
            ASSERT_EQ(batch.first_triangle, next_triangle);
            ASSERT_GT(batch.triangle_count, 0u);
            expect_batch_contains_triangles(terrain, batch);
            next_triangle += batch.triangle_count;
        }
        EXPECT_EQ(next_triangle, terrain.faces().size());
        EXPECT_FALSE(terrain.update(origin));
    }
}

TEST_F(GUITest, TerrainCullingRejectsSkyAndKeepsGroundAcrossTurnsAndWorldShifts) {
    TerrainMeshCache terrain(pn);
    std::vector<MeshBatch> visible;
    const auto projection = glm::perspective(glm::radians(45.0f), 4.0f/3.0f, .1f, 1000.0f);
    const glm::vec3 eye(47.5f,58.1f,47.5f);
    for (const auto origin : {glm::vec3(0), glm::vec3(-100,0,200)}) {
        terrain.update(origin);
        const auto fingerprint = terrain.fingerprint();
        cull_mesh_batches(terrain.batches(), projection * glm::lookAt(eye, eye + glm::vec3(0,1,-.05f),
                          glm::vec3(0,1,0)), visible);
        EXPECT_TRUE(visible.empty());
        for (const auto look : {glm::vec3(0,-1,-.05f), glm::vec3(1,-.5f,0),
                               glm::vec3(0,-.5f,1), glm::vec3(-1,-.5f,0), glm::vec3(0,-.5f,-1)}) {
            cull_mesh_batches(terrain.batches(), projection * glm::lookAt(eye, eye + look, glm::vec3(0,1,0)), visible);
            EXPECT_FALSE(visible.empty());
            EXPECT_LT(visible.size(), terrain.batches().size());
        }
        EXPECT_EQ(terrain.fingerprint(), fingerprint);
    }
}

TEST_F(GUITest, FirstMouseSampleDoesNotRotateCamera) {
    GUI gui(window, pn);
    const auto look = gui.look_;
    gui.mousePosCallback(400, 300);
    EXPECT_FLOAT_EQ(gui.yaw, 0);
    EXPECT_FLOAT_EQ(gui.pitch, 0);
    EXPECT_TRUE(gui.look_ == look);
}

TEST_F(GUITest, ReleasingMovementKeysDoesNotMovePlayer) {
    for (int key : {GLFW_KEY_W, GLFW_KEY_S, GLFW_KEY_A, GLFW_KEY_D}) {
        GUI gui(window, pn);
        gui.eye_ = {47.5f, 65, 47.5f};
        gui.keyCallback(key, 0, GLFW_RELEASE, 0);
        EXPECT_TRUE(gui.getDisplacement() == glm::dvec3(0)) << key;
    }
}

TEST_F(GUITest, MouseLookKeepsRightVectorPointingRight) {
    GUI gui(window, pn);
    gui.mousePosCallback(400, 300);
    gui.mousePosCallback(410, 300);
    EXPECT_GT(glm::dot(gui.tangent_, glm::cross(gui.look_, gui.up_)), 0);
}

TEST_F(GUITest, HoldingModeKeyDoesNotToggleRepeatedly) {
    GUI gui(window, pn);
    gui.keyCallback(GLFW_KEY_C, 0, GLFW_PRESS, 0);
    ASSERT_FALSE(gui.fps_mode_);
    gui.keyCallback(GLFW_KEY_C, 0, GLFW_REPEAT, 0);
    EXPECT_FALSE(gui.fps_mode_);
}

TEST_F(GUITest, MovementAndFallDependOnElapsedTimeNotFrameRateOrKeyRepeat) {
    glm::dvec3 reference_travel(0);
    float reference_height = 0;
    for (int hz : {30, 120}) {
        GUI gui(window, pn);
        gui.eye_ = {47.5f, 200, 47.5f};
        gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
        for (int frame = 0; frame < hz; ++frame) {
            gui.keyCallback(GLFW_KEY_W, 0, GLFW_REPEAT, 0);
            gui.update(1.0 / hz);
        }
        EXPECT_NEAR(glm::length(gui.getDisplacement()), kMoveSpeed, 1e-4);
        const float terminal = kGravity / kAirDrag;
        EXPECT_NEAR(gui.eye_.y, 200 - terminal * (1 - (1 - std::exp(-kAirDrag)) / kAirDrag), 5e-3);
        EXPECT_NEAR(gui.getCurrentPlayTime(), 1, 1e-6);
        if (hz == 30) {
            reference_travel = gui.getDisplacement();
            reference_height = gui.eye_.y;
        } else {
            EXPECT_NEAR(glm::length(gui.getDisplacement() - reference_travel), 0, 1e-4);
            EXPECT_NEAR(gui.eye_.y, reference_height, 1e-3);
        }
        gui.keyCallback(GLFW_KEY_W, 0, GLFW_RELEASE, 0);
        const auto stopped = gui.getDisplacement();
        gui.update(.05);
        EXPECT_TRUE(stopped == gui.getDisplacement());
    }
}

TEST_F(GUITest, EqualOppositeHeldInputsReturnAcrossBothWorldAxes) {
    GUI gui(window, pn);
    gui.eye_ = {47.5f, 500, 47.5f};
    gui.look_ = glm::normalize(glm::vec3(-1,0,-1));
    const auto start = gui.eye_ + gui.getWorldOrigin();
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    for (int i = 0; i < 20; ++i) gui.update(.05);
    EXPECT_LT(gui.getWorldOrigin().x, 0);
    EXPECT_LT(gui.getWorldOrigin().z, 0);
    EXPECT_NEAR(glm::length(gui.getDisplacement()), kMoveSpeed, 1e-4);
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_RELEASE, 0);
    gui.keyCallback(GLFW_KEY_S, 0, GLFW_PRESS, 0);
    for (int i = 0; i < 20; ++i) gui.update(.05);
    const auto end = gui.eye_ + gui.getWorldOrigin();
    EXPECT_NEAR(end.x, start.x, 1e-4);
    EXPECT_NEAR(end.z, start.z, 1e-4);
    EXPECT_NEAR(glm::length(gui.getDisplacement()), 0, 1e-4);
}

TEST_F(GUITest, DiagonalInputDoesNotIncreaseWalkingSpeed) {
    GUI gui(window, pn);
    gui.eye_.y = 100;
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    gui.keyCallback(GLFW_KEY_D, 0, GLFW_PRESS, 0);
    gui.update(.1);
    EXPECT_NEAR(glm::length(gui.getDisplacement()), kMoveSpeed * .1, 1e-5);
    gui.resetInput();
    const auto stopped = gui.getDisplacement();
    const auto look = gui.look_;
    gui.mousePosCallback(500, 400);
    gui.update(.1);
    EXPECT_TRUE(gui.look_ == look);
    EXPECT_TRUE(stopped == gui.getDisplacement());
}

TEST_F(GUITest, OrbitReturnRestoresPlayerEvenAfterFlyingThroughTerrain) {
    GUI gui(window, pn);
    const auto player = gui.eye_;
    const auto origin = gui.getWorldOrigin();
    gui.keyCallback(GLFW_KEY_C, 0, GLFW_PRESS, 0);
    gui.mousePosCallback(400,300);
    gui.mousePosCallback(500,0);
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    gui.keyCallback(GLFW_KEY_DOWN, 0, GLFW_PRESS, 0);
    for (int i=0;i<60;++i) gui.update(.05);
    EXPECT_FALSE(gui.eye_ == player);
    EXPECT_TRUE(gui.getDisplacement() == glm::dvec3(0));
    gui.keyCallback(GLFW_KEY_C, 0, GLFW_PRESS, 0);
    gui.update(.01);
    EXPECT_NEAR(glm::length(gui.eye_ - player), 0, 1e-4);
    EXPECT_TRUE(gui.getWorldOrigin() == origin);
    EXPECT_FALSE(gui.feet_above_ground);
    EXPECT_FLOAT_EQ(gui.y_velocity, 0);
}

TEST_F(GUITest, JumpHasConsistentArcAndLandsOnRenderedSurface) {
    for (int hz : {30,120}) {
        GUI gui(window, pn);
        const float ground = terrain_surface_height(gui.eye_ + gui.getWorldOrigin(), pn);
        EXPECT_FLOAT_EQ(gui.eye_.y, ground + kPlayerEyeHeight);
        const float takeoff = gui.eye_.y;
        gui.keyCallback(GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
        gui.keyCallback(GLFW_KEY_SPACE, 0, GLFW_RELEASE, 0);
        for (int i=0;i<hz/2;++i) gui.update(1.0 / hz);
        const float terminal = kGravity / kAirDrag;
        const float expected = (kJumpSpeed + terminal) / kAirDrag * (1 - std::exp(-kAirDrag * .5f)) - terminal * .5f;
        EXPECT_NEAR(gui.eye_.y, takeoff + expected, .005);
        EXPECT_TRUE(gui.feet_above_ground);
        for (int i=0;i<hz*2;++i) gui.update(1.0 / hz);
        EXPECT_FLOAT_EQ(gui.eye_.y, takeoff);
        EXPECT_FALSE(gui.feet_above_ground);
        EXPECT_FLOAT_EQ(gui.y_velocity, 0);
    }
}

TEST_F(GUITest, TerrainCacheRebuildsOnlyWhenSampledCellChanges) {
    TerrainMeshCache mesh(pn);
    ASSERT_TRUE(mesh.update({0,0,0}));
    const auto fingerprint = mesh.fingerprint();
    EXPECT_FALSE(mesh.update({4.9f,0,4.9f}));
    EXPECT_EQ(mesh.fingerprint(), fingerprint);
    EXPECT_TRUE(mesh.update({5,0,0}));
    std::vector<glm::vec4> vertices;
    std::vector<glm::uvec3> faces;
    create_floor(vertices, faces, {5,0,0}, pn);
    EXPECT_TRUE(vertices == mesh.vertices());
    EXPECT_TRUE(faces == mesh.faces());
    for (std::size_t i=0;i<vertices.size();i+=8) {
        EXPECT_TRUE(terrain_cell_solid(glm::vec3(vertices[i]) + glm::vec3(5,0,0), pn));
    }
    EXPECT_TRUE(mesh.update({0,0,0}));
    EXPECT_EQ(mesh.fingerprint(), fingerprint);
}

TEST_F(GUITest, F4TogglesCompactOverlayOnlyOnPress) {
    GUI gui(window, pn);
    EXPECT_TRUE(gui.debug_overlay_compact);
    gui.keyCallback(GLFW_KEY_F4, 0, GLFW_PRESS, 0);
    EXPECT_FALSE(gui.debug_overlay_compact);
    gui.keyCallback(GLFW_KEY_F4, 0, GLFW_REPEAT, 0);
    gui.keyCallback(GLFW_KEY_F4, 0, GLFW_RELEASE, 0);
    EXPECT_FALSE(gui.debug_overlay_compact);
}

TEST_F(GUITest, OrbitCameraCarriesTerrainWindowSoItNeverLeavesGeneratedLand) {
    GUI gui(window, pn);
    gui.keyCallback(GLFW_KEY_C, 0, GLFW_PRESS, 0);
    gui.look_ = {0.6f, 0, -0.8f};
    gui.updateMatrices();
    const glm::vec3 start = gui.eye_ + gui.getWorldOrigin();
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    for (int i = 0; i < 200; ++i) {
        gui.update(.05);
        // Generated terrain spans local [0, 100) on X/Z; the camera stays near its middle.
        EXPECT_GE(gui.eye_.x, 45.0f);
        EXPECT_LT(gui.eye_.x, 50.0f);
        EXPECT_GE(gui.eye_.z, 45.0f);
        EXPECT_LT(gui.eye_.z, 50.0f);
    }
    const glm::vec3 travelled = gui.eye_ + gui.getWorldOrigin() - start;
    EXPECT_NEAR(travelled.x, kMoveSpeed * 10 * 0.6f, .01f);
    EXPECT_NEAR(travelled.z, -kMoveSpeed * 10 * 0.8f, .01f);
    EXPECT_TRUE(gui.getDisplacement() == glm::dvec3(0));
}

namespace {
// Finds a spot where the player stands on solid ground with a free two-block column,
// then calls `accept` with the standing cell (the cell the feet occupy).
template <typename Accept>
bool findStandingCell(PerlinNoise* pn, Accept accept) {
    for (float y = 5; y < 35; y += kTileLen)
        for (float x = 10; x < 90; x += kTileLen)
            for (float z = 10; z < 90; z += kTileLen) {
                const glm::vec3 cell(x, y, z);
                const glm::vec3 up(0, kTileLen, 0);
                if (terrain_cell_solid(cell - up, pn) && !terrain_cell_solid(cell, pn) &&
                    !terrain_cell_solid(cell + up, pn) && accept(cell))
                    return true;
            }
    return false;
}
} // namespace

TEST_F(GUITest, PlayerIsMemecraftSizedAndCanStandInATwoBlockGap) {
    EXPECT_FLOAT_EQ(kPlayerHeight, 9.0f);
    EXPECT_FLOAT_EQ(kPlayerEyeHeight, 8.1f);
    EXPECT_FLOAT_EQ(kPlayerWidth, 3.0f);
    GUI gui(window, pn);
    EXPECT_GT(gui.eye_.y - gui.getGroundHeight(), kTileLen);
    EXPECT_LT(kPlayerHeight, 2 * kTileLen);
}

TEST_F(GUITest, OneBlockWallBlocksFeetEvenWhenHeadIsClear) {
    const glm::vec3 north(0, 0, -kTileLen), up(0, kTileLen, 0);
    glm::vec3 stand;
    ASSERT_TRUE(findStandingCell(pn, [&](const glm::vec3& c) {
        stand = c;
        return terrain_cell_solid(c + north, pn) && !terrain_cell_solid(c + north + up, pn);
    }));
    GUI gui(window, pn);
    gui.eye_ = stand + glm::vec3(2.5f, kPlayerEyeHeight, kPlayerWidth / 2 + .01f);
    gui.update(.01);
    const auto before = gui.getDisplacement();
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    for (int i = 0; i < 10; ++i) gui.update(.05);
    EXPECT_NEAR(gui.getDisplacement().z, before.z, 1e-4);
    EXPECT_GT(gui.blocked_move_count, 0u);
    EXPECT_FLOAT_EQ(gui.eye_.y, stand.y + kPlayerEyeHeight);
}

TEST_F(GUITest, JumpClearsOneBlockButHeadStopsAtCeiling) {
    GUI open(window, pn);
    const float takeoff = open.eye_.y;
    float peak = takeoff;
    open.keyCallback(GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    for (int i = 0; i < 240; ++i) { open.update(1.0 / 120); peak = std::max(peak, open.eye_.y); }
    EXPECT_NEAR(peak - takeoff, 1.2522f * kTileLen, .02f);
    EXPECT_GT(peak - takeoff, kTileLen);

    const glm::vec3 up(0, kTileLen, 0);
    glm::vec3 stand;
    ASSERT_TRUE(findStandingCell(pn, [&](const glm::vec3& c) {
        stand = c;
        return terrain_cell_solid(c + 2.0f * up, pn);
    }));
    GUI gui(window, pn);
    gui.eye_ = stand + glm::vec3(2.5f, kPlayerEyeHeight, 2.5f);
    gui.update(.01);
    const float ceiling = stand.y + 2 * kTileLen;
    gui.keyCallback(GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    for (int i = 0; i < 240; ++i) {
        gui.update(1.0 / 120);
        EXPECT_LE(gui.eye_.y + kPlayerHeight - kPlayerEyeHeight, ceiling + 1e-3f);
    }
    EXPECT_FLOAT_EQ(gui.eye_.y, stand.y + kPlayerEyeHeight);
}

TEST_F(GUITest, OverhangAtHeadOrTorsoHeightBlocksEvenWhenFeetAreClear) {
    const glm::vec3 north(0, 0, -kTileLen), up(0, kTileLen, 0);
    glm::vec3 stand;
    ASSERT_TRUE(findStandingCell(pn, [&](const glm::vec3& c) {
        stand = c;
        return !terrain_cell_solid(c + north, pn) && terrain_cell_solid(c + north + up, pn);
    }));
    GUI gui(window, pn);
    gui.eye_ = stand + glm::vec3(2.5f, kPlayerEyeHeight, kPlayerWidth / 2 + .01f);
    gui.update(.01);
    const auto before = gui.getDisplacement();
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    for (int i = 0; i < 10; ++i) gui.update(.05);
    EXPECT_NEAR(gui.getDisplacement().z, before.z, 1e-4);
    EXPECT_GT(gui.blocked_move_count, 0u);
}

TEST_F(GUITest, VerticalPhysicsMatchesMemecraftTiming) {
    // Memecraft: jump apex 0.30 s, back on flat ground after ~0.60 s; 10-block fall in ~0.90 s;
    // terminal speed 78.4 blocks/s.
    GUI jump(window, pn);
    const float takeoff = jump.eye_.y;
    jump.keyCallback(GLFW_KEY_SPACE, 0, GLFW_PRESS, 0);
    float peak = takeoff, peak_time = 0, land_time = 0;
    for (int i = 1; i <= 240 && land_time == 0; ++i) {
        jump.update(1.0 / 240);
        if (jump.eye_.y > peak) { peak = jump.eye_.y; peak_time = i / 240.0f; }
        if (i > 10 && !jump.feet_above_ground) land_time = i / 240.0f;
    }
    EXPECT_NEAR(peak_time, 0.30f, 0.01f);
    EXPECT_NEAR(land_time, 0.61f, 0.02f);

    GUI fall(window, pn);
    fall.eye_.y += 10 * kTileLen;
    const float top = fall.eye_.y;
    float fall_time = 0;
    for (int i = 1; i <= 480 && fall_time == 0; ++i) {
        fall.update(1.0 / 240);
        if (fall.eye_.y <= top - 10 * kTileLen + 1e-3f) fall_time = i / 240.0f;
    }
    EXPECT_NEAR(fall_time, 0.91f, 0.02f);
    EXPECT_NEAR(kGravity / kAirDrag / kTileLen, 78.4f, 0.1f);
}

TEST(TerrainRenderingTest, FlatMeshPreservesSurfacePositionsAndOutwardLightingNormals) {
    const std::vector<glm::vec4> vertices = {{0,0,0,1}, {5,0,0,1}, {0,0,5,1}, {0,5,0,1}};
    const std::vector<glm::uvec3> faces = {{0,2,1}, {0,3,2}};
    std::vector<glm::vec4> positions;
    std::vector<glm::vec3> normals;
    create_flat_shaded_mesh(vertices, faces, positions, normals);
    ASSERT_EQ(positions.size(), 6u);
    ASSERT_EQ(normals.size(), 6u);
    for (int i = 0; i < 3; ++i) {
        EXPECT_TRUE(positions[i] == vertices[faces[0][i]]);
        EXPECT_TRUE(normals[i] == glm::vec3(0,1,0));
        EXPECT_TRUE(positions[i+3] == vertices[faces[1][i]]);
        EXPECT_TRUE(normals[i+3] == glm::vec3(1,0,0));
    }
    create_flat_shaded_mesh({}, {}, positions, normals);
    EXPECT_TRUE(positions.empty());
    EXPECT_TRUE(normals.empty());
}

TEST_F(GUITest, BenchmarkIsOptInAndLeavesNormalInputUntouched) {
    char program[] = "memecraft";
    char* args[] = {program};
    PerformanceRun run(1, args);
    GUI gui(window, pn);
    gui.keyCallback(GLFW_KEY_W, 0, GLFW_PRESS, 0);
    run.input(gui);
    run.record(1, 0, 0, 0, {});
    EXPECT_FALSE(run.enabled());
    EXPECT_FALSE(run.complete());
    EXPECT_FALSE(run.capture());
    EXPECT_TRUE(gui.held_[0]);
}

TEST(BenchmarkOptionsTest, ReportsMissingPathAndUnwritableOutput) {
    char program[] = "memecraft";
    char benchmark[] = "--benchmark";
    char empty[] = "";
    char* missing[] = {program, benchmark};
    char* unwritable[] = {program, benchmark, empty};
    EXPECT_THROW(PerformanceRun(2, missing), BenchmarkError);
    EXPECT_THROW(PerformanceRun(3, unwritable), BenchmarkError);
}

TEST_F(GUITest, BenchmarkWritesCompleteMovementRouteAndCapturesDiagnosticFrames) {
    char program[] = "memecraft";
    char benchmark[] = "--benchmark";
    char profile[] = "--profile-render";
    char path[] = "performance-route-test.csv";
    char* args[] = {program, profile, benchmark, path};
    int captures = 0;
    {
        PerformanceRun run(4, args);
        GUI gui(window, pn);
        EXPECT_TRUE(run.profile());
        for (int frame = 0; frame < 660; ++frame) {
            run.input(gui);
            gui.update(1.0 / 60.0);
            if (run.capture()) {
                ++captures;
                EXPECT_NE(run.capturePath().find(".jpg"), std::string::npos);
            }
            EXPECT_FALSE(run.complete());
            run.record(12, 1, 2, 3, {});
        }
        EXPECT_TRUE(run.complete());
        EXPECT_EQ(captures, 3);
        EXPECT_GT(glm::length(gui.getDisplacement()), 20);
    }
    std::ifstream csv(path);
    std::string line;
    int lines = 0;
    while (std::getline(csv, line)) ++lines;
    EXPECT_EQ(lines, 601);
    csv.close();
    std::remove(path);
}

TEST_F(GUITest, CullingRouteCapturesEveryPoseAndExercisesCornerAndShiftedSky) {
    std::array<std::string, 5> arguments = {{
        "memecraft", "--benchmark", "culling-route-test.csv", "--culling-route", "--profile-render"
    }};
    std::array<char*, 5> args{};
    for (std::size_t i = 0; i < arguments.size(); ++i) args[i] = &arguments[i][0];
    {
        PerformanceRun run(static_cast<int>(args.size()), args.data());
        PerlinNoise game_noise(3000);
        GUI gui(window, &game_noise);
        int captures = 0;
        for (int frame = 0; frame < 660; ++frame) {
            run.input(gui);
            gui.update(1.0 / 60.0);
            if (run.capture()) ++captures;
            if (frame == 480) {
                EXPECT_TRUE(gui.getEyePos() + gui.getWorldOrigin() == glm::vec3(32.5f,17.5f,72.5f));
                EXPECT_FALSE(terrain_cell_solid({30,15,70}, &game_noise));
                EXPECT_TRUE(terrain_cell_solid({35,15,70}, &game_noise));
                EXPECT_TRUE(terrain_cell_solid({30,15,75}, &game_noise));
            }
            if (frame == 659) {
                EXPECT_GT(gui.look_.y, .99f);
                EXPECT_TRUE(gui.getWorldOrigin() == glm::vec3(-100,0,200));
            }
            run.record(0, 0, 0, 0, {});
        }
        EXPECT_TRUE(run.complete());
        EXPECT_EQ(captures, 10);
    }
    std::remove(arguments[2].c_str());
}
