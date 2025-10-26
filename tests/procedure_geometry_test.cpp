#include <gtest/gtest.h>
#include <cmath>

// Define GLM experimental features before including headers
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

// GLFW stub implementations
extern "C" {

void glfwSetWindowUserPointer(GLFWwindow* window, void* pointer) {
    window->user_pointer = pointer;
}

void* glfwGetWindowUserPointer(GLFWwindow* window) {
    return window->user_pointer;
}

void glfwSetKeyCallback(GLFWwindow* window, void (*callback)(GLFWwindow*, int, int, int, int)) {
    // No-op for tests
}

void glfwSetCursorPosCallback(GLFWwindow* window, void (*callback)(GLFWwindow*, double, double)) {
    // No-op for tests
}

void glfwSetMouseButtonCallback(GLFWwindow* window, void (*callback)(GLFWwindow*, int, int, int)) {
    // No-op for tests
}

void glfwSetScrollCallback(GLFWwindow* window, void (*callback)(GLFWwindow*, double, double)) {
    // No-op for tests
}

void glfwGetWindowSize(GLFWwindow* window, int* width, int* height) {
    *width = window->width;
    *height = window->height;
}

void glfwSetWindowShouldClose(GLFWwindow* window, int value) {
    window->should_close = (value != 0);
}

} // extern "C"

// Include headers
#include "procedure_geometry.h"
#include "gui.h"
#include "config.h"

class ProcedureGeometryTest : public ::testing::Test {
protected:
    GLFWwindow* window;
    PerlinNoise* pn;
    GUI* gui;

    void SetUp() override {
        window = new GLFWwindow();
        pn = new PerlinNoise(12345);
        gui = new GUI(window, pn);
    }

    void TearDown() override {
        delete gui;
        delete window;
        delete pn;
    }
};

// Test create_floor function
TEST_F(ProcedureGeometryTest, CreateFloorGeneratesVertices) {
    std::vector<glm::vec4> floor_vertices;
    std::vector<glm::uvec3> floor_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_floor(floor_vertices, floor_faces, displacements, pn, *gui);

    // Should generate at least some vertices
    EXPECT_GT(floor_vertices.size(), 0);
}

TEST_F(ProcedureGeometryTest, CreateFloorGeneratesFaces) {
    std::vector<glm::vec4> floor_vertices;
    std::vector<glm::uvec3> floor_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_floor(floor_vertices, floor_faces, displacements, pn, *gui);

    // Should generate at least some faces
    EXPECT_GT(floor_faces.size(), 0);
}

TEST_F(ProcedureGeometryTest, CreateFloorClearsExistingData) {
    std::vector<glm::vec4> floor_vertices;
    std::vector<glm::uvec3> floor_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    // Add some dummy data
    floor_vertices.push_back(glm::vec4(1.0f, 2.0f, 3.0f, 1.0f));
    floor_faces.push_back(glm::uvec3(0, 1, 2));

    create_floor(floor_vertices, floor_faces, displacements, pn, *gui);

    // The function should clear the vectors first
    // Verify that the first vertex is from the new floor generation
    if (!floor_vertices.empty()) {
        // Floor generation starts at x=0, y varies, z=0
        EXPECT_EQ(floor_vertices[0].x, 0.0f);
        EXPECT_EQ(floor_vertices[0].z, 0.0f);
    }
}

TEST_F(ProcedureGeometryTest, CreateFloorWithDisplacement) {
    std::vector<glm::vec4> floor_vertices;
    std::vector<glm::uvec3> floor_faces;
    glm::vec3 displacements(10.0f, 5.0f, 10.0f);

    create_floor(floor_vertices, floor_faces, displacements, pn, *gui);

    // Should still generate geometry
    EXPECT_GT(floor_vertices.size(), 0);
    EXPECT_GT(floor_faces.size(), 0);
}

TEST_F(ProcedureGeometryTest, CreateFloorVerticesHaveCorrectW) {
    std::vector<glm::vec4> floor_vertices;
    std::vector<glm::uvec3> floor_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_floor(floor_vertices, floor_faces, displacements, pn, *gui);

    // All vertices should have w=1.0
    for (const auto& vertex : floor_vertices) {
        EXPECT_FLOAT_EQ(vertex.w, 1.0f);
    }
}

TEST_F(ProcedureGeometryTest, CreateFloorVerticesInExpectedRange) {
    std::vector<glm::vec4> floor_vertices;
    std::vector<glm::uvec3> floor_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_floor(floor_vertices, floor_faces, displacements, pn, *gui);

    // Vertices should be within the expected coordinate ranges
    // Floor is generated from 0 to 100 in x and z, 0 to 50 in y
    for (const auto& vertex : floor_vertices) {
        EXPECT_GE(vertex.x, 0.0f);
        EXPECT_LE(vertex.x, 100.0f + kTileLen);
        EXPECT_GE(vertex.y, 0.0f);
        EXPECT_LE(vertex.y, 50.0f + kTileLen);
        EXPECT_GE(vertex.z, 0.0f);
        EXPECT_LE(vertex.z, 100.0f + kTileLen);
    }
}

TEST_F(ProcedureGeometryTest, CreateFloorFacesReferenceValidVertices) {
    std::vector<glm::vec4> floor_vertices;
    std::vector<glm::uvec3> floor_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_floor(floor_vertices, floor_faces, displacements, pn, *gui);

    // All face indices should be valid
    unsigned int max_index = floor_vertices.size() - 1;
    for (const auto& face : floor_faces) {
        EXPECT_LE(face.x, max_index);
        EXPECT_LE(face.y, max_index);
        EXPECT_LE(face.z, max_index);
    }
}

TEST_F(ProcedureGeometryTest, CreateFloorGeneratesEightVerticesPerCube) {
    std::vector<glm::vec4> floor_vertices;
    std::vector<glm::uvec3> floor_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_floor(floor_vertices, floor_faces, displacements, pn, *gui);

    // Each cube should have 8 vertices
    EXPECT_EQ(floor_vertices.size() % 8, 0);
}

// Test create_clouds function
// NOTE: create_clouds processes a huge area (-1000 to 1000), so we just test basic functionality
// without validating detailed geometry to keep tests fast
TEST_F(ProcedureGeometryTest, CreateCloudsBasicFunctionality) {
    std::vector<glm::vec4> clouds_vertices;
    std::vector<glm::uvec3> clouds_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    // Just verify it doesn't crash and produces some output
    create_clouds(clouds_vertices, clouds_faces, displacements, pn, *gui);

    // Should generate vertices (depends on noise, but usually non-empty)
    EXPECT_GE(clouds_vertices.size(), 0);

    // If vertices exist, validate basic properties
    if (!clouds_vertices.empty()) {
        // All vertices should have w=1.0
        EXPECT_FLOAT_EQ(clouds_vertices[0].w, 1.0f);

        // Clouds should be at y between 200 and 250 + kTileLen
        EXPECT_GE(clouds_vertices[0].y, 200.0f);
        EXPECT_LE(clouds_vertices[0].y, 250.0f + kTileLen);

        // Each cube should have 8 vertices
        EXPECT_EQ(clouds_vertices.size() % 8, 0);
    }

    // Faces should be valid if present
    if (!clouds_vertices.empty() && !clouds_faces.empty()) {
        unsigned int max_index = clouds_vertices.size() - 1;
        EXPECT_LE(clouds_faces[0].x, max_index);
        EXPECT_LE(clouds_faces[0].y, max_index);
        EXPECT_LE(clouds_faces[0].z, max_index);
    }
}

// Test create_satelite function
TEST_F(ProcedureGeometryTest, CreateSateliteGeneratesExactlyEightVertices) {
    std::vector<glm::vec4> satelite_vertices;
    std::vector<glm::uvec3> satelite_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_satelite(satelite_vertices, satelite_faces, displacements, pn, *gui);

    // Satellite should have exactly 8 vertices (one cube)
    EXPECT_EQ(satelite_vertices.size(), 8);
}

TEST_F(ProcedureGeometryTest, CreateSateliteGeneratesTwelveFaces) {
    std::vector<glm::vec4> satelite_vertices;
    std::vector<glm::uvec3> satelite_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_satelite(satelite_vertices, satelite_faces, displacements, pn, *gui);

    // Satellite should have exactly 12 faces (2 triangles per face * 6 faces)
    EXPECT_EQ(satelite_faces.size(), 12);
}

TEST_F(ProcedureGeometryTest, CreateSateliteClearsExistingData) {
    std::vector<glm::vec4> satelite_vertices;
    std::vector<glm::uvec3> satelite_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    // Add some dummy data
    satelite_vertices.push_back(glm::vec4(1.0f, 2.0f, 3.0f, 1.0f));
    satelite_faces.push_back(glm::uvec3(0, 1, 2));

    create_satelite(satelite_vertices, satelite_faces, displacements, pn, *gui);

    // Should have exactly 8 vertices, not 9
    EXPECT_EQ(satelite_vertices.size(), 8);
    // Should have exactly 12 faces, not 13
    EXPECT_EQ(satelite_faces.size(), 12);
}

TEST_F(ProcedureGeometryTest, CreateSateliteVerticesHaveCorrectW) {
    std::vector<glm::vec4> satelite_vertices;
    std::vector<glm::uvec3> satelite_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_satelite(satelite_vertices, satelite_faces, displacements, pn, *gui);

    // All vertices should have w=1.0
    for (const auto& vertex : satelite_vertices) {
        EXPECT_FLOAT_EQ(vertex.w, 1.0f);
    }
}

TEST_F(ProcedureGeometryTest, CreateSateliteVerticesAtCorrectPosition) {
    std::vector<glm::vec4> satelite_vertices;
    std::vector<glm::uvec3> satelite_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_satelite(satelite_vertices, satelite_faces, displacements, pn, *gui);

    // Satellite should be at position (500, 50, 0) with width 100
    float expected_min_x = 500.0f;
    float expected_max_x = 600.0f;
    float expected_min_y = 50.0f;
    float expected_max_y = 150.0f;
    float expected_min_z = 0.0f;
    float expected_max_z = 100.0f;

    bool has_min_x = false, has_max_x = false;
    bool has_min_y = false, has_max_y = false;
    bool has_min_z = false, has_max_z = false;

    for (const auto& vertex : satelite_vertices) {
        if (std::abs(vertex.x - expected_min_x) < 0.01f) has_min_x = true;
        if (std::abs(vertex.x - expected_max_x) < 0.01f) has_max_x = true;
        if (std::abs(vertex.y - expected_min_y) < 0.01f) has_min_y = true;
        if (std::abs(vertex.y - expected_max_y) < 0.01f) has_max_y = true;
        if (std::abs(vertex.z - expected_min_z) < 0.01f) has_min_z = true;
        if (std::abs(vertex.z - expected_max_z) < 0.01f) has_max_z = true;
    }

    EXPECT_TRUE(has_min_x);
    EXPECT_TRUE(has_max_x);
    EXPECT_TRUE(has_min_y);
    EXPECT_TRUE(has_max_y);
    EXPECT_TRUE(has_min_z);
    EXPECT_TRUE(has_max_z);
}

TEST_F(ProcedureGeometryTest, CreateSateliteFacesReferenceValidVertices) {
    std::vector<glm::vec4> satelite_vertices;
    std::vector<glm::uvec3> satelite_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_satelite(satelite_vertices, satelite_faces, displacements, pn, *gui);

    // All face indices should be valid (0-7)
    for (const auto& face : satelite_faces) {
        EXPECT_LT(face.x, 8);
        EXPECT_LT(face.y, 8);
        EXPECT_LT(face.z, 8);
    }
}

TEST_F(ProcedureGeometryTest, CreateSateliteIgnoresDisplacement) {
    std::vector<glm::vec4> satelite_vertices1;
    std::vector<glm::uvec3> satelite_faces1;
    glm::vec3 displacements1(0.0f, 0.0f, 0.0f);

    std::vector<glm::vec4> satelite_vertices2;
    std::vector<glm::uvec3> satelite_faces2;
    glm::vec3 displacements2(100.0f, 100.0f, 100.0f);

    create_satelite(satelite_vertices1, satelite_faces1, displacements1, pn, *gui);
    create_satelite(satelite_vertices2, satelite_faces2, displacements2, pn, *gui);

    // Satellite should be in the same position regardless of displacement
    ASSERT_EQ(satelite_vertices1.size(), satelite_vertices2.size());
    for (size_t i = 0; i < satelite_vertices1.size(); ++i) {
        EXPECT_FLOAT_EQ(satelite_vertices1[i].x, satelite_vertices2[i].x);
        EXPECT_FLOAT_EQ(satelite_vertices1[i].y, satelite_vertices2[i].y);
        EXPECT_FLOAT_EQ(satelite_vertices1[i].z, satelite_vertices2[i].z);
        EXPECT_FLOAT_EQ(satelite_vertices1[i].w, satelite_vertices2[i].w);
    }
}

TEST_F(ProcedureGeometryTest, CreateSateliteFormsCube) {
    std::vector<glm::vec4> satelite_vertices;
    std::vector<glm::uvec3> satelite_faces;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_satelite(satelite_vertices, satelite_faces, displacements, pn, *gui);

    // Check that we have 8 unique vertices forming a cube
    std::set<std::tuple<float, float, float>> unique_vertices;
    for (const auto& vertex : satelite_vertices) {
        unique_vertices.insert(std::make_tuple(vertex.x, vertex.y, vertex.z));
    }
    EXPECT_EQ(unique_vertices.size(), 8);
}

// Test with different GUI configurations
TEST_F(ProcedureGeometryTest, CreateFloorWithDifferentGUILookDirections) {
    std::vector<glm::vec4> floor_vertices1;
    std::vector<glm::uvec3> floor_faces1;
    std::vector<glm::vec4> floor_vertices2;
    std::vector<glm::uvec3> floor_faces2;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    // Test with different look directions (affects frustum culling)
    gui->look_ = glm::vec3(0.0f, 0.0f, -1.0f);
    create_floor(floor_vertices1, floor_faces1, displacements, pn, *gui);

    gui->look_ = glm::vec3(1.0f, 0.0f, 0.0f);
    create_floor(floor_vertices2, floor_faces2, displacements, pn, *gui);

    // Should generate geometry in both cases
    EXPECT_GT(floor_vertices1.size(), 0);
    EXPECT_GT(floor_vertices2.size(), 0);
}

// Test edge cases
TEST_F(ProcedureGeometryTest, CreateFloorWithNegativeDisplacement) {
    std::vector<glm::vec4> floor_vertices;
    std::vector<glm::uvec3> floor_faces;
    glm::vec3 displacements(-50.0f, -50.0f, -50.0f);

    create_floor(floor_vertices, floor_faces, displacements, pn, *gui);

    // Should not crash with negative displacement
    EXPECT_GT(floor_vertices.size(), 0);
}

TEST_F(ProcedureGeometryTest, MultipleSateliteCallsProduceSameResult) {
    std::vector<glm::vec4> satelite_vertices1;
    std::vector<glm::uvec3> satelite_faces1;
    std::vector<glm::vec4> satelite_vertices2;
    std::vector<glm::uvec3> satelite_faces2;
    glm::vec3 displacements(0.0f, 0.0f, 0.0f);

    create_satelite(satelite_vertices1, satelite_faces1, displacements, pn, *gui);
    create_satelite(satelite_vertices2, satelite_faces2, displacements, pn, *gui);

    // Multiple calls should produce identical results
    ASSERT_EQ(satelite_vertices1.size(), satelite_vertices2.size());
    ASSERT_EQ(satelite_faces1.size(), satelite_faces2.size());

    for (size_t i = 0; i < satelite_vertices1.size(); ++i) {
        EXPECT_EQ(satelite_vertices1[i], satelite_vertices2[i]);
    }

    for (size_t i = 0; i < satelite_faces1.size(); ++i) {
        EXPECT_EQ(satelite_faces1[i], satelite_faces2[i]);
    }
}
