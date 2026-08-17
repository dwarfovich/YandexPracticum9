#pragma once

#include "mandelbrot_fractal_utils.hpp"
#include "types_sfml.hpp"

#include <stdexec/execution.hpp>

#include <print>

using namespace std::chrono_literals;
namespace ex = stdexec;

namespace mandelbrot {

inline void ComputeRow(FrameBuffer &fb, std::uint32_t y, const RenderSettings &settings,
                       const ViewPort &viewport) noexcept {

    for (std::uint32_t x = 0; x < fb.width; ++x) {
        const Complex c = Pixel2DToComplex(x, y, viewport, fb.width, fb.height);
        const std::uint32_t iterations =
            CalculateIterationsForPoint(c, settings.max_iterations, settings.escape_radius);
        const RgbColor color = IterationsToColor(iterations, settings.max_iterations);

        const std::size_t offset = (static_cast<std::size_t>(y) * fb.width + x) * 4u;
        fb.rgba[offset + 0] = color.r;
        fb.rgba[offset + 1] = color.g;
        fb.rgba[offset + 2] = color.b;
        fb.rgba[offset + 3] = 255u;
    }
}

inline auto MakeComputeSender(RenderSettings settings, ViewPort viewport) {
    static AvrTimeCounter time_counter;
    // clang-format off
    return ex::then([](FrameBuffer *fb) {
               time_counter.Start();
               return fb;
           })
           | ex::bulk(ex::par, settings.height,
                      [settings, viewport](std::uint32_t y, FrameBuffer *fb) noexcept {
                          ComputeRow(*fb, y, settings, viewport);
                      })  
           | ex::then([](FrameBuffer *fb) {
                 time_counter.End();
                 if (time_counter.Count() % 10 == 0) {
                     std::println("\nAverage compute time: {} ms over {} frames", time_counter.GetAvr(),
                                  time_counter.Count());
                 }
                 return fb;
             });
    // clang-format on
}

}  // namespace mandelbrot
