#include "Player.hpp"
#include <chrono>
#include <iostream>
#include <linux/input.h>
using namespace std::chrono_literals;
namespace {
std::array<std::atomic<unsigned>, KEY_CNT> presses{};
std::array<std::atomic<bool>, KEY_CNT> keys{};
void record(uint16_t code, bool pressed) {
    keys[code] = pressed;
    if (pressed)
        ++presses[code];
}
template <class F> void expect(F predicate, const char *failure) {
    auto deadline = std::chrono::steady_clock::now() + 1s;
    while (!predicate()) {
        if (std::chrono::steady_clock::now() > deadline)
            throw std::runtime_error(failure);
        std::this_thread::sleep_for(200us);
    }
}
std::shared_ptr<Song> fixture() {
    auto s = std::make_shared<Song>();
    s->tracks.resize(2);
    auto event = [&](int ms, int track, int kind, int key, int value, int duration) {
        s->ev.push_back(Song::pack(kind, track, key, value));
        s->t.push_back(int64_t(ms) * 1000000);
        s->len.push_back(duration);
        if (kind == Song::Pedal)
            s->pedals.push_back(s->ev.size() - 1);
    };
    event(0, 0, Song::On, 60, 80, 500);
    event(0, 1, Song::On, 64, 90, 500);
    event(5, 0, Song::Pedal, 66, 127, 0);
    event(500, 0, Song::Off, 60, 0, 0);
    event(500, 1, Song::Off, 64, 0, 0);
    event(550, 0, Song::Pedal, 66, 0, 0);
    s->length = s->t.back();
    return s;
}
} // namespace
int main() try {
    input::set_recorder(record);
    out::reload();
    Player p;
    p.start();
    p.load(fixture());
    p.set_track_enabled(1, false);
    p.play();
    expect([] { return keys[KEY_T].load(); }, "first note");
    if (keys[KEY_U])
        throw std::runtime_error("muted track sounded");
    p.pause();
    expect([] { return !keys[KEY_T]; }, "pause release");
    p.set_track_enabled(1, true);
    p.seek(250000000);
    p.set_speed(2);
    p.play();
    expect([] { return keys[KEY_T] && keys[KEY_U]; }, "seek did not restore both held notes");
    p.seek(520000000);
    expect([] { return !keys[KEY_T] && !keys[KEY_U]; }, "seek retained old keys");
    expect([&] { return !p.playing(); }, "end of song");
    auto before = presses[KEY_T].load();
    p.set_loop(2, 0, 80000000);
    p.restart();
    expect([&] { return presses[KEY_T].load() >= before + 3; }, "A-B loop");
    p.pause();
    p.release();
    p.seek(0);
    expect([] { return !keys[KEY_T] && !keys[KEY_U]; }, "loop cancellation");
    p.set_loop(0, 0, 0);
    auto dense = std::make_shared<Song>();
    dense->tracks.resize(1);
    dense->length = 1000000000;
    for (unsigned i = 0; i < 1000000; ++i) {
        dense->t.push_back(0);
        dense->ev.push_back(Song::pack(i % 2 == 0 ? Song::On : Song::Off, 0, 60, 90));
    }
    dense->t.push_back(dense->length);
    dense->ev.push_back(Song::pack(Song::Off, 0, 60, 0));
    before = presses[KEY_T];
    p.load(dense);
    p.play();
    expect([&] { return presses[KEY_T] > before; }, "dense dispatch");
    auto start = std::chrono::steady_clock::now();
    p.shutdown();
    auto elapsed =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    std::cout << "Dense cancellation " << elapsed << " ms\n";
    if (elapsed > 100 || keys[KEY_T])
        throw std::runtime_error("dense shutdown");
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
