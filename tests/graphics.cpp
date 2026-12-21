// SPDX-License-Identifier: MIT
#include "pm/ui/bgfx_renderer.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <vector>

struct TestMesh {
    std::vector<pm::ui::Vertex> triangles;
    inline static const TestMesh* latest=nullptr;
    void build(int mode) {
        latest=this;
        triangles = {{-40,-40,.4f,0xffaaaaff},{40,-40,.4f,0xffaaaaff},{0,40,.4f,0xffaaaaff}};
        if(mode)triangles={
            {-25,-25,-.5f,0xff141ef0},{25,-25,-.5f,0xff141ef0},{0,25,-.5f,0xff141ef0},
            {-35,-35,.4f,0xffe62814},{35,-35,.4f,0xffe62814},{35,35,.4f,0xffe62814},
            {-35,-35,.4f,0xffe62814},{35,35,.4f,0xffe62814},{-35,35,.4f,0xffe62814},
            {-64,-64,1.2f,0xff14e61e},{64,-64,1.2f,0xff14e61e},{64,64,1.2f,0xff14e61e},
            {-64,-64,1.2f,0xff14e61e},{64,64,1.2f,0xff14e61e},{-64,64,1.2f,0xff14e61e}};
    }
};

int main() {
    using Renderer = pm::ui::BgfxRenderer<TestMesh,128,128>;
    Renderer renderer;
    Renderer::Surface one, two;
    std::array<std::uint32_t, 128*128> pixels{};
    assert(!renderer.draw(0,pixels.data()));
    renderer.open();
    renderer.open();
    assert(!renderer.draw(0,pixels.data(),0,128,&one));
    assert(renderer.draw(0,pixels.data(),128,128,&one));
    assert(pixels[64*128+64] && !pixels[0]);
    assert(renderer.draw(1,pixels.data(),128,128,&one));
    assert((pixels[64*128+64]&0xffffff)==0xf01e14); // negative foreground wins
    assert((pixels[64*128+96]&0xffffff)==0x1428e6); // positive background remains
    assert(pixels[10*128+10]==0); // far quad cannot fill otherwise empty pixels
    for(auto pixel:pixels)assert((pixel&0xffffff)!=0x1ee614); // far green is clipped
    assert(TestMesh::latest->triangles.front().z==-.5f); // picker coordinates unchanged
    assert(renderer.draw(0,pixels.data(),64,64,&two));
    assert(pixels[32*64+32] && !pixels[0]);
    renderer.close(&one);
    assert(renderer.draw(0,pixels.data(),96,96,&two));
    std::printf("Shared offscreen renderer passed on %s\n",renderer.backend);
    renderer.close(&two);
    assert(!renderer.draw(0,pixels.data()));
}
