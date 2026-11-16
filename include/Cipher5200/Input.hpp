#pragma once
#include <array>
#include <cstddef>
#include <filesystem>
#include <string>

namespace cipher5200 {
enum class Action : size_t {
    Up, Down, Left, Right, BottomFire, TopFire, Start, Pause, Reset,
    Key0, Key1, Key2, Key3, Key4, Key5, Key6, Key7, Key8, Key9, Star, Hash, Count
};
constexpr size_t actionCount = static_cast<size_t>(Action::Count);
struct GamepadBinding {
    // button >= 0 means Linux joystick button (/dev/input/js*); otherwise axis >= 0, direction +/-1.
    int button = -1;
    int axis = -1;
    int direction = 0;
};
struct ActionBinding {
    unsigned int key = 0; // X11 KeySym: compatible with historic GDK keyvals for common keys
    GamepadBinding pad;
};
class InputConfig {
public:
    static InputConfig defaults();
    bool load(const std::filesystem::path& filename);
    bool save(const std::filesystem::path& filename) const;
    ActionBinding& at(Action action) { return bindings_[static_cast<size_t>(action)]; }
    const ActionBinding& at(Action action) const { return bindings_[static_cast<size_t>(action)]; }
    static const char* name(Action action);
private:
    std::array<ActionBinding, actionCount> bindings_{};
};
} // namespace cipher5200
