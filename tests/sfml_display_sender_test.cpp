#include "sfml_display_sender.hpp"

#include <exec/static_thread_pool.hpp>

#include <gtest/gtest.h>

#include <print>

TEST(SfmlDisplay, DisplayFrameRunsOnSfmlThread) {
    RenderSettings settings;
    settings.width = 800;
    settings.height = 600;

    std::exception_ptr exception;
    bool window_open = false;
    std::thread sfml_thread([&] {
        try {
            SfmlState state(settings);
            window_open = state.window.isOpen();
            render::DisplayFrame(state, &state.fb);
            state.window.close();
        } catch (...) {
            exception = std::current_exception();
        }
    });

    sfml_thread.join();
    ASSERT_TRUE(window_open);

    if (exception) {
        std::rethrow_exception(exception);
    }
}

TEST(SfmlDisplaySender, RunsOnSfmlThread) {
    RenderSettings settings;
    settings.width = 800;
    settings.height = 600;

    std::exception_ptr exception;
    bool window_open = false;
    std::thread sfml_thread([&] {
        try {
            SfmlState state(settings);
            window_open = state.window.isOpen();
            auto sender = stdexec::just(&state.fb) | render::MakeSfmlDisplaySender(state);
            stdexec::sync_wait(std::move(sender));
            state.window.close();
        } catch (...) {
            exception = std::current_exception();
        }
    });

    sfml_thread.join();
    ASSERT_TRUE(window_open);

    if (exception) {
        std::rethrow_exception(exception);
    }
}

TEST(SfmlDisplaySender, DisplaysFrameOnSfmlScheduler) {
    exec::static_thread_pool sfml_thread(1);
    auto sfml_sched = sfml_thread.get_scheduler();
    RenderSettings settings{.width = 800, .height = 600, .max_iterations = 100, .escape_radius = 2.0};
    
    std::unique_ptr<SfmlState> state;
    auto initialize = stdexec::on(
        sfml_sched, stdexec::just() | stdexec::then([&] { state = std::make_unique<SfmlState>(settings); }));

    ASSERT_NO_THROW({ stdexec::sync_wait(std::move(initialize)); });
    ASSERT_NE(state, nullptr);
    auto display = stdexec::on(sfml_sched, stdexec::just(&state->fb) | render::MakeSfmlDisplaySender(*state));
    EXPECT_NO_THROW({ stdexec::sync_wait(std::move(display)); });
    auto shutdown = stdexec::on(sfml_sched, stdexec::just() | stdexec::then([&] {
                                           state->window.close();
                                           state.reset();
                                       }));
    EXPECT_NO_THROW({ stdexec::sync_wait(std::move(shutdown)); });
}