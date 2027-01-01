export module core.input:mouse;
import :engine;
import std;
export namespace core::input {

enum class MouseButton {
    Left = 0,
    Right = 1,
    Middle = 2,
    Backward = 3,
    Forward = 4,
    UnDefined = -1
};

struct MousePosition {
        float x{};
        float y{};

        [[nodiscard]] auto operator-(const MousePosition& other) const noexcept -> MousePosition {
            return {.x = x - other.x, .y = y - other.y};
        }

        auto operator+=(const MousePosition& other) noexcept -> MousePosition& {
            x += other.x;
            y += other.y;
            return *this;
        }
};
// x: horizontal, y: vertical
using MouseScroll = MousePosition;
using MouseMovePosition = MousePosition;
using MouseRelative = MousePosition;

class Mouse final : public InputEngine<MouseButton> {
        struct Axis {
                float x;
                float y;
        };

    public:
        Mouse(const Mouse&) = delete;
        Mouse(Mouse&&) = delete;
        auto operator=(const Mouse&) -> Mouse& = delete;
        auto operator=(Mouse&&) -> Mouse& = delete;
        Mouse(std::string_view engine_name);
        ~Mouse() override = default;

        void PressButton(const MousePosition& position, MouseButton button);
        void PressMouseButton(MouseButton button);
        void ReleaseButton(MouseButton button);
        void setCapture(bool capture) { m_capture = capture; };
        [[nodiscard]] auto isCapture() const -> bool {
            std::scoped_lock lock(m_mutex);
            return m_capture;
        }
        void MouseMove(const MousePosition& position);
        void Move(int x, int y, int center_x, int center_y);
        void Scroll(const MousePosition& offset);
        [[nodiscard]] auto GetAxis() const -> Axis {
            std::scoped_lock lock(m_mutex);
            return m_axis;
        }
        [[nodiscard]] auto IsButtonPressed() const -> bool;
        [[nodiscard]] auto GetMouseOrigin() const -> MousePosition;
        [[nodiscard]] auto GetLastPosition() const -> MousePosition;
        [[nodiscard]] auto GetLastMotionChange() const -> MouseMovePosition;
        [[nodiscard]] auto GetScrollOffset() const -> MouseScroll;
        [[nodiscard]] auto GetRelative() const -> MouseRelative;

        void ReleaseAllButtons();
        /**
         * @brief 这里会将记录的鼠标偏移重置为0，如果需要就调用这个
            不要同时多次调用，会得到意想不到的后果
         *
         * @return MousePosition
         */
        [[nodiscard]] auto popRelative() -> MouseRelative;

    private:
        auto IsMousePanningEnabled() -> bool;
        Axis m_axis{.x = 0.0f, .y = 0.0f};
        bool m_button_pressed{false};
        MousePosition m_mouse_origin{};
        MousePosition m_last_position{};
        MouseMovePosition m_last_motion_change{};
        MouseMovePosition m_last_change{};
        // x: horizontal, y: vertical
        MouseScroll m_scroll_offset{};
        MouseRelative m_relative{};
        bool m_capture{};
};

}  // namespace core::input
