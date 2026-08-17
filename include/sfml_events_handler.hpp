#pragma once

#include <SFML/Graphics.hpp>
#include <stdexec/execution.hpp>

#include <exception>
#include <print>
#include <utility>

#include "types_core.hpp"

class SfmlEventHandler {
public:
    template <typename Receiver>
    struct OperationState {
        using operation_state_concept = stdexec::operation_state_tag;

        Receiver receiver_;
        sf::RenderWindow &window_;
        RenderSettings render_settings_;
        AppState &state_;

        static constexpr float ZOOM_INTERVAL_MS = 100.0f;

        template <typename R>
        explicit OperationState(R &&r, sf::RenderWindow &window, RenderSettings render_settings, AppState &state)
            : receiver_{std::forward<R>(r)}, window_{window}, render_settings_{render_settings}, state_{state} {}

        void start() & noexcept {
            try {
                HandleEvents();
                if (state_.should_exit) {
                    stdexec::set_stopped(std::move(receiver_));
                    return;
                }
                HandleMouseZoom();
                HandleAutoZoom();
            } catch (...) {
                stdexec::set_error(std::move(receiver_), std::current_exception());
                return;
            }
            stdexec::set_value(std::move(receiver_));
        }

    private:
        // Множитель масштаба за один шаг зума: чем ближе к 1.0, тем плавнее
        static constexpr double MOUSE_ZOOM_FACTOR = 0.8;
        static constexpr double AUTO_ZOOM_FACTOR = 0.95;

        void HandleEvents() {
            while (const auto event = window_.pollEvent()) {
                if (event->is<sf::Event::Closed>()) {
                    state_.should_exit = true;
                } else if (const auto *key = event->getIf<sf::Event::KeyPressed>()) {
                    HandleKeyPress(*key);
                } else if (const auto *mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                    HandleMousePress(*mouse);
                } else if (const auto *mouse = event->getIf<sf::Event::MouseButtonReleased>()) {
                    HandleMouseRelease(*mouse);
                }
            }
        }

        void HandleKeyPress(const sf::Event::KeyPressed &key) {
            if (key.code == sf::Keyboard::Key::X) {
                state_.auto_zoom_enabled = !state_.auto_zoom_enabled;
                std::println("Auto zoom: {}", state_.auto_zoom_enabled ? "ON" : "OFF");
            } else if (key.code == sf::Keyboard::Key::C) {
                state_.viewport = AppState::INITIAL_VIEWPORT;
                state_.auto_zoom_enabled = false;
                state_.need_rerender = true;
                std::println("View reset to initial");
            }
        }

        void HandleMousePress(const sf::Event::MouseButtonPressed &mouse) {
            if (mouse.button == sf::Mouse::Button::Left) {
                state_.left_mouse_pressed = true;
            } else if (mouse.button == sf::Mouse::Button::Right) {
                state_.right_mouse_pressed = true;
            }
        }

        void HandleMouseRelease(const sf::Event::MouseButtonReleased &mouse) {
            if (mouse.button == sf::Mouse::Button::Left) {
                state_.left_mouse_pressed = false;
            } else if (mouse.button == sf::Mouse::Button::Right) {
                state_.right_mouse_pressed = false;
            }
        }

        // Пока кнопка удерживается, зум повторяется не чаще одного шага за ZOOM_INTERVAL_MS
        void HandleMouseZoom() {
            if (!state_.left_mouse_pressed && !state_.right_mouse_pressed) {
                return;
            }
            if (!ZoomIntervalElapsed()) {
                return;
            }

            const sf::Vector2i position = sf::Mouse::getPosition(window_);
            ZoomToPoint(position.x, position.y, state_.left_mouse_pressed, MOUSE_ZOOM_FACTOR);
            state_.zoom_clock.restart();
        }

        void HandleAutoZoom() {
            if (!state_.auto_zoom_enabled) {
                return;
            }
            if (!ZoomIntervalElapsed()) {
                return;
            }

            ZoomToComplexPoint(AppState::AUTO_ZOOM_TARGET_X, AppState::AUTO_ZOOM_TARGET_Y, true, AUTO_ZOOM_FACTOR);
            state_.zoom_clock.restart();
        }

        [[nodiscard]] bool ZoomIntervalElapsed() const {
            return static_cast<float>(state_.zoom_clock.getElapsedTime().asMilliseconds()) >= ZOOM_INTERVAL_MS;
        }

        void ZoomToPoint(int pixel_x, int pixel_y, bool zoom_in, double factor = 0.8) {
            const double target_x = state_.viewport.x_min +
                                    (static_cast<double>(pixel_x) / render_settings_.width) * state_.viewport.width();
            const double target_y = state_.viewport.y_min +
                                    (static_cast<double>(pixel_y) / render_settings_.height) * state_.viewport.height();

            const double zoom_factor = zoom_in ? factor : (1.0 / factor);
            const double new_width = state_.viewport.width() * zoom_factor;
            const double new_height = state_.viewport.height() * zoom_factor;

            // Точка под курсором остаётся на месте: сохраняем её относительное положение в кадре
            const double relative_x = (target_x - state_.viewport.x_min) / state_.viewport.width();
            const double relative_y = (target_y - state_.viewport.y_min) / state_.viewport.height();

            state_.viewport.x_min = target_x - relative_x * new_width;
            state_.viewport.x_max = state_.viewport.x_min + new_width;
            state_.viewport.y_min = target_y - relative_y * new_height;
            state_.viewport.y_max = state_.viewport.y_min + new_height;
            state_.need_rerender = true;
        }

        // Зум к точке, заданной в координатах комплексной плоскости: она становится центром кадра
        void ZoomToComplexPoint(double target_x, double target_y, bool zoom_in, double factor) {
            const double zoom_factor = zoom_in ? factor : (1.0 / factor);
            const double half_width = state_.viewport.width() * zoom_factor / 2.0;
            const double half_height = state_.viewport.height() * zoom_factor / 2.0;

            state_.viewport.x_min = target_x - half_width;
            state_.viewport.x_max = target_x + half_width;
            state_.viewport.y_min = target_y - half_height;
            state_.viewport.y_max = target_y + half_height;
            state_.need_rerender = true;
        }
    };

    // Без этого объявления stdexec не считает класс сендером: enable_sender<SfmlEventHandler> будет false
    using sender_concept = stdexec::sender_tag;

    sf::RenderWindow &window_;
    RenderSettings render_settings_;
    AppState &state_;

    SfmlEventHandler(sf::RenderWindow &window, RenderSettings render_settings, AppState &state)
        : window_{window}, render_settings_{render_settings}, state_{state} {}

    template <stdexec::receiver Receiver>
    auto connect(Receiver receiver) const -> OperationState<Receiver> {
        return OperationState<Receiver>{std::move(receiver), window_, render_settings_, state_};
    }

    template <class Self, class... Env>
    static consteval auto get_completion_signatures()
        -> stdexec::completion_signatures<stdexec::set_value_t(), stdexec::set_stopped_t(),
                                          stdexec::set_error_t(std::exception_ptr)> {
        return {};
    }
};
