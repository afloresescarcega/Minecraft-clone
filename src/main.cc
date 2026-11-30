#include <GL/glew.h>

#include "procedure_geometry.h"
#include "render_pass.h"
#include "config.h"
#include "debug_overlay.h"
#include "debug_log.h"
#include "gui.h"
#include "performance_run.h"
#include "terrain_noise.h"

#include <algorithm>// clamp
#include <csignal>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <glm/gtx/component_wise.hpp>
#include <glm/gtx/rotate_vector.hpp>
#include <glm/gtx/string_cast.hpp>
#include <glm/gtx/io.hpp>
#include <debuggl.h>

#include "PerlinNoise.hpp"
#include <chrono> // for gravity 

PerlinNoise *pn = new PerlinNoise(3000);

int window_width = 800, window_height = 600;
const std::string window_title = "Minecraft";

const char* vertex_shader =
#include "shaders/default.vert"
;
const char* satelite_vertex_shader =
#include "shaders/satelite.vert"
;
const char* blending_shader =
#include "shaders/blending.vert"
;

const char* geometry_shader =
#include "shaders/default.geom"
;

const char* fragment_shader =
#include "shaders/default.frag"
;

const char* floor_vertex_shader =
#include "shaders/floor.vert"
;
const char* floor_fragment_shader =
#include "shaders/floor.frag"
;
const char* cloud_vertex_shader =
#include "shaders/cloud.vert"
;
const char* cloud_fragment_shader = 
#include "shaders/cloud.frag"
;
const char* satelite_fragment_shader = 
#include "shaders/satelite.frag"
;
const char* bone_vertex_shader =
#include "shaders/bone.vert"
;

const char* bone_fragment_shader =
#include "shaders/bone.frag"
;

// FIXME: Add more shaders here.

namespace {

std::size_t prepare_terrain_draws(const std::vector<MeshBatch>& batches,
                                  std::vector<GLint>& firsts, std::vector<GLsizei>& counts)
{
    firsts.clear();
    counts.clear();
    std::size_t triangles = 0;
    for (const auto& batch : batches) {
        const auto first = static_cast<GLint>(batch.first_triangle * 3);
        const auto count = static_cast<GLsizei>(batch.triangle_count * 3);
        // Adjacent visible cubes can share a draw without adding geometry.
        if (!firsts.empty() && firsts.back() + counts.back() == first) {
            counts.back() += count;
        } else {
            firsts.push_back(first);
            counts.push_back(count);
        }
        triangles += batch.triangle_count;
    }
    return triangles;
}

#ifndef _WIN32
volatile std::sig_atomic_t& screenshotSignalFlag()
{
	static volatile std::sig_atomic_t flag = 0;
	return flag;
}

volatile std::sig_atomic_t& toggleOverlaySignalFlag()
{
	static volatile std::sig_atomic_t flag = 0;
	return flag;
}

void handleScreenshotSignal(int) { screenshotSignalFlag() = 1; }
void handleToggleOverlaySignal(int) { toggleOverlaySignalFlag() = 1; }
#endif

} // namespace

void ErrorCallback(int error, const char* description) {
	std::cerr << "GLFW Error: " << description << std::endl;
}

GLFWwindow* init_glefw()
{
	if (!glfwInit())
		exit(EXIT_FAILURE);
	glfwSetErrorCallback(ErrorCallback);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_SAMPLES, 4);
	auto ret = glfwCreateWindow(window_width, window_height, window_title.data(), nullptr, nullptr);
	CHECK_SUCCESS(ret != nullptr);
	glfwMakeContextCurrent(ret);
	glewExperimental = GL_TRUE;
	CHECK_SUCCESS(glewInit() == GLEW_OK);
	glGetError();  // clear GLEW's error for it
	glfwSwapInterval(1);
	const GLubyte* renderer = glGetString(GL_RENDERER);  // get renderer string
	const GLubyte* version = glGetString(GL_VERSION);    // version as a string
	std::cout << "Renderer: " << renderer << std::endl;
	std::cout << "OpenGL version supported:" << version << std::endl;

	return ret;
}

int main(int argc, char* argv[])
{
	const DebugCliOptions cli_options = parseDebugCliOptions(argc, argv);
    PerformanceRun benchmark(argc, argv);
	if (cli_options.show_help) {
		std::cout << "Usage: " << argv[0]
		          << " [--no-debug-overlay] [--no-debug-log] [--screenshot-dir DIR] [--free-cursor] [--benchmark CSV] [--profile-render] [--culling-route]\n";
		return EXIT_SUCCESS;
	}

#ifndef _WIN32
	screenshotSignalFlag() = 0;
	toggleOverlaySignalFlag() = 0;
	std::signal(SIGUSR1, handleScreenshotSignal);
	std::signal(SIGUSR2, handleToggleOverlaySignal);
#endif

    const std::string build_info = std::string("BUILD WORLD-MESH-V4 ") + __DATE__ + " " + __TIME__
        + " source=" + MINECRAFT_SOURCE_DIR + " executable=" + argv[0];
    DebugLog debug_log(argv[0], cli_options.debug_log, build_info, std::cout);

	GLFWwindow *window = init_glefw();
    glfwSetInputMode(window, GLFW_CURSOR, cli_options.free_cursor ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);

	GUI gui(window, pn);
    // The first motion event sets the mouse baseline. With a disabled cursor, GLFW folds
    // its recentering warp into that event, so it must not be treated as a look delta.

	gui.debug_overlay_visible = cli_options.debug_overlay;
	GLuint floor_vao;
	glGenVertexArrays(1, (GLuint*)&floor_vao);

    TerrainMeshCache terrain(pn);
    terrain.update(gui.getWorldOrigin());
    const auto& floor_vertices = terrain.vertices();
    const auto& floor_faces = terrain.faces();
    std::vector<glm::vec4> floor_render_vertices;
    std::vector<glm::vec3> floor_render_normals;
    create_flat_shaded_mesh(floor_vertices, floor_faces, floor_render_vertices, floor_render_normals);
    std::vector<MeshBatch> visible_terrain_batches;
    std::vector<GLint> terrain_draw_firsts;
    std::vector<GLsizei> terrain_draw_counts;
    std::size_t visible_terrain_triangles = 0;

    std::vector<glm::vec4> cloud_vertices;
	std::vector<glm::uvec3> cloud_faces;

    std::vector<glm::vec4> satelite_vertices;
	std::vector<glm::uvec3> satelite_faces;

    auto last_frame = std::chrono::steady_clock::now();


	glm::vec4 light_position = glm::vec4(0.0f, 100.0f, 0.0f, 1.0f);
    glm::vec3 world_displace_copy = glm::vec3(0.0f, 0.0f, 0.0f);
    float time = 0;
	MatrixPointers mats; // Define MatrixPointers here for lambda to capture

	// FIXME: add more lambdas for data_source if you want to use RenderPass.
	//        Otherwise, do whatever you like here
	std::function<const glm::mat4*()> model_data = [&mats]() {
		return mats.model;
	};
	std::function<glm::mat4()> view_data = [&mats]() { return *mats.view; };
	std::function<glm::mat4()> proj_data = [&mats]() { return *mats.projection; };
	std::function<glm::mat4()> identity_mat = [](){ return glm::mat4(1.0f); };
	std::function<glm::vec3()> cam_data = [&gui](){ return gui.getCamera(); };
	std::function<glm::vec4()> lp_data = [&light_position]() { return light_position; };
    std::function<glm::vec3()> world_dis_data = [&world_displace_copy]() {return world_displace_copy; };
    std::function<float()> time_data = [&time]() {return time; };

	auto std_model = std::make_shared<ShaderUniform<const glm::mat4*>>("model", model_data);
	auto floor_model = make_uniform("model", identity_mat);
	auto std_view = make_uniform("view", view_data);
	auto std_camera = make_uniform("camera_position", cam_data);
	auto std_proj = make_uniform("projection", proj_data);
	auto std_light = make_uniform("light_position", lp_data);
    auto std_world_dis = make_uniform("world_displacement", world_dis_data);
    auto std_time = make_uniform("time", time_data);

	std::function<float()> alpha_data = [&gui]() {
		static const float transparet = 0.5; // Alpha constant goes here
		static const float non_transparet = 1.0;
		if (gui.isTransparent())
			return transparet;
		else
			return non_transparet;
	};
	auto object_alpha = make_uniform("alpha", alpha_data);

	float aspect = 0.0f;
	// std::cout << "center = " << mesh.getCenter() << "\n";

	bool draw_floor = true;
	bool draw_cylinder = true;

    // Then draw floor.
    world_displace_copy = gui.getWorldOrigin();

    // Floor render pass


    const GLuint terrain_noise_texture = createTerrainNoiseTexture();
    const auto terrain_noise = make_texture("noise_permutation", []() { return 0u; }, 0,
                                           [terrain_noise_texture]() { return terrain_noise_texture; });
    RenderDataInput floor_pass_input;
    floor_pass_input.assign(0, "vertex_position", floor_render_vertices.data(), floor_render_vertices.size(), 4, GL_FLOAT);
    floor_pass_input.assign(1, "normal", floor_render_normals.data(), floor_render_normals.size(), 3, GL_FLOAT);
    RenderPass floor_pass(floor_vao,
            floor_pass_input,
            { floor_vertex_shader, nullptr, floor_fragment_shader},
            { floor_model, std_view, std_proj, std_light, std_world_dis, terrain_noise },
            { "fragment_color" }
            );

    

    std::vector<MeshBatch> visible_cloud_batches;
    std::vector<GLsizei> cloud_draw_counts;
    std::vector<const void*> cloud_draw_offsets;
    std::size_t visible_cloud_triangles = 0;

    const auto cloud_model = make_uniform<glm::mat4>("model", [&gui]() {
        return glm::translate(glm::mat4(1), -gui.getWorldOrigin());
    });
    // Clouds render pass
    create_clouds(cloud_vertices, cloud_faces, gui.getDisplacement(), pn);
    const auto cloud_batches = batch_cloud_faces(cloud_vertices, cloud_faces);
    visible_cloud_batches.reserve(cloud_batches.size());
    cloud_draw_counts.reserve(cloud_batches.size());
    cloud_draw_offsets.reserve(cloud_batches.size());
    RenderDataInput clouds_pass_input;
    clouds_pass_input.assign(0, "vertex_position", cloud_vertices.data(), cloud_vertices.size(), 4, GL_FLOAT);
    clouds_pass_input.assignIndex(cloud_faces.data(), cloud_faces.size(), 3);
    RenderPass clouds_pass(-1,
            clouds_pass_input,
            { cloud_vertex_shader, nullptr, cloud_fragment_shader},
            { cloud_model, std_view, std_proj },
            { "fragment_color" }
            );

    // sun/moon render pass
    create_satelite(satelite_vertices, satelite_faces);
    RenderDataInput satelite_pass_input;
    satelite_pass_input.assign(0, "vertex_position", satelite_vertices.data(), satelite_vertices.size(), 4, GL_FLOAT);
    satelite_pass_input.assignIndex(satelite_faces.data(), satelite_faces.size(), 3);
    RenderPass satelite_pass(-1,
            satelite_pass_input,
            { satelite_vertex_shader, geometry_shader, satelite_fragment_shader},
            { floor_model, std_view, std_proj, std_light, std_world_dis, std_time },
            { "fragment_color" }
            );

    std::unique_ptr<DebugOverlay> debug_overlay;
    FrameTimingTracker frame_timing;
    JumpTracker jump_tracker;
    std::size_t gl_error_count = 0;
    GLenum last_gl_error = GL_NO_ERROR;
    bool previous_overlay_visible = gui.debug_overlay_visible;
    std::size_t screenshot_index = 0;
    DebugReadout last_readout{};
    last_frame = std::chrono::steady_clock::now();

    while (!glfwWindowShouldClose(window)) {
        const auto benchmark_start = std::chrono::steady_clock::now();
        glfwPollEvents();
        const auto now = std::chrono::steady_clock::now();
        const std::chrono::duration<double> frame_duration = now - last_frame;
        last_frame = now;
        frame_timing.recordFrame(frame_duration.count() * 1000.0);
        const bool jumped_this_frame = gui.just_jumped;
        if (jumped_this_frame) jump_tracker.onTakeoff(gui.eye_.y);
        if (!glfwGetWindowAttrib(window, GLFW_FOCUSED)) gui.resetInput();
        benchmark.input(gui);
        gui.update(benchmark.enabled() ? 1.0 / 60.0 : frame_duration.count());
        jump_tracker.update(gui.fps_mode_, jumped_this_frame, gui.feet_above_ground, gui.eye_.y);
        time = static_cast<float>(std::fmod(gui.getCurrentPlayTime() / kSkyHalfCycleSeconds, 2.0));
        const float time_diff = time - std::floor(time);
        const bool sun_active = time < 1;
        const auto night = glm::vec3(0, 0, .14f);
        const auto day = glm::vec3(.52f, .8f, .92f);
        const auto sky_color = sun_active ? glm::mix(night, day, time_diff) : glm::mix(day, night, time_diff);
        glClearColor(sky_color.x, sky_color.y, sky_color.z, 1);
        glfwGetWindowSize(window, &gui.window_width_, &gui.window_height_);
        gui.view_width_ = std::max(1, gui.window_width_);
        gui.view_height_ = std::max(1, gui.window_height_);
#ifndef _WIN32
		if (toggleOverlaySignalFlag()) {
			toggleOverlaySignalFlag() = 0;
			gui.debug_overlay_visible = !gui.debug_overlay_visible;
		}
#endif
		// Setup some basic window stuff.
		glfwGetFramebufferSize(window, &window_width, &window_height);
		glViewport(0, 0, window_width, window_height);
		// glClearColor(.52f, .8f, .92f, 0.0f); // sky color
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_MULTISAMPLE);
		glEnable(GL_BLEND);
		glEnable(GL_CULL_FACE);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glDepthFunc(GL_LESS);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glCullFace(GL_BACK);

		gui.updateMatrices();
		mats = gui.getMatrixPointers();

        const auto terrain_start = std::chrono::steady_clock::now();
        world_displace_copy = gui.getWorldOrigin();
        if (terrain.update(world_displace_copy)) {
            create_flat_shaded_mesh(floor_vertices, floor_faces, floor_render_vertices, floor_render_normals);
            floor_pass.updateVBO(0, floor_render_vertices.data(), floor_render_vertices.size());
            floor_pass.updateVBO(1, floor_render_normals.data(), floor_render_normals.size());
        }
		if (draw_floor) {
			cull_mesh_batches(terrain.batches(), *mats.projection * *mats.view, visible_terrain_batches);
            visible_terrain_triangles = prepare_terrain_draws(
                visible_terrain_batches, terrain_draw_firsts, terrain_draw_counts);
			floor_pass.setup();
			// Draw our triangles.
			CHECK_GL_ERROR(glMultiDrawArrays(GL_TRIANGLES, terrain_draw_firsts.data(), terrain_draw_counts.data(),
                                            static_cast<GLsizei>(terrain_draw_counts.size())));
		}

        if (benchmark.profile()) glFinish();
        const auto terrain_end = std::chrono::steady_clock::now();
        // Draw the opaque sun/moon before translucent clouds.
        satelite_pass.setup();
        // Draw our triangles.
        CHECK_GL_ERROR(glDrawElements(GL_TRIANGLES,
                                        satelite_faces.size() * 3,
                                        GL_UNSIGNED_INT, 0));
        // Cloud color is uniform white, so alpha compositing is order independent.
        // Keep opaque depth testing, but never let translucent clouds occlude each other.
        CHECK_GL_ERROR(glDepthMask(GL_FALSE));
        const auto cull_start = std::chrono::steady_clock::now();
        cull_mesh_batches(cloud_batches, *mats.projection * *mats.view *
            glm::translate(glm::mat4(1), -gui.getWorldOrigin()), visible_cloud_batches);
        cloud_draw_counts.clear();
        cloud_draw_offsets.clear();
        visible_cloud_triangles = 0;
        for (const auto& batch : visible_cloud_batches) {
            cloud_draw_counts.push_back(static_cast<GLsizei>(batch.triangle_count * 3));
            cloud_draw_offsets.push_back(reinterpret_cast<const void*>(batch.first_triangle * sizeof(glm::uvec3)));
            visible_cloud_triangles += batch.triangle_count;
        }
        const auto cull_end = std::chrono::steady_clock::now();
        clouds_pass.setup();
        // Draw our triangles.
        CHECK_GL_ERROR(glMultiDrawElements(GL_TRIANGLES, cloud_draw_counts.data(), GL_UNSIGNED_INT,
                                          cloud_draw_offsets.data(), static_cast<GLsizei>(cloud_draw_counts.size())));

        CHECK_GL_ERROR(glDepthMask(GL_TRUE));
        if (benchmark.profile()) glFinish();
        const auto cloud_end = std::chrono::steady_clock::now();

        const DebugReadout readout{
            {window_width, window_height, frame_timing.frameCount(), frame_timing.lastFrameMs(),
             frame_timing.avgFrameMs(), frame_timing.maxFrameMs(), frame_timing.fps()},
            {gui.getCamera(), gui.getDisplacement(), gui.look_, gui.yaw, gui.pitch, gui.fps_mode_},
            {!gui.feet_above_ground && jump_tracker.readout().state != JumpReadout::State::Airborne,
             gui.getGroundHeight(), gui.y_velocity, jump_tracker.readout()},
            {gui.last_key_name, gui.last_move_blocked, gui.blocked_move_count},
            {draw_floor, draw_floor ? visible_terrain_triangles : 0, floor_faces.size(),
             visible_cloud_triangles, satelite_faces.size(), sun_active, time_diff, time,
             gl_error_count, static_cast<unsigned int>(last_gl_error),
             terrain.fingerprint(), cloud_faces.size()},
        };
        last_readout = readout;

        if (gui.debug_overlay_visible && window_width > 0 && window_height > 0) {
            if (!debug_overlay) {
                debug_overlay = std::make_unique<DebugOverlay>();
            }
            debug_overlay->draw(window_width, window_height, readout, gui.debug_overlay_compact);
            for (GLenum err = glGetError(); err != GL_NO_ERROR; err = glGetError()) {
                ++gl_error_count;
                last_gl_error = err;
            }
        }

        if (benchmark.capture()) saveFramebufferScreenshot(benchmark.capturePath(), window_width, window_height);
        bool capture_now = gui.screenshot_requested;
        gui.screenshot_requested = false;
#ifndef _WIN32
        if (screenshotSignalFlag()) {
            screenshotSignalFlag() = 0;
            capture_now = true;
        }
#endif
        if (capture_now && window_width > 0 && window_height > 0) {
            const std::string path = buildScreenshotPath(cli_options.screenshot_dir, ++screenshot_index);
            if (saveFramebufferScreenshot(path, window_width, window_height)) {
                std::cout << "SCREENSHOT " << path << std::endl;
            } else {
                std::cerr << "SCREENSHOT_FAILED " << path << std::endl;
            }
            if (cli_options.debug_log) {
                debug_log.write(readout);
            }
        }

        const bool overlay_toggled = (gui.debug_overlay_visible != previous_overlay_visible);
        previous_overlay_visible = gui.debug_overlay_visible;
        if (shouldLogDebugTelemetry(cli_options.debug_log, readout.frame.frame_count, overlay_toggled)) {
            debug_log.write(readout);
        }

		glfwSwapBuffers(window);
        const auto benchmark_end = std::chrono::steady_clock::now();
        auto milliseconds = [](auto start, auto end) {
            return std::chrono::duration<double, std::milli>(end - start).count();
        };
        benchmark.record(milliseconds(benchmark_start, benchmark_end), milliseconds(cull_start, cull_end),
                         milliseconds(terrain_start, terrain_end), milliseconds(cull_end, cloud_end), readout);
        if (benchmark.complete()) glfwSetWindowShouldClose(window, GLFW_TRUE);
        
	}
	if (cli_options.debug_log && last_readout.frame.frame_count > 0) {
		std::cout << formatDebugTelemetryLine(last_readout) << std::endl;
	}
    glDeleteTextures(1, &terrain_noise_texture);
	glfwDestroyWindow(window);
	glfwTerminate();
	return EXIT_SUCCESS;
}
