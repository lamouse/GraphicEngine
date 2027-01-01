export module core.input:engine;
import std;

export namespace core::input {
template <typename T>
concept Hashable = requires(T a) {
    { std::hash<T>{}(a) } -> std::convertible_to<std::size_t>;
    { a == a } -> std::convertible_to<bool>;
};

template <Hashable BUTTON>
class InputEngine {
    public:
        InputEngine(const InputEngine &) = delete;
        InputEngine(InputEngine &&) = delete;
        auto operator=(const InputEngine &) -> InputEngine & = delete;
        auto operator=(InputEngine &&) -> InputEngine & = delete;
        explicit InputEngine(std::string_view engine_name) : m_engine_name(engine_name) {}
        virtual ~InputEngine() = default;

        [[nodiscard]] auto GetEngineName() const -> std::string_view { return m_engine_name; }
        void ResetButtonState() {
            std::scoped_lock lock(m_mutex);
            for (auto &[k, v] : m_button_states) {
                m_button_states[k] = false;
            }
        }

        [[nodiscard]] auto IsPressed(BUTTON button) const -> bool {
            std::scoped_lock lock(m_mutex);
            auto it = m_button_states.find(button);
            if (it != m_button_states.end()) {
                return it->second;
            }
            return false;
        }

    protected:
        void SetButtonState(BUTTON button, bool is_pressed) {
            std::scoped_lock lock(m_mutex);
            m_button_states[button] = is_pressed;
        }
        mutable std::mutex m_mutex;

    private:
        std::string m_engine_name;
        std::unordered_map<BUTTON, bool> m_button_states;
};
}  // namespace core::input
