#include "Player.hpp"
#include <linux/input-event-codes.h>
#include <algorithm>
#include <iostream>
#include <mutex>

using namespace std::chrono_literals;
namespace {
using Frame = std::pair<int, int>;
std::mutex mutex;
std::vector<Frame> frames;
constexpr std::array digits{KEY_KP0, KEY_KP1, KEY_KP2, KEY_KP3, KEY_KP4, KEY_KP5,
                            KEY_KP6, KEY_KP7, KEY_KP8, KEY_KP9, KEY_KPMINUS, KEY_KPPLUS};
int position = -1, keyDown = -1, type, value;
bool invalid = false;
void observe(uint16_t code, bool down) {
    std::lock_guard lock(mutex);
    if (!down) {
        invalid |= keyDown != code;
        keyDown = -1;
        return;
    }
    invalid |= keyDown != -1;
    keyDown = code;
    if (code == KEY_KPASTERISK) {
        invalid |= position != -1;
        position = type = value = 0;
        return;
    }
    auto digit = std::find(digits.begin(), digits.end(), code);
    if (digit == digits.end() || position < 0) {
        invalid = true;
        return;
    }
    int &field = position < 2 ? type : value;
    field = field * 12 + static_cast<int>(digit - digits.begin());
    if (++position == 4) {
        frames.emplace_back(type, value);
        position = -1;
    }
}
void expect(std::vector<Frame> wanted) {
    std::lock_guard lock(mutex);
    if (invalid || position != -1 || keyDown != -1 || frames != wanted)
        throw std::runtime_error("unexpected keypad frame or incomplete key release");
    frames.clear();
}
void waitFrames(size_t count) {
    auto deadline = std::chrono::steady_clock::now() + 2s;
    for (;;) {
        { std::lock_guard lock(mutex); if (frames.size() >= count) return; }
        if (std::chrono::steady_clock::now() > deadline) throw std::runtime_error("frame timeout");
        std::this_thread::sleep_for(1ms);
    }
}
}
int main() try {
    input::set_recorder(observe);
    auto &sink = out::sink(out::Mode::MidiConnect);
    {
        input::Batch batch;
        sink.on(batch, 0, 0, 1);
        sink.on(batch, 0, 127, 127);
        sink.pedal(batch, 63);
        sink.off(batch, 0, 0);
        sink.reset(batch);
        sink.commit(batch);
    }
    expect({{0,1},{127,127},{143,63},{0,0},{127,0},{143,0}});
    {
        auto before = out::dropped();
        input::Batch batch;
        for (int i=0; i<49; ++i) sink.on(batch, 0, i, 80);
        sink.commit(batch);
        if (out::dropped() != before + 1) throw std::runtime_error("batch limit");
        sink.reset(batch);
    }
    std::vector<Frame> limited;
    for (int v : {80,0})
        for (int i=0; i<48; ++i) limited.emplace_back(i,v);
    expect(limited);
    {
        input::Batch batch;
        sink.on(batch, 0, 55, 60);
        sink.commit(batch);
    }
    input::set_recorder(nullptr); // The focus guard closed the only output.
    {
        input::Batch batch;
        sink.reset(batch);
    }
    if (!out::receiver_needs_reset()) throw std::runtime_error("lost receiver state on focus loss");
    input::set_recorder(observe);
    input::close_keyboard(true);
    expect({{55,60},{55,0}});
    if (out::receiver_needs_reset()) throw std::runtime_error("receiver reset incomplete");
    auto s = std::make_shared<Song>();
    s->tracks.resize(1);
    s->t = {0,0,5000000000,5000000000};
    s->ev = {Song::pack(Song::Pedal,0,64,127),Song::pack(Song::On,0,60,99),
             Song::pack(Song::Off,0,60,0),Song::pack(Song::Pedal,0,64,0)};
    s->len = {0,5000,0,0};
    s->pedals = {0,3};
    s->length = s->t.back();
    Player player;
    player.set_output(out::Mode::MidiConnect);
    player.start();
    player.load(s);
    player.play();
    waitFrames(2);
    player.pause();
    waitFrames(4);
    expect({{143,127},{60,99},{60,0},{143,0}});
    player.seek(1000000000);
    player.play();
    waitFrames(2);
    player.shutdown();
    expect({{60,99},{143,127},{60,0},{143,0}});
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
