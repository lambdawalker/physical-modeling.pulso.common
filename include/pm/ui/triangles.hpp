// SPDX-License-Identifier: MIT
#pragma once
#include "web_scene.hpp"
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace pm::ui {

// Visible coordinates are centered, with positive y up. z < 1 is in front
// of the far plane. Color follows the editor mesh convention (ABGR).
struct Vertex {
    float x, y, z;
    std::uint32_t color;
};

inline std::uint32_t blendPattern(std::uint32_t bg,std::uint32_t fg){
    if(!(bg>>24))return (fg&0xffffffu)|(48u<<24);
    unsigned out=0xff000000;
    for(unsigned k=0;k<24;k+=8)
        out|=((((bg>>k)&255)*207+((fg>>k)&255)*48)/255)<<k;
    return out;
}

struct Hit {
    std::size_t first; // Index of the first vertex, as used by Mesh::articulation.
    float depth;
    float u, v;
};

// The editor supplies its own vertex type and mapping to playable regions.
// Hit-test the same projected triangles in both backends. In a depth tie
// retain the first triangle, matching the renderer's strict less-than test.
template<class V>
bool hitTriangle(const V& a, const V& b, const V& c, float x, float y,
                 std::size_t first, Hit& closest) noexcept {
    if constexpr(requires { a.color; })if((a.color>>24)==48)return false;
    const float det = (b.x-a.x)*(c.y-a.y) - (b.y-a.y)*(c.x-a.x);
    if (std::abs(det) < .001f) return false;
    const float dx = x-a.x, dy = y-a.y;
    const float u = (dx*(c.y-a.y) - dy*(c.x-a.x)) / det;
    const float v = ((b.x-a.x)*dy - (b.y-a.y)*dx) / det;
    if (u < 0 || v < 0 || u+v > 1) return false;
    const float z = a.z + u*(b.z-a.z) + v*(c.z-a.z);
    if (!(z < closest.depth)) return false;
    closest = {first, z, u, v};
    return true;
}

template<class Mesh>
int pick(const Mesh& mesh, float x, float y) {
    const auto& vertices = mesh.triangles;
    Hit closest{0, 1, 0, 0};
    for (std::size_t i = 0; i + 2 < vertices.size(); i += 3)
        hitTriangle(vertices[i], vertices[i+1], vertices[i+2], x, y, i, closest);
    return closest.depth < 1 ? mesh.articulation(closest.first) : -1;
}

} // namespace pm::ui
