#include <chrono>
#include <memory>
#include <print>
#include <thread>
#include <utility>

#include <SFML/Graphics.hpp>

#include <exec/any_sender_of.hpp>
#include <exec/repeat_until.hpp>
#include <exec/static_thread_pool.hpp>
#include <stdexec/execution.hpp>

#include "mandelbrot_sender.hpp"
#include "sfml_display_sender.hpp"
#include "sfml_events_handler.hpp"
#include "types_sfml.hpp"

using namespace std::chrono_literals;
namespace ex = stdexec;

class WaitForFPS {
public:
    static constexpr float TARGET_FPS = 60.0f;
    static constexpr float FRAME_TIME_MS = 1000.0f / TARGET_FPS;

    explicit WaitForFPS(FrameClock &frame_clock, unsigned int target_fps)
        : frame_clock_(frame_clock), frame_time_(1000ms / std::max(1u, target_fps)) {}

    void operator()() {
        auto cur_frame_duration = frame_clock_.GetFrameTime();

        if (cur_frame_duration < frame_time_) {
            std::this_thread::sleep_for(frame_time_ - cur_frame_duration);
        }
        frame_clock_.Reset();
    }

private:
    FrameClock &frame_clock_;
    const std::chrono::milliseconds frame_time_ = 1ms;
};

inline auto MakeProcessFrameSender(auto sfml_sched, auto compute_sched, SfmlState &state) {
    using FrameSender =
        exec::any_receiver_ref<ex::completion_signatures<ex::set_value_t(FrameBuffer *), ex::set_stopped_t(),
                                                         ex::set_error_t(std::exception_ptr)>>::any_sender<>;

    return ex::starts_on(
        sfml_sched,

        SfmlEventHandler{state.window, state.render_settings, state.app_state}

            | ex::then([&state] { return &state.fb; })

            | ex::let_value([&state, compute_sched](FrameBuffer *fb) -> FrameSender {
                  if (!std::exchange(state.app_state.need_rerender, false)) {
                      return ex::just(fb);
                  }

                  return ex::just(fb) | ex::continues_on(compute_sched) |
                         mandelbrot::MakeComputeSender(state.render_settings, state.app_state.viewport);
              })

            | ex::continues_on(sfml_sched)

            | render::MakeSfmlDisplaySender(state)

            | ex::then(WaitForFPS{state.frame_clock, static_cast<unsigned int>(WaitForFPS::TARGET_FPS)}));
}

class MandelbrotApp {
public:
    MandelbrotApp() : compute_pool_{std::max(1u, std::thread::hardware_concurrency())}, sfml_thread_{1} {
        std::println("hardware_concurrency: {}\n", std::thread::hardware_concurrency());
    }

    void Run() {
        auto compute_sched = compute_pool_.get_scheduler();
        auto sfml_sched = sfml_thread_.get_scheduler();

        auto initialize =
            ex::on(sfml_sched, ex::just() | ex::then([this] {
                                   state_ = std::make_unique<SfmlState>(RenderSettings{
                                       .width = 800, .height = 600, .max_iterations = 100, .escape_radius = 2.0});
                               }));
        ex::sync_wait(std::move(initialize));

        auto process_frame = MakeProcessFrameSender(sfml_sched, compute_sched, *state_);
        auto repeated_pipeline = std::move(process_frame) | ex::then([this] { return state_->app_state.should_exit; }) |
                                 exec::repeat_effect_until();
        ex::sync_wait(std::move(repeated_pipeline));

        auto shutdown = ex::on(sfml_sched, ex::just() | ex::then([this] {
                                               state_->window.close();
                                               state_.reset();
                                           }));
        ex::sync_wait(std::move(shutdown));
    }

private:
    std::unique_ptr<SfmlState> state_;

    exec::static_thread_pool compute_pool_;
    exec::static_thread_pool sfml_thread_;
};