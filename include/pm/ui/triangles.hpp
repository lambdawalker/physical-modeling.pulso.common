// SPDX-License-Identifier: MIT
#pragma once
#include "web_scene.hpp"
#include <algorithm>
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

// Source-over for a polar-pattern triangle with fixed coverage 48/255.
// bg and the return value are premultiplied packed RGB (ARGB or ABGR according
// to the caller); fg supplies straight RGB. Composite over the destination
// before discarding alpha in a portable RGB framebuffer.
inline std::uint32_t blendPattern(std::uint32_t bg,std::uint32_t fg){
    unsigned out=(48+((bg>>24)*207+127)/255)<<24;
    for(unsigned k=0;k<24;k+=8)
        out|=((((bg>>k)&255)*207+((fg>>k)&255)*48+127)/255)<<k;
    return out;
}
inline std::uint32_t compositeRGB(std::uint32_t source,std::uint32_t destination){
    unsigned inverse=255-(source>>24),out=0;
    for(unsigned k=0;k<24;k+=8)
        out|=std::min(255u,((source>>k)&255)+(((destination>>k)&255)*inverse+127)/255)<<k;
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
