#include "Player.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <linux/input.h>

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
std::vector<Clock::time_point> strikes;
std::atomic<bool> down{};
void observe(uint16_t code, bool pressed) {
    if (code != KEY_T)
        return;
    if (pressed)
        strikes.push_back(Clock::now());
    down.store(pressed, std::memory_order_release);
}
int main() {
    input::set_recorder(observe);
    out::reload();
    auto song = std::make_shared<Song>();
    song->tracks.resize(1);
    constexpr size_t count = 500;
    for (size_t i = 0; i < count; ++i) {
        for (int off = 0; off < 2; ++off) {
            song->t.push_back(i * 10000000LL + off * 5000000);
            song->ev.push_back(Song::pack(off ? Song::Off : Song::On, 0, 60, 100));
        }
    }
    song->length = song->t.back();
    Player player;
    player.start();
    player.load(song);
    auto start = Clock::now();
    player.play();
    auto timeout = start + 10s;
    while (player.playing() && Clock::now() < timeout)
        std::this_thread::sleep_for(1ms);
    player.shutdown();
    if (strikes.size() != count || down)
        return 1;
    std::vector<double> latency;
    for (size_t i = 0; i < count; ++i)
        latency.push_back(
            std::chrono::duration<double, std::milli>(strikes[i] - start - 50ms - i * 10ms).count());
    auto drift = latency.back() - latency.front();
    std::sort(latency.begin(), latency.end());
    std::cout << "500 strikes, ms: median " << latency[count / 2] << " p95 " << latency[count * 95 / 100]
              << " max " << latency.back() << " final minus initial " << drift << '\n';
    Player stop;
    stop.start();
    stop.load(song);
    stop.play();
    timeout = Clock::now() + 2s;
    while (!down && Clock::now() < timeout)
        std::this_thread::sleep_for(50us);
    if (!down)
        return 1;
    start = Clock::now();
    stop.pause();
    stop.release();
    while (down && Clock::now() < timeout)
        std::this_thread::sleep_for(20us);
    double elapsed = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    stop.shutdown();
    std::cout << "Observed pause to all-up: " << elapsed << " ms\n";
    return elapsed < 100 ? 0 : 1;
}
