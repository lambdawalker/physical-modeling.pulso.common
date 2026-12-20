// SPDX-License-Identifier: MIT
#include "pm/ui/file_drag.hpp"
#include <emscripten.h>
namespace pm::ui {
struct FileDrag::Impl {};
FileDrag::FileDrag() = default;
FileDrag::~FileDrag() = default;
// Browser security does not permit dragging a local pathname into another app.
// The same native export action downloads the generated MIDI file instead.
void FileDrag::start(const char* path) {
    EM_ASM({
        try {
            const path=UTF8ToString($0); const bytes=FS.readFile(path);
            const url=URL.createObjectURL(new Blob([bytes],{type:'audio/midi'}));
            const link=document.createElement('a');link.href=url;link.download=path.split('/').pop();
            link.click();setTimeout(()=>URL.revokeObjectURL(url),1000);
        } catch(e) { Module.onStatus?.('Export failed: '+e.message); }
    },path);
}
void FileDrag::poll() {}
}
