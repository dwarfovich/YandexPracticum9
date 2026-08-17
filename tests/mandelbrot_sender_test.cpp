#include "mandelbrot_sender.hpp"

#include <gtest/gtest.h>

#include <print>

namespace ex = stdexec;
using namespace mandelbrot;

TEST(MakeComputeSenderTest, ComputesFrameCorrectly) {
    RenderSettings settings{.width = 64, .height = 64, .max_iterations = 100, .escape_radius = 2.0};
    ViewPort viewport{.x_min = -2.5, .x_max = 1.5, .y_min = -2.0, .y_max = 2.0};
    FrameBuffer expected = FrameBuffer::Make(settings.width, settings.height);
    FrameBuffer actual = FrameBuffer::Make(settings.width, settings.height);

    for (std::uint32_t y = 0; y < settings.height; ++y) {
        ComputeRow(expected, y, settings, viewport);
    }

    auto sender = ex::just(&actual) | MakeComputeSender(settings, viewport);
    auto result = ex::sync_wait(sender);
    ASSERT_TRUE(result.has_value());
    FrameBuffer *result_buffer = std::get<0>(*result);
    ASSERT_EQ(result_buffer, &actual);
    ASSERT_EQ(actual.rgba.size(), expected.rgba.size());
    EXPECT_EQ(actual.rgba, expected.rgba);
}

TEST(MakeComputeSenderTest, ZeroFrame) {
    RenderSettings settings{.width = 0, .height = 0, .max_iterations = 100, .escape_radius = 2.0};
    ViewPort viewport{.x_min = -2.5, .x_max = 1.5, .y_min = -2.0, .y_max = 2.0};
    FrameBuffer expected = FrameBuffer::Make(settings.width, settings.height);
    FrameBuffer actual = FrameBuffer::Make(settings.width, settings.height);

    for (std::uint32_t y = 0; y < settings.height; ++y) {
        ComputeRow(expected, y, settings, viewport);
    }

    auto sender = ex::just(&actual) | MakeComputeSender(settings, viewport);
    auto result = ex::sync_wait(sender);
    ASSERT_TRUE(result.has_value());
    FrameBuffer *result_buffer = std::get<0>(*result);
    ASSERT_EQ(result_buffer, &actual);
    ASSERT_EQ(actual.rgba.size(), expected.rgba.size());
    EXPECT_EQ(actual.rgba, expected.rgba);
    }

TEST(MakeComputeSenderTest, SmallFrame) {
        RenderSettings settings{.width = 1, .height = 1, .max_iterations = 100, .escape_radius = 2.0};
        ViewPort viewport{.x_min = -2.5, .x_max = 1.5, .y_min = -2.0, .y_max = 2.0};
        FrameBuffer expected = FrameBuffer::Make(settings.width, settings.height);
        FrameBuffer actual = FrameBuffer::Make(settings.width, settings.height);

        for (std::uint32_t y = 0; y < settings.height; ++y) {
            ComputeRow(expected, y, settings, viewport);
        }

        auto sender = ex::just(&actual) | MakeComputeSender(settings, viewport);
        auto result = ex::sync_wait(sender);
        ASSERT_TRUE(result.has_value());
        FrameBuffer *result_buffer = std::get<0>(*result);
        ASSERT_EQ(result_buffer, &actual);
        ASSERT_EQ(actual.rgba.size(), expected.rgba.size());
        EXPECT_EQ(actual.rgba, expected.rgba);
    }