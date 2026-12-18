// SPDX-License-Identifier: MIT
#pragma once
#include <memory>

namespace pm::ui {

// Optional native file export. Create, poll and destroy on the editor thread.
// The implementation lives in src/file_drag.cpp to isolate platform headers.
class FileDrag {
    struct Impl;
    std::unique_ptr<Impl> impl_;
public:
    FileDrag();
    ~FileDrag();
    FileDrag(const FileDrag&) = delete;
    FileDrag& operator=(const FileDrag&) = delete;

    void start(const char* absoluteUtf8Path);
    void poll();
};

} // namespace pm::ui
