#include "gui.h"
#include "config.h"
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
}

GUI::~GUI() = default;

void GUI::keyCallback(int key, int scancode, int action, int mods)
{
#if 0
	if (action != 2)
		std::cerr << "Key: " << key << " action: " << action << std::endl;
#endif
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window_, GL_TRUE);
		return ;
	}
	if (key == GLFW_KEY_J && action == GLFW_RELEASE) {
		//FIXME save out a screenshot using SaveJPEG
	}

	if (mods == 0 && captureWASDUPDOWN(key, action))
		return ;
	if (key == GLFW_KEY_LEFT || key == GLFW_KEY_RIGHT) {
	} else if (key == GLFW_KEY_C && action != GLFW_RELEASE) {
		fps_mode_ = !fps_mode_;
	} else if (key == GLFW_KEY_LEFT_BRACKET && action == GLFW_RELEASE) {
	} else if (key == GLFW_KEY_RIGHT_BRACKET && action == GLFW_RELEASE) {
	} else if (key == GLFW_KEY_T && action != GLFW_RELEASE) {
	}

}

void GUI::mousePosCallback(double mouse_x, double mouse_y)
{
    last_x_ = current_x_;
	last_y_ = current_y_;
	current_x_ = mouse_x;
	current_y_ = window_height_ - mouse_y;
	float delta_x = current_x_ - last_x_;
	float delta_y = current_y_ - last_y_;
    yaw -= delta_x;
    pitch = std::max(-89.0f, std::min(89.0f, pitch + delta_y));
	if (sqrt(delta_x * delta_x + delta_y * delta_y) < 1e-15)
		return;
	glm::vec3 mouse_direction = glm::normalize(glm::vec3(delta_x, delta_y, 0.0f));
	glm::vec2 mouse_start = glm::vec2(last_x_, last_y_);
	glm::vec2 mouse_end = glm::vec2(current_x_, current_y_);
	glm::uvec4 viewport = glm::uvec4(0, 0, view_width_, view_height_);

    
    pitch = std::max(-89.0f, std::min(89.0f, pitch - delta_y * 0.002f));
    yaw += delta_x * 0.002f;
    glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(yaw), glm::vec3(0.0f, 1.0f, 0.0f)) * glm::rotate(glm::mat4(1.0f), glm::radians(pitch), glm::vec3(1.0f, 0.0f, 0.0f));
    look_ = glm::vec3(rotation * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f));
    up_ = glm::vec3(0.0f, 1.0f, 0.0f);
    tangent_ = glm::normalize(glm::cross(up_, look_));
}

void GUI::mouseButtonCallback(int button, int action, int mods)
{
}

void GUI::mouseScrollCallback(double dx, double dy)
{
}

void GUI::updateMatrices()
{
	// Compute our view, and projection matrices.
	if (fps_mode_)
		center_ = eye_ + camera_distance_ * look_;
	else
		eye_ = center_ - camera_distance_ * look_;

	view_matrix_ = glm::lookAt(eye_, center_, up_);
	light_position_ = glm::vec4(eye_, 1.0f);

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
	return 0.0f;
}


void GUI::wrapEyePosition() {
	//This creates a "torus-like" world where moving off one edge teleports you to the opposite edge,
	//keeping the player always within a 5-unit cube centered at (47.5, y, 47.5).
	// For within block movement at center of world
	if (eye_[0] < 45.0f) {
		eye_[0] = (eye_[0] - 45.0f) + 50.0f;
	} else if (eye_[0] > 50.0f) {
		eye_[0] = (eye_[0] - 50.0f) + 45.0f;
	} else if (eye_[2] < 45.0f) {
		eye_[2] = (eye_[2] - 45.0f) + 50.0f;
	} else if (eye_[2] > 50.0f) {
		eye_[2] = (eye_[2] - 50.0f) + 45.0f;
	}
}

bool GUI::checkCollision(float x, float eye_y, float feet_y, float z, float d_x, float d_y, float d_z) const {
	// Legacy function - kept for compatibility with main.cc gravity code
	// negative heights mean air block
	double top_height    = pn->octaveNoise(1/30.0f * ((double) x  + kTileLen* floor(d_x/kTileLen)) + .01, 1/30.0f * ((double) eye_y  + kTileLen* floor(d_y/kTileLen))+ .01, 1/30.0f * ((double) z +kTileLen * floor(d_z/kTileLen))+ .01, 3);
	double bottom_height = pn->octaveNoise(1/30.0f * ((double) x  + kTileLen* floor(d_x/kTileLen)) + .01, 1/30.0f * ((double) feet_y + kTileLen* floor(d_y/kTileLen))+ .01, 1/30.0f * ((double) z +kTileLen * floor(d_z/kTileLen))+ .01, 3);
	return feet_y < 55.0 && (top_height > 0.0 || bottom_height > 0.0);
}

bool GUI::checkPointCollision(float x, float y, float z, const glm::dvec3& displacement) const {
	// Check if a single point in world space collides with terrain
	// Uses Perlin noise to determine if there's a solid block at this position
	double d_x = displacement[0];
	double d_y = displacement[1];
	double d_z = displacement[2];

	double height = pn->octaveNoise(
		1/30.0f * ((double) x + kTileLen * floor(d_x/kTileLen)) + .01,
		1/30.0f * ((double) y + kTileLen * floor(d_y/kTileLen)) + .01,
		1/30.0f * ((double) z + kTileLen * floor(d_z/kTileLen)) + .01,
		3
	);

	// height > 0.0 means solid block exists at this position
	return height > 0.0;
}

bool GUI::checkBoundingBoxCollision(const glm::vec3& position, const glm::dvec3& displacement) const {
	// position is the eye position (top of character)
	// Check all 8 corners of the player's bounding box

	float half_width = character_width / 2.0f;
	float feet_y = position.y - character_eye_height;
	float head_y = position.y;

	// Define the 8 corners of the bounding box
	// Bottom 4 corners (at feet level)
	glm::vec3 corners[8] = {
		// Bottom corners (feet)
		glm::vec3(position.x - half_width, feet_y, position.z - half_width),
		glm::vec3(position.x + half_width, feet_y, position.z - half_width),
		glm::vec3(position.x - half_width, feet_y, position.z + half_width),
		glm::vec3(position.x + half_width, feet_y, position.z + half_width),

		// Top corners (head/eyes)
		glm::vec3(position.x - half_width, head_y, position.z - half_width),
		glm::vec3(position.x + half_width, head_y, position.z - half_width),
		glm::vec3(position.x - half_width, head_y, position.z + half_width),
		glm::vec3(position.x + half_width, head_y, position.z + half_width),
	};

	// Also check middle points to catch blocks at waist height
	glm::vec3 middle_corners[4] = {
		glm::vec3(position.x - half_width, feet_y + character_eye_height/2.0f, position.z - half_width),
		glm::vec3(position.x + half_width, feet_y + character_eye_height/2.0f, position.z - half_width),
		glm::vec3(position.x - half_width, feet_y + character_eye_height/2.0f, position.z + half_width),
		glm::vec3(position.x + half_width, feet_y + character_eye_height/2.0f, position.z + half_width),
	};

	// Check all 8 corners
	for (int i = 0; i < 8; i++) {
		if (checkPointCollision(corners[i].x, corners[i].y, corners[i].z, displacement)) {
			return true;  // Collision detected
		}
	}

	// Check middle corners too
	for (int i = 0; i < 4; i++) {
		if (checkPointCollision(middle_corners[i].x, middle_corners[i].y, middle_corners[i].z, displacement)) {
			return true;  // Collision detected
		}
	}

	return false;  // No collision
}

void GUI::applyMovement(float speed, const glm::vec3& direction) {
	glm::vec3 movement;
	if (fps_mode_) {
		movement = speed * glm::vec3(1.0f, 0.0f, 1.0f) * direction;
	} else {
		movement = speed * direction;
	}
	displacement_ += movement;
	eye_ += movement;
	wrapEyePosition();
}

void GUI::applyVelocity(const glm::vec3& vel) {
	glm::vec3 movement = vel;
	if (fps_mode_) {
		movement = glm::vec3(vel.x, 0.0f, vel.z);  // Only apply horizontal velocity in FPS mode
	}
	displacement_ += movement;
	eye_ += movement;
	wrapEyePosition();
}

CollisionCoordinates GUI::extractCoordinates(const glm::vec3& pred_eye, const glm::vec3& pred_displacement) const {
	return {
		pred_displacement[0],
		pred_displacement[1],
		pred_displacement[2],
		kTileLen * floor(pred_eye[0]/kTileLen),
		kTileLen * floor(pred_eye[1]/kTileLen),
		kTileLen * floor((pred_eye[1] - kTileLen)/kTileLen),
		kTileLen * floor(pred_eye[2]/kTileLen)
	};
}

void GUI::updateVelocity(float delta_time)
{
    // Get current input state
    int w_state = glfwGetKey(window_, GLFW_KEY_W);
    int s_state = glfwGetKey(window_, GLFW_KEY_S);
    int a_state = glfwGetKey(window_, GLFW_KEY_A);
    int d_state = glfwGetKey(window_, GLFW_KEY_D);

    // Calculate desired movement direction based on input
    glm::vec3 input_direction(0.0f);

    if (w_state == GLFW_PRESS) {
        input_direction += look_;
        moving_forward = true;
    } else {
        moving_forward = false;
    }

    if (s_state == GLFW_PRESS) {
        input_direction -= look_;
    }

    if (a_state == GLFW_PRESS) {
        input_direction += tangent_;
    }

    if (d_state == GLFW_PRESS) {
        input_direction -= tangent_;
    }

    // Normalize direction if we have input
    if (glm::length(input_direction) > 0.001f) {
        input_direction = glm::normalize(input_direction);

        // In FPS mode, remove vertical component
        if (fps_mode_) {
            input_direction.y = 0.0f;
            if (glm::length(input_direction) > 0.001f) {
                input_direction = glm::normalize(input_direction);
            }
        }

        // Apply acceleration in the input direction
        velocity_ += input_direction * acceleration_ * delta_time;
    }

    // Apply friction
    velocity_ *= friction_;

    // Clamp velocity to max speed
    float current_speed = glm::length(velocity_);
    float max_speed = is_sprinting_ ? max_sprint_speed_ : max_walk_speed_;

    if (current_speed > max_speed) {
        velocity_ = glm::normalize(velocity_) * max_speed;
    }

    // Apply velocity with bounding box collision detection
    if (glm::length(velocity_) > 0.001f) {
        glm::vec3 frame_movement = velocity_ * delta_time;
        glm::vec3 pred_eye = eye_ + frame_movement;
        glm::vec3 pred_displacement = displacement_ + glm::dvec3(frame_movement);

        // Use new bounding box collision detection
        if (!checkBoundingBoxCollision(pred_eye, pred_displacement)) {
            applyVelocity(frame_movement);
        } else {
            // Stop velocity on collision
            velocity_ = glm::vec3(0.0f);
        }
    }
}

bool GUI::captureWASDUPDOWN(int key, int action)
{
    // Track input state (note: this doesn't apply acceleration yet, that happens in updateVelocity)
    glm::vec3 directup = glm::vec3(0.0f, 1.0f, 0.0f);

    // Double-tap W sprint detection
    if (key == GLFW_KEY_W) {
        if (action == GLFW_PRESS) {
            double current_time = glfwGetTime();
            if (current_time - last_w_release_time_ < sprint_window_) {
                is_sprinting_ = true;
            }
        } else if (action == GLFW_RELEASE) {
            last_w_release_time_ = glfwGetTime();
            is_sprinting_ = false;  // Stop sprinting when W is released
        }
    }

    // Cancel sprint on backward movement or strafe only
    if (key == GLFW_KEY_S && action != GLFW_RELEASE) {
        is_sprinting_ = false;
    }

    // Jump handling
    if (key == GLFW_KEY_DOWN) {
		if (fps_mode_){
            feet_above_ground = true;
            y_velocity = 6.5f;
        }
		else
			center_ -= pan_speed_ * directup;
		return true;
	}

    if (key == GLFW_KEY_SPACE && !feet_above_ground) {
		if (fps_mode_){
            just_jumped = true;
            feet_above_ground = true;
        }
		else
			center_ += pan_speed_ * directup;
		return true;
	}

    if (key == GLFW_KEY_UP) {
		if (fps_mode_)
			eye_ += pan_speed_ * directup;
		else
			center_ += pan_speed_ * directup;
		return true;
	}

	return false;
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
	GUI* gui = (GUI*)glfwGetWindowUserPointer(window);
	gui->mouseButtonCallback(button, action, mods);
}

void GUI::MouseScrollCallback(GLFWwindow* window, double dx, double dy)
{
	GUI* gui = (GUI*)glfwGetWindowUserPointer(window);
	gui->mouseScrollCallback(dx, dy);
}
