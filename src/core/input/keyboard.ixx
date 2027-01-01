export module core.input:keyboard;
import std;
import :keys;
import :engine;
export namespace core::input {
class Keyboard : public InputEngine<NativeKeyboard::Keys> {
    public:
        explicit Keyboard(std::string_view engine_name)
            : InputEngine<NativeKeyboard::Keys>(engine_name) {}

        /**
         * Sets the status of all buttons bound with the key to pressed
         * @param key_code the code of the key to press
         */
        void PressKey(NativeKeyboard::Keys key_code) { SetButtonState(key_code, true); }

        /**
         * Sets the status of all buttons bound with the key to released
         * @param key_code the code of the key to release
         */
        void ReleaseKey(NativeKeyboard::Keys key_code) { SetButtonState(key_code, false); }

        /**
         * Sets the status of all keyboard modifier keys
         * @param key_modifiers the code of the key to release
         */
        void SetKeyboardModifiers(NativeKeyboard::Modifiers key_modifiers) {
            std::scoped_lock lock(m_mutex);
            m_modifiers = key_modifiers;
        }

        /// Sets all keys to the non pressed state
        void ReleaseAllKeys() {
            ResetButtonState();
            std::scoped_lock lock(m_mutex);
            m_modifiers = NativeKeyboard::Modifiers::None;
        }
        auto HasModifiers(NativeKeyboard::Modifiers modifiers) -> bool {
            return NativeKeyboard::hasFlag(m_modifiers, modifiers);
        }

        void setCapture(bool capture) {
            std::scoped_lock lock(m_mutex);
            m_capture = capture;
        };
        [[nodiscard]] auto isCapture() const -> bool {
            std::scoped_lock lock(m_mutex);
            return m_capture;
        }

    private:
        NativeKeyboard::Modifiers m_modifiers{NativeKeyboard::Modifiers::None};
        bool m_capture{};
};
}  // namespace core::input
