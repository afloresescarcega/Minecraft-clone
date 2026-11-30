#ifndef SKINNING_GUI_H
#define SKINNING_GUI_H

#include <array>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <GLFW/glfw3.h>
#include "PerlinNoise.hpp"

struct MatrixPointers {
	const glm::mat4 *projection, *model, *view;
};

class GUI {
public:
	GUI(GLFWwindow*,  PerlinNoise *pn_, int view_width = -1, int view_height = -1, int preview_height = -1);
	~GUI();

	void keyCallback(int key, int scancode, int action, int mods);
	void mousePosCallback(double mouse_x, double mouse_y);
	void mouseButtonCallback(int button, int action, int mods) const;
	void mouseScrollCallback(double dx, double dy) const;
	void updateMatrices();
    void update(double seconds);
    void resetInput();
    glm::vec3 getWorldOrigin() const { return world_origin_; }
    float getGroundHeight() const;
	MatrixPointers getMatrixPointers() const;

	static void KeyCallback(GLFWwindow* window, int key, int scancode, int action, int mods);
	static void MousePosCallback(GLFWwindow* window, double mouse_x, double mouse_y);
	static void MouseButtonCallback(GLFWwindow* window, int button, int action, int mods);
	static void MouseScrollCallback(GLFWwindow* window, double dx, double dy);

	glm::vec3 getCenter() const { return center_; }
	const glm::vec3& getCamera() const { return eye_; }
	bool isTransparent() const { return transparent_; }
	float getCurrentPlayTime() const;

    const glm::vec3 getEyePos() const {
        return eye_;
    }

    const glm::dvec3 getDisplacement() const {
        return displacement_;
    }

    glm::vec3 eye_ = glm::vec3(47.5f, 62.5f, 47.5f);
    bool feet_above_ground = false;
    bool just_jumped = false;
    PerlinNoise *pn = nullptr;
    float y_velocity = 0.0f;
    bool moving_forward = false;



	GLFWwindow* window_;

	int window_width_, window_height_;
	int view_width_, view_height_;
	int preview_height_;

	bool fps_mode_ = true;
	bool debug_overlay_visible = false;
    bool debug_overlay_compact = true;
	bool screenshot_requested = false;
	const char* last_key_name = "-";
	bool last_move_blocked = false;
	std::size_t blocked_move_count = 0;
	bool transparent_ = false;
	float last_x_ = 0.0f, last_y_ = 0.0f, current_x_ = 0.0f, current_y_ = 0.0f;
	float camera_distance_ = 30.0;
	float zoom_speed_ = 0.5f;
	float aspect_;
    float yaw = 0.0f;
    float pitch = 0.0f;

	
	glm::vec3 up_ = glm::vec3(0.0f, 1.0f, 0.0f);
	glm::vec3 look_ = glm::vec3(0.0f, 0.0f, -1.0f);
	glm::vec3 tangent_ = glm::cross(look_, up_);
	glm::vec3 center_ = eye_ - camera_distance_ * look_;
    glm::dvec3 displacement_ = glm::vec3(0.0, 0.0, 0.0);

	glm::mat4 view_matrix_ = glm::lookAt(eye_, center_, up_);
	glm::mat4 projection_matrix_;
	glm::mat4 model_matrix_ = glm::mat4(1.0f);


	bool captureWASDUPDOWN(int key, int action);
    // Held movement keys: W, S, A, D, Up, Down, and Space (ORBIT rise).
    std::array<bool, 7> held_{};
    bool mouse_initialized_ = false;
    glm::vec3 world_origin_{0};
    glm::vec3 player_eye_{0};
    glm::vec3 player_origin_{0};
    double play_time_ = 0;

private:
    void wrapEyePosition();
    void wrapOrbitCamera();
    bool blockedAt(const glm::vec3& eye) const;
    bool cellSolid(int x, int y, int z) const;
    bool rowSolid(int x, int y, int first_z, int last_z) const;
    bool stepHorizontal(const glm::vec3& step);
    void stepVertical(float dt);
    float columnGroundHeight(const glm::vec3& position) const;
    void applyMovement(const glm::vec3& movement);
    void moveVertical(float distance);
    void toggleCameraMode();
};

#endif
