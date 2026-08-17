#pragma once

#include "types_sfml.hpp"

#include <stdexec/execution.hpp>

#include <print>

namespace render {

inline void DisplayFrame(SfmlState &st, FrameBuffer *fb) {
    st.texture.update(fb->rgba.data());

    st.window.clear();
    st.window.draw(st.sprite);
    st.window.display();
}

inline auto MakeSfmlDisplaySender(SfmlState &st) {
    static AvrTimeCounter time_counter;

    return stdexec::then([&](FrameBuffer *fb) {
        time_counter.Start();
        DisplayFrame(st, fb);
        time_counter.End();
        if (time_counter.Count() % 10 == 0) {
            std::println("Average display time: {} ms over {} frames", time_counter.GetAvr(), time_counter.Count());
        }
    });
}

}  // namespace render
