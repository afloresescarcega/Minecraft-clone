#include "procedure_geometry.h"
#include "config.h"

#include <iostream>
#include <algorithm>
#include <map>


void generate_geometry_helper(std::vector<glm::vec4>& obj_vertices,
                        std::vector<glm::uvec3>& obj_faces,
						glm::vec4 origin,
						  std::size_t vertex_offset, unsigned face_mask = 63)
{

    glm::vec4 p0 = glm::vec4(origin.x, origin.y, origin.z, 1);
    glm::vec4 p1 = glm::vec4(origin.x + kTileLen, origin.y, origin.z, 1);
    glm::vec4 p2 = glm::vec4(origin.x + kTileLen, origin.y + kTileLen, origin.z, 1);
    glm::vec4 p3 = glm::vec4(origin.x, origin.y + kTileLen, origin.z, 1);

    glm::vec4 p4 = glm::vec4(origin.x + kTileLen, origin.y, origin.z + kTileLen, 1);
    glm::vec4 p5 = glm::vec4(origin.x, origin.y, origin.z + kTileLen, 1);
    glm::vec4 p6 = glm::vec4(origin.x + kTileLen, origin.y + kTileLen, origin.z + kTileLen, 1);
    glm::vec4 p7 = glm::vec4(origin.x, origin.y + kTileLen, origin.z + kTileLen, 1);

    /*0*/ obj_vertices.push_back(p0);
    /*1*/ obj_vertices.push_back(p1);
    /*2*/ obj_vertices.push_back(p2);
    /*3*/ obj_vertices.push_back(p3);

    /*4*/ obj_vertices.push_back(p4);
    /*5*/ obj_vertices.push_back(p5);
    /*6*/ obj_vertices.push_back(p6);
    /*7*/ obj_vertices.push_back(p7);
    if (face_mask & (1u << 0)) {
        // Arbitrarily chosen front
        obj_faces.push_back(glm::uvec3(vertex_offset + 2, vertex_offset + 1, vertex_offset));
        obj_faces.push_back(glm::uvec3(vertex_offset + 3, vertex_offset + 2, vertex_offset));
    }

    if (face_mask & (1u << 1)) {
        // Arbitrarily chosen back
        obj_faces.push_back(glm::uvec3(vertex_offset + 7, vertex_offset + 5, vertex_offset + 4));
        obj_faces.push_back(glm::uvec3(vertex_offset + 6, vertex_offset + 7, vertex_offset + 4));
    }

    if (face_mask & (1u << 2)) {
        // Arbitrarily chosen top
        obj_faces.push_back(glm::uvec3(vertex_offset + 6, vertex_offset+2, vertex_offset+3));
        obj_faces.push_back(glm::uvec3(vertex_offset + 7, vertex_offset+6, vertex_offset+3));
    }

    if (face_mask & (1u << 3)) {
        // Arbitrarily chosen bottom
        obj_faces.push_back(glm::uvec3(vertex_offset+1, vertex_offset+4, vertex_offset+5));
        obj_faces.push_back(glm::uvec3(vertex_offset, vertex_offset+1, vertex_offset+5));
    }

    if (face_mask & (1u << 4)) {
        // Arbitrarily chosen right
        obj_faces.push_back(glm::uvec3(vertex_offset + 6, vertex_offset+4, vertex_offset+1));
        obj_faces.push_back(glm::uvec3(vertex_offset + 2, vertex_offset+6, vertex_offset+1));
    }

    if (face_mask & (1u << 5)) {
        // Arbitrarily chosen left
        obj_faces.push_back(glm::uvec3(vertex_offset + 3, vertex_offset, vertex_offset + 5));
        obj_faces.push_back(glm::uvec3(vertex_offset + 7, vertex_offset + 3, vertex_offset + 5));
    }
}


bool terrain_cell_solid(const glm::vec3& cell, const PerlinNoise* pn)
{
    if (cell.y < 0 || cell.y >= 50) return false;
    if (cell.y == 0) return true;
    return pn->octaveNoise(cell.x / 30.0 + .01, cell.y / 30.0 + .01,
                           cell.z / 30.0 + .01, 3) > 0;
}

float terrain_surface_height(const glm::vec3& position, const PerlinNoise* pn)
{
    glm::vec3 cell = kTileLen * glm::floor(position / kTileLen);
    for (cell.y = 45; cell.y >= 0; cell.y -= kTileLen) {
        if (terrain_cell_solid(cell, pn)) return cell.y + kTileLen;
    }
    return kTileLen;
}

namespace {
void append_floor_cell(std::vector<glm::vec4>& vertices, std::vector<glm::uvec3>& faces,
                       const glm::vec3& cell, const glm::vec3& offset, const PerlinNoise* pn)
{
    if (terrain_cell_solid(cell + offset, pn))
        generate_geometry_helper(vertices, faces, glm::vec4(cell, 1), vertices.size());
}
}

void create_floor(std::vector<glm::vec4>& vertices, std::vector<glm::uvec3>& faces,
                  const glm::vec3& displacement, const PerlinNoise* pn)
{
    constexpr auto columns = static_cast<int>(100 / kTileLen);
    constexpr auto layers = static_cast<int>(50 / kTileLen);
    const glm::vec3 offset = kTileLen * glm::floor(displacement / kTileLen);
    vertices.clear();
    faces.clear();
    for (int z = 0; z < columns; ++z)
        for (int y = 0; y < layers; ++y)
            for (int x = 0; x < columns; ++x)
                append_floor_cell(vertices, faces, glm::vec3(x, y, z) * kTileLen, offset, pn);
}

bool TerrainMeshCache::update(const glm::vec3& origin)
{
    const auto cell_origin = kTileLen * glm::floor(origin / kTileLen);
    if (valid_ && cell_origin == origin_) return false;
    create_floor(vertices_, faces_, cell_origin, noise_);
    batches_.clear();
    // Each generated cube owns eight consecutive vertices; keep its face range
    // intact so the flattened GPU mesh and the terrain fingerprint stay stable.
    std::size_t previous_cell = vertices_.size();
    for (std::size_t triangle = 0; triangle < faces_.size(); ++triangle) {
        const auto cell = (faces_[triangle].x / 8) * 8;
        if (cell == previous_cell) {
            ++batches_.back().triangle_count;
            continue;
        }
        const auto minimum = glm::vec3(vertices_[cell]);
        batches_.emplace_back(minimum, minimum + glm::vec3(kTileLen), triangle, 1);
        previous_cell = cell;
    }
    fingerprint_ = terrain_mesh_fingerprint(vertices_, faces_);
    origin_ = cell_origin;
    valid_ = true;
    return true;
}

namespace {
template<typename IsSolid>
void append_cloud_cell(std::vector<glm::vec4>& vertices, std::vector<glm::uvec3>& faces,
                       const glm::vec4& origin, const glm::ivec3& cell, const IsSolid& solid)
{
    if (!solid(cell.x, cell.y, cell.z)) return;
    const std::array<glm::ivec3, 6> neighbors = {{{0,0,-1}, {0,0,1}, {0,1,0}, {0,-1,0}, {1,0,0}, {-1,0,0}}};
    unsigned mask = 0;
    for (std::size_t side = 0; side < neighbors.size(); ++side) {
        const auto neighbor = cell + neighbors[side];
        if (!solid(neighbor.x, neighbor.y, neighbor.z)) mask |= 1u << side;
    }
    generate_geometry_helper(vertices, faces, origin, vertices.size(), mask);
}
}

void create_clouds(std::vector<glm::vec4>& vertices, std::vector<glm::uvec3>& faces,
                   const glm::vec3& displacements, const PerlinNoise* pn)
{
    constexpr auto width = static_cast<int>(2000.0f / kTileLen);
    constexpr auto height = static_cast<int>(50.0f / kTileLen);
    std::vector<unsigned char> occupied(width * height * width, 0);
    auto index = [](int x, int y, int z) { return (z * height + y) * width + x; };
    auto origin = [](int x, int y, int z) {
        return glm::vec4(-1000.0f + static_cast<float>(x) * kTileLen, 200.0f + static_cast<float>(y) * kTileLen,
                         -1000.0f + static_cast<float>(z) * kTileLen, 1.0f);
    };
    const glm::vec3 offset = kTileLen * glm::floor(displacements / kTileLen);
    for (int z = 0; z < width; ++z) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                const auto pos = origin(x, y, z);
                occupied[index(x, y, z)] = pn->octaveNoise(
                    1/30.0f * (double(pos.x) + offset.x) + .01,
                    1/30.0f * (double(pos.y) + offset.y) + .01,
                    1/30.0f * (double(pos.z) + offset.z) + .01, 3) > 0.5;
            }
        }
    }
    auto solid = [&occupied, &index](int x, int y, int z) {
        return x >= 0 && x < width && y >= 0 && y < height && z >= 0 && z < width
            && occupied[index(x, y, z)];
    };
    vertices.clear();
    faces.clear();
    for (int z = 0; z < width; ++z) {
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                append_cloud_cell(vertices, faces, origin(x, y, z), {x, y, z}, solid);
            }
        }
    }
}

void create_satelite(std::vector<glm::vec4>& satelite_vertices, std::vector<glm::uvec3>& satelite_faces){
    satelite_vertices.clear();
    satelite_faces.clear();

    float satelite_width = 100.0f;

    float init_x = 500.0f;
    float init_y = 50.0f;
    float init_z = 0.0f;
    float vertex_offset = 0.0f;

    /*0*/ satelite_vertices.push_back(glm::vec4(init_x, init_y, init_z, 1));
    /*1*/ satelite_vertices.push_back(glm::vec4(init_x + satelite_width, init_y, init_z, 1));
    /*2*/ satelite_vertices.push_back(glm::vec4(init_x + satelite_width, init_y + satelite_width, init_z, 1));
    /*3*/ satelite_vertices.push_back(glm::vec4(init_x, init_y + satelite_width, init_z, 1));

    /*4*/ satelite_vertices.push_back(glm::vec4(init_x + satelite_width, init_y, init_z + satelite_width, 1));
    /*5*/ satelite_vertices.push_back(glm::vec4(init_x, init_y, init_z + satelite_width, 1));
    /*6*/ satelite_vertices.push_back(glm::vec4(init_x + satelite_width, init_y + satelite_width, init_z + satelite_width, 1));
    /*7*/ satelite_vertices.push_back(glm::vec4(init_x, init_y + satelite_width, init_z + satelite_width, 1));

    // Arbitrarily chosen front
    satelite_faces.push_back(glm::uvec3(vertex_offset + 2, vertex_offset + 1, vertex_offset));
    satelite_faces.push_back(glm::uvec3(vertex_offset + 3, vertex_offset + 2, vertex_offset));

    // Arbitrarily chosen back
    satelite_faces.push_back(glm::uvec3(vertex_offset + 7, vertex_offset + 5, vertex_offset + 4));
    satelite_faces.push_back(glm::uvec3(vertex_offset + 6, vertex_offset + 7, vertex_offset + 4));

    // Arbitrarily chosen top
    satelite_faces.push_back(glm::uvec3(vertex_offset + 6, vertex_offset+2, vertex_offset+3));
    satelite_faces.push_back(glm::uvec3(vertex_offset + 7, vertex_offset+6, vertex_offset+3));

    // Arbitrarily chosen bottom
    satelite_faces.push_back(glm::uvec3(vertex_offset+1, vertex_offset+4, vertex_offset+5));
    satelite_faces.push_back(glm::uvec3(vertex_offset, vertex_offset+1, vertex_offset+5));

    // Arbitrarily chosen right
    satelite_faces.push_back(glm::uvec3(vertex_offset + 6, vertex_offset+4, vertex_offset+1));
    satelite_faces.push_back(glm::uvec3(vertex_offset + 2, vertex_offset+6, vertex_offset+1));

    // Arbitrarily chosen left
    satelite_faces.push_back(glm::uvec3(vertex_offset + 3, vertex_offset, vertex_offset + 5));
    satelite_faces.push_back(glm::uvec3(vertex_offset + 7, vertex_offset + 3, vertex_offset + 5));
}


std::uint64_t terrain_mesh_fingerprint(const std::vector<glm::vec4>& vertices,
                                       const std::vector<glm::uvec3>& faces)
{
    std::uint64_t hash = 14695981039346656037ULL;
    auto mix = [&hash](std::uint32_t value) {
        hash = (hash ^ value) * 1099511628211ULL;
    };
    // Terrain positions are integer tile coordinates. Hash components explicitly
    // so padding and GLM alignment cannot affect the fingerprint.
    for (const auto vertex : vertices) {
        mix(static_cast<std::uint32_t>(static_cast<std::int32_t>(vertex.x)));
        mix(static_cast<std::uint32_t>(static_cast<std::int32_t>(vertex.y)));
        mix(static_cast<std::uint32_t>(static_cast<std::int32_t>(vertex.z)));
    }
    for (const auto face : faces) {
        mix(face.x); mix(face.y); mix(face.z);
    }
    return hash;
}

FrustumPlanes extract_frustum_planes(const glm::mat4& clip)
{
    auto row = [&](int i) { return glm::vec4(clip[0][i], clip[1][i], clip[2][i], clip[3][i]); };
    const auto w = row(3);
    FrustumPlanes planes = {w + row(0), w - row(0), w + row(1), w - row(1), w + row(2), w - row(2)};
    for (auto& plane : planes) plane /= glm::length(glm::vec3(plane));
    return planes;
}

bool intersects_frustum(const FrustumPlanes& planes, const glm::vec3& minimum, const glm::vec3& maximum)
{
    const auto center = (minimum + maximum) * .5f;
    const auto extent = (maximum - minimum) * .5f;
    return std::none_of(planes.begin(), planes.end(), [&](const auto& plane) {
        const auto normal = glm::vec3(plane);
        const float radius = glm::dot(glm::abs(normal), extent);
        return glm::dot(normal, center) + plane.w + radius < -0.001f;
    });
}

std::vector<MeshBatch> batch_cloud_faces(const std::vector<glm::vec4>& vertices,
                                        std::vector<glm::uvec3>& faces)
{
    constexpr float batch_width = 80.0f;
    std::map<std::pair<int, int>, std::vector<glm::uvec3>> groups;
    for (const auto face : faces) {
        const auto cell = vertices[(face.x / 8) * 8];
        const auto key = std::make_pair(static_cast<int>(std::floor(cell.x / batch_width)),
                                        static_cast<int>(std::floor(cell.z / batch_width)));
        groups[key].push_back(face);
    }
    std::vector<MeshBatch> batches;
    faces.clear();
    for (const auto& group : groups) {
        const auto& triangles = group.second;
        auto minimum = glm::vec3(vertices[(triangles.front().x / 8) * 8]);
        auto maximum = minimum + glm::vec3(kTileLen);
        for (const auto face : triangles) {
            const auto cell = glm::vec3(vertices[(face.x / 8) * 8]);
            minimum = glm::min(minimum, cell);
            maximum = glm::max(maximum, cell + glm::vec3(kTileLen));
        }
        batches.emplace_back(minimum, maximum, faces.size(), triangles.size());
        faces.insert(faces.end(), triangles.begin(), triangles.end());
    }
    return batches;
}

void cull_mesh_batches(const std::vector<MeshBatch>& batches, const glm::mat4& clip,
                       std::vector<MeshBatch>& visible_batches)
{
    const auto planes = extract_frustum_planes(clip);
    visible_batches.clear();
    for (const auto& batch : batches) {
        if (intersects_frustum(planes, batch.minimum, batch.maximum)) visible_batches.push_back(batch);
    }
}

void create_flat_shaded_mesh(const std::vector<glm::vec4>& vertices,
                             const std::vector<glm::uvec3>& faces,
                             std::vector<glm::vec4>& positions,
                             std::vector<glm::vec3>& normals)
{
    positions.clear();
    normals.clear();
    positions.reserve(faces.size() * 3);
    normals.reserve(faces.size() * 3);
    for (const auto face : faces) {
        const auto a = vertices[face.x];
        const auto b = vertices[face.y];
        const auto c = vertices[face.z];
        const auto normal = glm::normalize(glm::cross(glm::vec3(b - a), glm::vec3(c - a)));
        for (const auto index : {face.x, face.y, face.z}) {
            positions.push_back(vertices[index]);
            normals.push_back(normal);
        }
    }
}
