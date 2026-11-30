#ifndef PROCEDURE_GEOMETRY_H
#define PROCEDURE_GEOMETRY_H

#include <vector>
#include <array>
#include <cstdint>
#include <glm/glm.hpp>

#include "PerlinNoise.hpp"
#include "gui.h"

struct LineMesh {
	std::vector<glm::vec4> vertices;
	std::vector<glm::uvec2> indices;
};


using FrustumPlanes = std::array<glm::vec4, 6>;
FrustumPlanes extract_frustum_planes(const glm::mat4& clip_from_world);
bool intersects_frustum(const FrustumPlanes& planes, const glm::vec3& minimum, const glm::vec3& maximum);
void cull_cloud_faces(const std::vector<glm::vec4>& vertices,
                     const std::vector<glm::uvec3>& faces, const glm::mat4& clip_from_world,
                     std::vector<glm::uvec3>& visible_faces);

std::uint64_t terrain_mesh_fingerprint(const std::vector<glm::vec4>& vertices,
                                       const std::vector<glm::uvec3>& faces);

void create_floor(std::vector<glm::vec4>& floor_vertices, std::vector<glm::uvec3>& floor_faces, const glm::vec3& displacements,  PerlinNoise *pn, GUI& gui);
void create_clouds(std::vector<glm::vec4>& clouds_vertices, std::vector<glm::uvec3>& clouds_faces, const glm::vec3& displacements,  PerlinNoise *pn, GUI& gui);
void create_satelite(std::vector<glm::vec4>& satelite_vertices, std::vector<glm::uvec3>& satelite_faces, const glm::vec3& displacements,  PerlinNoise *pn, GUI& gui);

#endif
