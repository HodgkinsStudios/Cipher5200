#include "Cipher5200/Input.hpp"
#include <fstream>
#include <string>
#include <sstream>
#include <system_error>

namespace cipher5200 {
namespace {
constexpr const char* names[] = {"Up", "Down", "Left", "Right", "Bottom Fire", "Top Fire", "Start", "Pause", "Reset", "Keypad 0", "Keypad 1", "Keypad 2", "Keypad 3", "Keypad 4", "Keypad 5", "Keypad 6", "Keypad 7", "Keypad 8", "Keypad 9", "Keypad *", "Keypad #"};
static_assert(sizeof(names) / sizeof(names[0]) == actionCount);
}
const char* InputConfig::name(Action action) { return names[static_cast<size_t>(action)]; }
InputConfig InputConfig::defaults() {
    InputConfig cfg;
    // X11 KeySym codes for ASCII, Return, Shift_L; Linux joystick buttons/axes.
    const unsigned int keys[actionCount] = {
        'w','s','a','d',' ', 65505, 65293, 'p','r',
        '0','1','2','3','4','5','6','7','8','9','*','#'
    };
    for (size_t i = 0; i < actionCount; ++i) cfg.bindings_[i].key = keys[i];
    cfg.at(Action::Up).pad = {-1, 1, -1};
    cfg.at(Action::Down).pad = {-1, 1, 1};
    cfg.at(Action::Left).pad = {-1, 0, -1};
    cfg.at(Action::Right).pad = {-1, 0, 1};
    cfg.at(Action::BottomFire).pad = {0, -1, 0}; // common Linux joystick button A
    cfg.at(Action::TopFire).pad = {1, -1, 0}; // B
    cfg.at(Action::Start).pad = {7, -1, 0}; // commonly Start on /dev/input/js*
    cfg.at(Action::Pause).pad = {6, -1, 0}; // commonly Back on /dev/input/js*
    cfg.at(Action::Reset).pad = {3, -1, 0}; // Y
    // Most controllers have fewer buttons than the original 5200 keypad.
    // Unmapped gamepad keypad entries may be explicitly mapped in Config > Input.
    return cfg;
}
bool InputConfig::load(const std::filesystem::path& filename) {
    std::ifstream input(filename);
    if (!input) return false;
    std::string line;
    InputConfig parsed = defaults();
    if (!std::getline(input, line) || line != "CIPHER5200_INPUT_V1") return false;
    while (std::getline(input, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream row(line);
        int index = -1; unsigned int key = 0; int button = -1, axis = -1, direction = 0;
        if (!(row >> index >> key >> button >> axis >> direction) || index < 0 || index >= static_cast<int>(actionCount) ||
            direction < -1 || direction > 1 || button < -1 || axis < -1 || button > 100 || axis > 20 ||
            (axis >= 0 && direction == 0) || (button >= 0 && axis >= 0)) return false;
        parsed.bindings_[static_cast<size_t>(index)] = {key, {button, axis, direction}};
    }
    *this = parsed;
    return true;
}
bool InputConfig::save(const std::filesystem::path& filename) const {
    std::error_code error;
    std::filesystem::create_directories(filename.parent_path(), error);
    if (error) return false;
    std::ofstream output(filename, std::ios::trunc);
    if (!output) return false;
    output << "CIPHER5200_INPUT_V1\n";
    for (size_t i = 0; i < actionCount; ++i) {
        const auto& b = bindings_[i];
        output << i << ' ' << b.key << ' ' << b.pad.button << ' ' << b.pad.axis << ' ' << b.pad.direction << '\n';
    }
    output.close();
    return static_cast<bool>(output);
}
} // namespace cipher5200
