// SPDX-License-Identifier: MIT
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <bgfx/bgfx.h>
#include "detail/shaders.hpp"
#include "triangles.hpp"

namespace pm::ui {
// One instance per loaded plug-in library. All calls are on the editor side.
// Mesh::build(pose) must emit projected triangles in logical coordinates.
template<class Mesh, int W = 604, int H = 376>
class BgfxRenderer {
    static_assert(W > 0 && H > 0);
    static_assert(sizeof(Vertex) == 16);
    std::mutex guard;
    int clients=0;
    bool initialized=false,ready=false;
public:
    // Each editor owns its targets. Differently sized windows can share
    // the renderer without reallocating textures on every frame.
    struct Surface {
        bgfx::FrameBufferHandle target=BGFX_INVALID_HANDLE;
        bgfx::TextureHandle staging=BGFX_INVALID_HANDLE;
        int w=0,h=0;
        void release(){
            if(bgfx::isValid(target))bgfx::destroy(target);
            if(bgfx::isValid(staging))bgfx::destroy(staging);
            *this=Surface{};
        }
        bool resize(int width,int height){
            if(w==width&&h==height&&bgfx::isValid(target))return true;
            release();
            auto limit=bgfx::getCaps()->limits.maxTextureSize;
            if(width<1||height<1||width>65535||height>65535||unsigned(width)>limit||unsigned(height)>limit)return false;
            using F=bgfx::TextureFormat;
            bgfx::TextureHandle attachments[]={
                bgfx::createTexture2D(width,height,false,1,F::BGRA8,BGFX_TEXTURE_RT),
                bgfx::createTexture2D(width,height,false,1,F::D24S8,BGFX_TEXTURE_RT)};
            if(bgfx::isValid(attachments[0])&&bgfx::isValid(attachments[1]))
                target=bgfx::createFrameBuffer(2,attachments,true);
            if(!bgfx::isValid(target)){
                for(auto handle:attachments)if(bgfx::isValid(handle))bgfx::destroy(handle);
                return false;
            }
            staging=bgfx::createTexture2D(width,height,false,1,F::BGRA8,BGFX_TEXTURE_BLIT_DST|BGFX_TEXTURE_READ_BACK);
            if(!bgfx::isValid(staging)){release();return false;}
            w=width;h=height;return true;
        }
    };
private:
    Surface fallback;
    bgfx::ProgramHandle program=BGFX_INVALID_HANDLE;
    bgfx::VertexLayout layout;
    Mesh mesh;
public:
    const char* backend="Unavailable";
    void open(){
        std::lock_guard<std::mutex> lock(guard);
        if(clients++)return;
        bgfx::Init init;
        init.type=bgfx::RendererType::Vulkan;
        init.swapChain.width=init.swapChain.height=0;
        init.limits.maxEncoders=1;
        init.limits.minTransientVbSize=4096*1024;
        init.limits.minTransientIbSize=16384;
        init.limits.numDrawCalls=64;
        if(!bgfx::init(init))return;
        initialized=true;
        auto api=bgfx::getRendererType();
        bool vk=api==bgfx::RendererType::Vulkan;
        if(!vk && api!=bgfx::RendererType::OpenGL)return;
        layout.begin().add(bgfx::Attrib::Position,3,bgfx::AttribType::Float)
            .add(bgfx::Attrib::Color0,4,bgfx::AttribType::Uint8,true).end();
        auto shader=[](const auto& bytes){return bgfx::createShader(bgfx::copy(bytes,sizeof(bytes)));};
        program=bgfx::createProgram(vk?shader(shaders::spirv_vs):shader(shaders::glsl_vs),
                                     vk?shader(shaders::spirv_fs):shader(shaders::glsl_fs),true);
        ready=bgfx::isValid(program);
        if(ready)backend=bgfx::getRendererName(api);
    }
    void close(Surface* surface=nullptr){
        std::lock_guard<std::mutex> lock(guard);
        if(!clients)return;
        if(surface)surface->release();
        if(--clients || !initialized)return;
        if(bgfx::isValid(program))bgfx::destroy(program);
        fallback.release();
        program=BGFX_INVALID_HANDLE;
        bgfx::shutdown();
        initialized=ready=false;backend="Unavailable";
    }
    template<class Pose>
    bool draw(const Pose& pose,std::uint32_t* pixels,int width=W,int height=H,Surface* surface=nullptr){
        std::lock_guard<std::mutex> lock(guard);
        if(!ready||!pixels||width<=0||height<=0)return false;
        Surface& frame=surface?*surface:fallback;
        if(!frame.resize(width,height))return false;
        auto target=frame.target;
        auto staging=frame.staging;
        mesh.build(pose);
        if(mesh.triangles.empty()||mesh.triangles.size()>UINT32_MAX||mesh.triangles.size()%3)return false;
        auto count=std::uint32_t(mesh.triangles.size());
        if(bgfx::getAvailTransientVertexBuffer(count,layout)<count)return false;
        bgfx::TransientVertexBuffer buffer;
        bgfx::allocTransientVertexBuffer(&buffer,count,layout);
        auto dst=reinterpret_cast<Vertex*>(buffer.data);
        // Software picking accepts z<0. Extend only the GPU near plane while
        // retaining z>=1 as the far cutoff and leaving the source mesh intact.
        float nearDepth=0;
        for(const auto& v:mesh.triangles)if(std::isfinite(v.z))nearDepth=std::min(nearDepth,v.z);
        if(nearDepth<0)nearDepth-=std::max(1.f,std::abs(nearDepth))*1.e-5f;
        unsigned opaque=0;
        for(int overlay=0;overlay<2;overlay++)for(auto v:mesh.triangles){
            if(((v.color>>24)==48)!=overlay)continue;
            opaque+=!overlay;
            v.x*=2.f/W; v.y*=2.f/H;
            v.z=(v.z-nearDepth)/(1.f-nearDepth);
            *dst++=Vertex{v.x,v.y,v.z,v.color};
        }
        bgfx::setViewFrameBuffer(0,target);
        bgfx::setViewRect(0,0,0,width,height);
        bgfx::setViewClear(0,BGFX_CLEAR_COLOR|BGFX_CLEAR_DEPTH,0u,1.f);
        bgfx::setViewMode(0,bgfx::ViewMode::Sequential);
        bgfx::setVertexBuffer(0,&buffer,0,opaque);
        bgfx::setState(BGFX_STATE_WRITE_RGB|BGFX_STATE_WRITE_A|BGFX_STATE_WRITE_Z|BGFX_STATE_DEPTH_TEST_LESS);
        bgfx::submit(0,program);
        if(opaque<count){
            bgfx::setVertexBuffer(0,&buffer,opaque,count-opaque);
            bgfx::setState(BGFX_STATE_WRITE_RGB|BGFX_STATE_WRITE_A|BGFX_STATE_DEPTH_TEST_LESS|BGFX_STATE_BLEND_ALPHA);
            bgfx::submit(0,program);
        }
        bgfx::blit(1,{.handle=staging},{.handle=bgfx::getTexture(target)});
        bgfx::frame();
        auto done=bgfx::read({.handle=staging},pixels);
        while(std::int32_t(bgfx::frame()-done)<0){}
        if(bgfx::getCaps()->originBottomLeft)
            for(int y=0;y<height/2;y++)std::swap_ranges(pixels+y*width,pixels+(y+1)*width,pixels+(height-1-y)*width);
        return true;
    }
};
} // namespace pm::ui
