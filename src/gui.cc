#include "gui.h"
#include "config.h"
#include "procedure_geometry.h"
#include <jpegio.h>
#include <iostream>
#include <algorithm>
#include <debuggl.h>
#include <glm/gtc/matrix_access.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/transform.hpp>
#include <math.h> // fmod



GUI::GUI(GLFWwindow* window, PerlinNoise *pn_, int view_width, int view_height, int preview_height)
	:window_(window), preview_height_(preview_height)
{
	glfwSetWindowUserPointer(window_, this);
	glfwSetKeyCallback(window_, KeyCallback);
	glfwSetCursorPosCallback(window_, MousePosCallback);
	glfwSetMouseButtonCallback(window_, MouseButtonCallback);
	glfwSetScrollCallback(window_, MouseScrollCallback);

	glfwGetWindowSize(window_, &window_width_, &window_height_);
	if (view_width < 0 || view_height < 0) {
		view_width_ = window_width_;
		view_height_ = window_height_;
	} else {
		view_width_ = view_width;
		view_height_ = view_height;
	}
	aspect_ = static_cast<float>(view_width_) / static_cast<float>(view_height_);
	projection_matrix_ = glm::perspective((float)(kFov * (M_PI / 180.0f)), aspect_, kNear, kFar);
    pn = pn_;
    eye_.y = terrain_surface_height(eye_, pn) + kPlayerEyeHeight;
    center_ = eye_ + camera_distance_ * look_;
}

GUI::~GUI() = default;

namespace {

// +1 when only the positive key is held, -1 for only the negative one, 0 otherwise.
float axisInput(bool positive, bool negative)
{
    if (positive == negative) return 0.0f;
    return positive ? 1.0f : -1.0f;
}

const char* keyDisplayName(int key)
{
	switch (key) {
		case GLFW_KEY_ESCAPE: return "ESC";
		case GLFW_KEY_F3: return "F3";
        case GLFW_KEY_F4: return "F4";
		case GLFW_KEY_J: return "J";
		case GLFW_KEY_W: return "W";
		case GLFW_KEY_A: return "A";
		case GLFW_KEY_S: return "S";
		case GLFW_KEY_D: return "D";
		case GLFW_KEY_C: return "C";
		case GLFW_KEY_T: return "T";
		case GLFW_KEY_LEFT: return "LEFT";
		case GLFW_KEY_RIGHT: return "RIGHT";
		case GLFW_KEY_UP: return "UP";
		case GLFW_KEY_DOWN: return "DOWN";
		case GLFW_KEY_SPACE: return "SPACE";
		case GLFW_KEY_LEFT_BRACKET: return "[";
		case GLFW_KEY_RIGHT_BRACKET: return "]";
		default: return "OTHER";
	}
}

} // namespace

void GUI::keyCallback(int key, int /*scancode*/, int action, int /*mods*/)
{

	if (action == GLFW_PRESS) {
		last_key_name = keyDisplayName(key);
	}
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window_, GL_TRUE);
		return ;
	}
	if (key == GLFW_KEY_F3) {
		if (action == GLFW_PRESS) {
			debug_overlay_visible = !debug_overlay_visible;
		}
		return;
	}
	if (key == GLFW_KEY_J && action == GLFW_RELEASE) {
		screenshot_requested = true;
		return;
	}

    if (key == GLFW_KEY_F4 && action == GLFW_PRESS) {
        debug_overlay_compact = !debug_overlay_compact;
        return;
    }
    if (captureWASDUPDOWN(key, action)) return;
    if (key == GLFW_KEY_C && action == GLFW_PRESS) toggleCameraMode();
}

void GUI::resetInput()
{
    held_.fill(false);
    mouse_initialized_ = false;
}

void GUI::mousePosCallback(double mouse_x, double mouse_y)
{
    last_x_ = current_x_;
    last_y_ = current_y_;
    current_x_ = static_cast<float>(mouse_x);
    current_y_ = static_cast<float>(window_height_ - mouse_y);
    if (!mouse_initialized_) {
        mouse_initialized_ = true;
        return;
    }
    constexpr float sensitivity = 0.2f;
    yaw = std::remainder(yaw - (current_x_ - last_x_) * sensitivity, 360.0f);
    pitch = glm::clamp(pitch + (current_y_ - last_y_) * sensitivity, -89.0f, 89.0f);
    const auto rotation = glm::rotate(glm::mat4(1), glm::radians(yaw), up_) *
        glm::rotate(glm::mat4(1), glm::radians(pitch), glm::vec3(1, 0, 0));
    look_ = glm::vec3(rotation * glm::vec4(0, 0, -1, 0));
    tangent_ = glm::normalize(glm::cross(look_, up_));
}

void GUI::mouseButtonCallback(int /*button*/, int /*action*/, int /*mods*/) const
{
}

void GUI::mouseScrollCallback(double /*dx*/, double /*dy*/) const
{
}

void GUI::updateMatrices()
{
	// Compute our view, and projection matrices.
	if (fps_mode_)
		center_ = eye_ + camera_distance_ * look_;
	else {
		eye_ = center_ - camera_distance_ * look_;
		wrapOrbitCamera();
	}

	view_matrix_ = glm::lookAt(eye_, center_, up_);

	aspect_ = static_cast<float>(view_width_) / view_height_;
	projection_matrix_ =
		glm::perspective((float)(kFov * (M_PI / 180.0f)), aspect_, kNear, kFar);
	model_matrix_ = glm::mat4(1.0f);
}

MatrixPointers GUI::getMatrixPointers() const
{
	MatrixPointers ret;
	ret.projection = &projection_matrix_;
	ret.model= &model_matrix_;
	ret.view = &view_matrix_;
	return ret;
}

float GUI::getCurrentPlayTime() const
{
	return static_cast<float>(play_time_);
}


void GUI::wrapEyePosition()
{
    for (int axis : {0, 2}) {
        const float shift = kTileLen * std::floor((eye_[axis] - 45.0f) / kTileLen);
        eye_[axis] -= shift;
        world_origin_[axis] += shift;
    }
}

// The orbit camera carries the terrain window with it, like the walking player does,
// so it never looks out over ungenerated land. Terrain is generated in world space,
// so shifting by whole cells leaves the visible world unchanged.
void GUI::wrapOrbitCamera()
{
    for (int axis : {0, 2}) {
        const float shift = kTileLen * std::floor((eye_[axis] - 45.0f) / kTileLen);
        eye_[axis] -= shift;
        center_[axis] -= shift;
        world_origin_[axis] += shift;
    }
}

bool GUI::blockedAt(const glm::vec3& eye) const
{
    const glm::vec3 lower = eye + world_origin_ - glm::vec3(kPlayerWidth / 2, kPlayerEyeHeight, kPlayerWidth / 2);
    const glm::vec3 upper = eye + world_origin_ +
        glm::vec3(kPlayerWidth / 2, kPlayerHeight - kPlayerEyeHeight, kPlayerWidth / 2);
    const auto first = glm::ivec3(glm::floor((lower + glm::vec3(.0001f)) / kTileLen));
    const auto last = glm::ivec3(glm::floor((upper - glm::vec3(.0001f)) / kTileLen));
    for (int x = first.x; x <= last.x; ++x)
        for (int y = first.y; y <= last.y; ++y)
            if (rowSolid(x, y, first.z, last.z)) return true;
    return false;
}

bool GUI::rowSolid(int x, int y, int first_z, int last_z) const
{
    for (int z = first_z; z <= last_z; ++z)
        if (cellSolid(x, y, z)) return true;
    return false;
}

bool GUI::cellSolid(int x, int y, int z) const
{
    return terrain_cell_solid(glm::vec3(x, y, z) * kTileLen, pn);
}

void GUI::applyMovement(const glm::vec3& movement)
{
    displacement_ += glm::dvec3(movement);
    eye_ += movement;
    wrapEyePosition();
}

void GUI::toggleCameraMode()
{
    resetInput();
    just_jumped = false;
    y_velocity = 0;
    if (fps_mode_) {
        player_eye_ = eye_;
        player_origin_ = world_origin_;
        center_ = eye_ + camera_distance_ * look_;
    } else {
        eye_ = player_eye_;
        world_origin_ = player_origin_;
        center_ = eye_ + camera_distance_ * look_;
    }
    fps_mode_ = !fps_mode_;
}

float GUI::getGroundHeight() const
{
    float ground = kTileLen;
    const auto position = eye_ + world_origin_;
    for (float dx : {-kPlayerWidth / 2, kPlayerWidth / 2})
        for (float dz : {-kPlayerWidth / 2, kPlayerWidth / 2})
            ground = std::max(ground, columnGroundHeight(position + glm::vec3(dx, 0, dz)));
    return ground;
}

// Top of the highest solid cell in this column that lies at or below the player's feet.
float GUI::columnGroundHeight(const glm::vec3& position) const
{
    const float feet = eye_.y - kPlayerEyeHeight + .001f;
    const auto column = glm::ivec3(glm::floor(position / kTileLen));
    for (auto y = static_cast<int>(45 / kTileLen); y >= 0; --y) {
        const auto top = static_cast<float>(y + 1) * kTileLen;
        if (top <= feet && cellSolid(column.x, y, column.z)) return top;
    }
    return kTileLen;
}

void GUI::moveVertical(float distance)
{
    const float ground = getGroundHeight() + kPlayerEyeHeight;
    glm::vec3 next = eye_ + glm::vec3(0, distance, 0);
    if (distance <= 0 && next.y <= ground) {
        eye_.y = ground;
        y_velocity = 0;
        feet_above_ground = false;
    } else if (blockedAt(next)) {
        y_velocity = 0;
    } else {
        eye_ = next;
        feet_above_ground = true;
    }
}

bool GUI::captureWASDUPDOWN(int key, int action)
{
    const std::array<int, 6> keys = {{GLFW_KEY_W, GLFW_KEY_S, GLFW_KEY_A, GLFW_KEY_D, GLFW_KEY_UP, GLFW_KEY_DOWN}};
    const auto found = std::find(keys.begin(), keys.end(), key);
    if (found != keys.end()) {
        held_[static_cast<std::size_t>(found - keys.begin())] = action != GLFW_RELEASE;
        return true;
    }
    if (key == GLFW_KEY_SPACE) {
        if (!fps_mode_) held_[6] = action != GLFW_RELEASE;
        if (action == GLFW_PRESS && fps_mode_ && !feet_above_ground) {
            just_jumped = true;
            feet_above_ground = true;
        }
        return true;
    }
    return false;
}

void GUI::update(double seconds)
{
    if (!std::isfinite(seconds) || seconds <= 0) return;
    play_time_ += seconds;
    seconds = std::min(seconds, 0.1);
    glm::vec3 forward = look_;
    if (fps_mode_) {
        forward.y = 0;
        if (glm::length(forward) < .00001f)
            forward = { -std::sin(glm::radians(yaw)), 0, -std::cos(glm::radians(yaw)) };
        forward = glm::normalize(forward);
    }
    const auto right = glm::normalize(glm::cross(forward, up_));
    glm::vec3 direction = axisInput(held_[0], held_[1]) * forward + axisInput(held_[3], held_[2]) * right;
    if (!fps_mode_) direction += axisInput(held_[4] || held_[6], held_[5]) * up_;
    if (glm::length(direction) > 1) direction = glm::normalize(direction);
    moving_forward = glm::length(direction) > 0;
    if (!fps_mode_) {
        center_ += kMoveSpeed * static_cast<float>(seconds) * direction;
        updateMatrices();
        return;
    }
    if (just_jumped) {
        y_velocity = kJumpSpeed;
        just_jumped = false;
    }
    if (moving_forward) last_move_blocked = false;
    bool blocked = false;
    const int steps = std::max(1, static_cast<int>(std::ceil(seconds * 120)));
    const auto dt = static_cast<float>(seconds / steps);
    for (int step = 0; step < steps; ++step) {
        if (stepHorizontal(kMoveSpeed * dt * direction)) blocked = true;
        stepVertical(dt);
    }
    if (blocked) {
        last_move_blocked = true;
        ++blocked_move_count;
    }
}

// Moves along X then Z, each axis independently, and reports whether either was blocked.
bool GUI::stepHorizontal(const glm::vec3& step)
{
    bool blocked = false;
    for (int axis : {0, 2}) {
        glm::vec3 movement(0);
        movement[axis] = step[axis];
        if (movement[axis] == 0) continue;
        if (blockedAt(eye_ + movement)) blocked = true;
        else applyMovement(movement);
    }
    return blocked;
}

void GUI::stepVertical(float dt)
{
    if (held_[4] || held_[5]) {
        y_velocity = 0;
        moveVertical(kMoveSpeed * dt * axisInput(held_[4], held_[5]));
        return;
    }
    // Exact solution of dv/dt = -g - k v over dt, so the arc is frame-rate independent.
    constexpr float terminal = kGravity / kAirDrag;
    const float decay = std::exp(-kAirDrag * dt);
    const float distance = (y_velocity + terminal) / kAirDrag * (1 - decay) - terminal * dt;
    y_velocity = (y_velocity + terminal) * decay - terminal;
    moveVertical(distance);
}

void GUI::KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	GUI* gui = (GUI*)glfwGetWindowUserPointer(window);
	gui->keyCallback(key, scancode, action, mods);
}

void GUI::MousePosCallback(GLFWwindow* window, double mouse_x, double mouse_y)
{
	GUI* gui = (GUI*)glfwGetWindowUserPointer(window);
	gui->mousePosCallback(mouse_x, mouse_y);
}

void GUI::MouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
	const auto* gui = static_cast<const GUI*>(glfwGetWindowUserPointer(window));
	gui->mouseButtonCallback(button, action, mods);
}

void GUI::MouseScrollCallback(GLFWwindow* window, double dx, double dy)
{
	const auto* gui = static_cast<const GUI*>(glfwGetWindowUserPointer(window));
	gui->mouseScrollCallback(dx, dy);
}
