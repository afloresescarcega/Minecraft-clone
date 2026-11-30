#ifndef PROCEDURE_GEOMETRY_H
#define PROCEDURE_GEOMETRY_H

#include <vector>
#include <array>
#include <cstdint>
#include <glm/glm.hpp>

#include "PerlinNoise.hpp"

bool terrain_cell_solid(const glm::vec3& world_cell, const PerlinNoise* pn);
float terrain_surface_height(const glm::vec3& world_position, const PerlinNoise* pn);

struct MeshBatch {
    MeshBatch(glm::vec3 min, glm::vec3 max, std::size_t first, std::size_t count)
        : minimum(min), maximum(max), first_triangle(first), triangle_count(count) {}

    glm::vec3 minimum;
    glm::vec3 maximum;
    std::size_t first_triangle = 0;
    std::size_t triangle_count = 0;
};

class TerrainMeshCache {
public:
    explicit TerrainMeshCache(const PerlinNoise* noise) : noise_(noise) {}
    bool update(const glm::vec3& origin);
    const std::vector<glm::vec4>& vertices() const { return vertices_; }
    const std::vector<glm::uvec3>& faces() const { return faces_; }
    const std::vector<MeshBatch>& batches() const { return batches_; }
    std::uint64_t fingerprint() const { return fingerprint_; }
private:
    const PerlinNoise* noise_;
    bool valid_ = false;
    glm::vec3 origin_{0};
    std::vector<glm::vec4> vertices_;
    std::vector<glm::uvec3> faces_;
    std::vector<MeshBatch> batches_;
    std::uint64_t fingerprint_ = 0;
};

void create_flat_shaded_mesh(const std::vector<glm::vec4>& vertices,
                             const std::vector<glm::uvec3>& faces,
                             std::vector<glm::vec4>& positions,
                             std::vector<glm::vec3>& normals);

struct LineMesh {
	std::vector<glm::vec4> vertices;
	std::vector<glm::uvec2> indices;
};


using FrustumPlanes = std::array<glm::vec4, 6>;
FrustumPlanes extract_frustum_planes(const glm::mat4& clip_from_world);
bool intersects_frustum(const FrustumPlanes& planes, const glm::vec3& minimum, const glm::vec3& maximum);
// Reorder once at load time so visible spatial batches draw from a static EBO.
std::vector<MeshBatch> batch_cloud_faces(const std::vector<glm::vec4>& vertices,
                                        std::vector<glm::uvec3>& faces);
void cull_mesh_batches(const std::vector<MeshBatch>& batches, const glm::mat4& clip_from_world,
                       std::vector<MeshBatch>& visible_batches);


std::uint64_t terrain_mesh_fingerprint(const std::vector<glm::vec4>& vertices,
                                       const std::vector<glm::uvec3>& faces);

void create_floor(std::vector<glm::vec4>& floor_vertices, std::vector<glm::uvec3>& floor_faces, const glm::vec3& displacements,  const PerlinNoise *pn);
void create_clouds(std::vector<glm::vec4>& clouds_vertices, std::vector<glm::uvec3>& clouds_faces, const glm::vec3& displacements,  const PerlinNoise *pn);
void create_satelite(std::vector<glm::vec4>& satelite_vertices, std::vector<glm::uvec3>& satelite_faces);

#endif
