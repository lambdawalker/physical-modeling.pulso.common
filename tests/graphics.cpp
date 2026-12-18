// SPDX-License-Identifier: MIT
#include "pm/ui/bgfx_renderer.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <vector>

struct TestMesh {
    std::vector<pm::ui::Vertex> triangles;
    void build(int) {
        triangles = {{-40,-40,.4f,0xffaaaaff},{40,-40,.4f,0xffaaaaff},{0,40,.4f,0xffaaaaff}};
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
    assert(renderer.draw(0,pixels.data(),64,64,&two));
    assert(pixels[32*64+32] && !pixels[0]);
    renderer.close(&one);
    assert(renderer.draw(0,pixels.data(),96,96,&two));
    std::printf("Shared offscreen renderer passed on %s\n",renderer.backend);
    renderer.close(&two);
    assert(!renderer.draw(0,pixels.data()));
}
