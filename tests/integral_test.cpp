#include <gtest/gtest.h>

#include <exec/static_thread_pool.hpp>
#include <stdexec/execution.hpp>

#include <memory>

#include "main.hpp"
#include "mandelbrot_sender.hpp"
#include "sfml_display_sender.hpp"
#include "sfml_events_handler.hpp"
#include "types_core.hpp"

TEST(MandelbrotPipeline, ComputeAndDisplayOneFrame) {
    exec::static_thread_pool compute_pool{2};
    exec::static_thread_pool sfml_thread{1};

    auto compute_sched = compute_pool.get_scheduler();
    auto sfml_sched = sfml_thread.get_scheduler();
    RenderSettings settings{.width = 800, .height = 600, .max_iterations = 100, .escape_radius = 2.0};
    std::unique_ptr<SfmlState> state;

    auto initialize = ex::on(sfml_sched, ex::just() | ex::then([&] { state = std::make_unique<SfmlState>(settings); }));
    ASSERT_NO_THROW({ ex::sync_wait(std::move(initialize)); });
    ASSERT_NE(state, nullptr);
    ASSERT_TRUE(state->window.isOpen());

    auto process_frame = MakeProcessFrameSender(sfml_sched, compute_sched, *state);
    ASSERT_NO_THROW({ ex::sync_wait(std::move(process_frame)); });

    auto shutdown = ex::on(sfml_sched, ex::just() | ex::then([&] {
                                           state->window.close();
                                           state.reset();
                                       }));
    ASSERT_NO_THROW({ ex::sync_wait(std::move(shutdown)); });
    ASSERT_EQ(state, nullptr);
}