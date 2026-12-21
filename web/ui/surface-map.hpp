// SPDX-License-Identifier: MIT
#pragma once
#include <emscripten.h>
#include "pm/play/execution_model.hpp"
namespace pm::ui::browser {
// Capture Module.pulsoSurface in the product's aim.surface or surface catalog.
// Each call replaces the object; previous layout snapshots remain independent.
inline void surface(const execution::Surface& s){
    EM_ASM({Module.pulsoSurface=({shape:$0,topWidth:$1,bottomWidth:$2,innerRadius:$3,angleOffset:$4,angleDirection:$5,radialDirection:$6,exponent:$7,rows:[]});},int(s.shape),s.topWidth,s.bottomWidth,s.innerRadius,s.angleOffset,s.angleDirection,s.radialDirection,s.exponent);
    for(auto row:s.rows)EM_ASM({Module.pulsoSurface.rows.push([$0,$1]);},row.y,row.width);
}
}
