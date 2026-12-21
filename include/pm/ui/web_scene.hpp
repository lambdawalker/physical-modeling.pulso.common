// SPDX-License-Identifier: MIT
#pragma once
// Optional browser scene handoff. Desktop renderers compile this to a no-op.
#ifdef PULSO_BROWSER_UI
#include <vector>
#include <cstdint>
#include <cstddef>
namespace pm::ui::browser {
struct Vertex {float x,y,z;uint32_t color;};
inline bool sceneOnly=false;
inline std::vector<Vertex> vertices;
inline float x=28,y=135,width=604,height=376;
inline unsigned revision=0;
template<class Mesh,class Rect>bool capture(const Mesh& mesh,Rect rect){
    if(!sceneOnly)return false;
    vertices.resize(mesh.triangles.size());
    for(std::size_t i=0;i<vertices.size();++i){const auto& v=mesh.triangles[i];vertices[i]={v.x,v.y,v.z,v.color};}
    x=rect.x;y=rect.y;width=rect.w;height=rect.h;++revision;return true;
}
}
#else
namespace pm::ui::browser {
inline constexpr bool sceneOnly=false;
template<class Mesh,class Rect>constexpr bool capture(const Mesh&,Rect){return false;}
}
#endif
