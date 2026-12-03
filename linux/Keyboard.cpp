#include "Input.hpp"
#include <array>
#include <atomic>
#include <cctype>
#include <fcntl.h>
#include <linux/uinput.h>
#include <mutex>
#include <system_error>
#include <unistd.h>

namespace input {
namespace {
std::mutex mutex;
int device = -1;
Recorder recorder = nullptr;
std::atomic<bool> failed{};
std::array<unsigned, KEY_CNT> references{};
std::array<bool, KEY_CNT> down{};
constexpr std::array<uint16_t, 3> modifiers{KEY_LEFTSHIFT, KEY_LEFTCTRL, KEY_LEFTALT};

void destroy() {
    if (device >= 0) {
        ioctl(device, UI_DEV_DESTROY);
        close(device);
        device = -1;
    }
}

void emit_key(uint16_t code, bool value) {
    if (value == down[code])
        return;
    down[code] = value;
    if (recorder)
        recorder(code, value);
    if (device < 0)
        return;
    input_event events[2]{};
    events[0].type = EV_KEY;
    events[0].code = code;
    events[0].value = value;
    events[1].type = EV_SYN;
    events[1].code = SYN_REPORT;
    ssize_t n;
    do {
        n = write(device, events, sizeof(events));
    } while (n < 0 && errno == EINTR);
    if (n != sizeof(events)) {
        failed = true;
        destroy();
    }
}
} // namespace

void open_keyboard() {
    std::lock_guard lock(mutex);
    if (device >= 0)
        return;
    device = open("/dev/uinput", O_WRONLY | O_CLOEXEC | O_NONBLOCK);
    auto check = [](int result) {
        if (result >= 0)
            return;
        int error = errno;
        destroy();
        throw std::system_error(error, std::generic_category(), "/dev/uinput");
    };
    check(device);
    check(ioctl(device, UI_SET_EVBIT, EV_KEY));
    for (int key = 1; key <= KEY_PAUSE; ++key)
        check(ioctl(device, UI_SET_KEYBIT, key));
    uinput_setup setup{};
    setup.id.bustype = BUS_VIRTUAL;
    snprintf(setup.name, sizeof(setup.name), "MIDI++ Piano");
    check(ioctl(device, UI_DEV_SETUP, &setup));
    check(ioctl(device, UI_DEV_CREATE));
    down.fill(false);
    references.fill(0);
    failed = false;
}
void close_keyboard() {
    Batch batch(true);
    batch.release_all();
    destroy();
}
bool keyboard_failed() { return failed.load(); }
void set_recorder(Recorder fn) {
    std::lock_guard lock(mutex);
    recorder = fn;
}
Batch::Batch(bool force) : force_(force) {
    mutex.lock();
    live_ = device >= 0 || recorder;
}
Batch::~Batch() { mutex.unlock(); }
void Batch::origin(int64_t) {}
void Batch::press(Stroke s, uint32_t) {
    if (!live_ || !s || s.scan >= KEY_CNT)
        return;
    ++references[s.scan];
    emit_key(s.scan, false);
    for (size_t i = 0; i < modifiers.size(); ++i)
        if (s.mods & (1 << i))
            emit_key(modifiers[i], true);
    emit_key(s.scan, true);
    for (size_t i = modifiers.size(); i-- > 0;)
        if ((s.mods & (1 << i)) && !references[modifiers[i]])
            emit_key(modifiers[i], false);
}
void Batch::release(Stroke s) {
    if (!s || s.scan >= KEY_CNT || !references[s.scan])
        return;
    if (!--references[s.scan])
        emit_key(s.scan, false);
}
void Batch::latch(Stroke s, bool on) {
    if (on)
        press(s);
    else
        release(s);
}
void Batch::tap(Stroke s) {
    press(s);
    release(s);
}
void Batch::tap_scan(uint16_t scan) { tap({scan, 0}); }
void Batch::release_all() {
    for (size_t i = 0; i < down.size(); ++i)
        if (down[i])
            emit_key(i, false);
    references.fill(0);
}

namespace {
struct CharKey {
    uint8_t scan;
    uint8_t shift;
};

constexpr std::array<CharKey, 128> make_chars() {
    std::array<CharKey, 128> t{};
    auto row = [&t](const char *plain, const char *shifted, uint8_t first) {
        for (int i = 0; plain[i]; ++i) {
            t[static_cast<uint8_t>(plain[i])] = {static_cast<uint8_t>(first + i), 0};
            t[static_cast<uint8_t>(shifted[i])] = {static_cast<uint8_t>(first + i), 1};
        }
    };
    row("1234567890-=", "!@#$%^&*()_+", 0x02);
    row("qwertyuiop[]", "QWERTYUIOP{}", 0x10);
    row("asdfghjkl;'`", "ASDFGHJKL:\"~", 0x1E);
    row("\\zxcvbnm,./", "|ZXCVBNM<>?", 0x2B);
    t[' '] = {0x39, 0};
    return t;
}

constexpr auto kChars = make_chars();

std::string lower(std::string_view name) {
    std::string result(name);
    for (auto &c : result)
        c = std::tolower(static_cast<unsigned char>(c));
    return result;
}
struct Named {
    std::string_view name;
    uint16_t scan;
};
constexpr Named named[] = {{"space", KEY_SPACE},
                           {"tab", KEY_TAB},
                           {"enter", KEY_ENTER},
                           {"up", KEY_UP},
                           {"down", KEY_DOWN},
                           {"left", KEY_LEFT},
                           {"right", KEY_RIGHT},
                           {"shift", KEY_LEFTSHIFT},
                           {"ctrl", KEY_LEFTCTRL},
                           {"alt", KEY_LEFTALT},
                           {"backspace", KEY_BACKSPACE},
                           {"escape", KEY_ESC},
                           {"f1", KEY_F1},
                           {"f2", KEY_F2},
                           {"f3", KEY_F3},
                           {"f4", KEY_F4},
                           {"f5", KEY_F5},
                           {"f6", KEY_F6},
                           {"f7", KEY_F7},
                           {"f8", KEY_F8},
                           {"f9", KEY_F9},
                           {"f10", KEY_F10},
                           {"f11", KEY_F11},
                           {"f12", KEY_F12}};
const Named *find_named(std::string_view spec) {
    auto name = lower(spec);
    std::string_view key(name);
    if (key.starts_with("vk_"))
        key.remove_prefix(3);
    for (auto &entry : named)
        if (entry.name == key)
            return &entry;
    return nullptr;
}
} // namespace
std::optional<Stroke> parse_key(std::string_view spec) {
    uint8_t mods = 0;
    for (;;) {
        std::string l = lower(spec.substr(0, 8));
        if (l.starts_with("ctrl+") && spec.size() > 5) {
            mods |= Ctrl;
            spec.remove_prefix(5);
        } else if (l.starts_with("control+") && spec.size() > 8) {
            mods |= Ctrl;
            spec.remove_prefix(8);
        } else if (l.starts_with("alt+") && spec.size() > 4) {
            mods |= Alt;
            spec.remove_prefix(4);
        } else if (l.starts_with("shift+") && spec.size() > 6) {
            mods |= Shift;
            spec.remove_prefix(6);
        } else
            break;
    }
    if (spec.empty())
        return std::nullopt;
    if (spec.size() == 1) {
        unsigned char c = static_cast<unsigned char>(spec[0]);
        if (c >= 128 || !kChars[c].scan)
            return std::nullopt;
        return Stroke{kChars[c].scan, static_cast<uint8_t>(mods | (kChars[c].shift ? Shift : 0))};
    }
    const Named *k = find_named(spec);
    if (!k || !k->scan)
        return std::nullopt;
    return Stroke{k->scan, mods};
}

int parse_vk(std::string_view name) {
    if (name.starts_with("VK_"))
        name.remove_prefix(3);
    return parse_key(name).value_or(Stroke{}).scan;
}
Stroke stroke_for_vk(int code) { return {static_cast<uint16_t>(code), 0}; }
} // namespace input
