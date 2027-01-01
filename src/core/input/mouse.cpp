module;
module core.input;
import :mouse;
namespace {
constexpr float default_deadzone_counterweight = 0.01f;
constexpr float default_panning_sensitivity = 0.0010f;
constexpr float default_stick_sensitivity = 0.0006f;

}  // namespace

namespace core::input {
Mouse::Mouse(std::string_view engine_name) : InputEngine<MouseButton>(engine_name) {};

void Mouse::PressButton(const MousePosition& position, MouseButton button) {
    SetButtonState(button, m_button_pressed);
    std::scoped_lock lock(m_mutex);
    m_button_pressed = true;
    m_mouse_origin = position;
    m_last_position = position;
}

void Mouse::PressMouseButton(MouseButton button) {
    SetButtonState(button, m_button_pressed);
    std::scoped_lock lock(m_mutex);
    m_button_pressed = true;
}

void Mouse::ReleaseButton(MouseButton button) {
    SetButtonState(button, m_button_pressed);
    std::scoped_lock lock(m_mutex);
    m_button_pressed = false;
    if (!IsMousePanningEnabled()) {
        m_axis.x = 0.0f;
        m_axis.y = 0.0f;
    }
    m_last_motion_change.x = 0;
    m_last_motion_change.y = 0;
}

auto Mouse::IsButtonPressed() const -> bool {
    std::scoped_lock lock(m_mutex);
    return m_button_pressed;
}

void Mouse::MouseMove(const MousePosition& position) {
    std::scoped_lock lock(m_mutex);
    m_relative = position - MousePosition{
                                .x = m_axis.x,
                                .y = m_axis.y,
                            };
    m_axis.x = position.x;
    m_axis.y = position.y;
}

void Mouse::Move(int x, int y, int center_x, int center_y) {
    std::scoped_lock lock(m_mutex);
    if (IsMousePanningEnabled()) {
        const auto mouse_change =
            MousePosition{.x = static_cast<float>(x), .y = static_cast<float>(y)} -
            MousePosition{.x = static_cast<float>(center_x),
                          .y = static_cast<float>(center_y)};
        const float x_sensitivity = default_panning_sensitivity;
        const float y_sensitivity = default_panning_sensitivity;
        const float deadzone_counterweight = default_deadzone_counterweight;

        m_last_motion_change.x += -mouse_change.y * x_sensitivity;
        m_last_motion_change.y += -mouse_change.x * y_sensitivity;
        m_last_change.x += mouse_change.x * x_sensitivity;
        m_last_change.y += mouse_change.y * y_sensitivity;

        // Bind the mouse change to [0 <= deadzone_counterweight <= 1.0]

        const float length = std::hypot(m_last_change.x, m_last_change.y);
        if (length < deadzone_counterweight && length != 0.0f) {
            m_last_change.x = m_last_change.x / length * deadzone_counterweight;
            m_last_change.y = m_last_change.y / length * deadzone_counterweight;
        }

        return;
    }
    if (m_button_pressed) {
        const auto mouse_move =
            MousePosition{.x = static_cast<float>(x), .y = static_cast<float>(y)} - m_mouse_origin;
        const float x_sensitivity = default_stick_sensitivity;
        const float y_sensitivity = default_stick_sensitivity;
        m_last_motion_change = {
            .x = static_cast<float>(-mouse_move.x) * x_sensitivity,
            .y = static_cast<float>(-mouse_move.y) * y_sensitivity,
        };
    }
}

// TODO implement
auto Mouse::IsMousePanningEnabled() -> bool {
    return false;
}
void Mouse::Scroll(const MousePosition& offset) {
    std::scoped_lock lock(m_mutex);
    m_scroll_offset += offset;
    if (m_scroll_offset.y > 45.f) {
        m_scroll_offset.y = 45;
    }
    if (m_scroll_offset.y < 0.f) {
        m_scroll_offset.y = 0.f;
    }
}

auto Mouse::GetMouseOrigin() const -> MousePosition {
    std::scoped_lock lock(m_mutex);
    return m_mouse_origin;
}

auto Mouse::GetLastPosition() const -> MousePosition {
    std::scoped_lock lock(m_mutex);
    return m_last_position;
}

auto Mouse::GetLastMotionChange() const -> MouseMovePosition {
    std::scoped_lock lock(m_mutex);
    return m_last_motion_change;
}

auto Mouse::GetScrollOffset() const -> MouseScroll {
    std::scoped_lock lock(m_mutex);
    return m_scroll_offset;
}

auto Mouse::GetRelative() const -> MouseRelative {
    std::scoped_lock lock(m_mutex);
    return m_relative;
}

auto Mouse::popRelative() -> MouseRelative {
    std::scoped_lock lock(m_mutex);
    auto tmp = m_relative;
    m_relative = MouseRelative{.x = 0.0f, .y = 0.0f};
    return tmp;
}

void Mouse::ReleaseAllButtons() {
    ResetButtonState();
    std::scoped_lock lock(m_mutex);
    m_button_pressed = false;
}

}
