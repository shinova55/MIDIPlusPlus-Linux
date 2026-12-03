#include "Player.hpp"
#include <condition_variable>
#include <fstream>
#include <iostream>
#include <linux/input.h>
#include <unistd.h>

using namespace std::chrono_literals;
void require(bool condition, const char *why) {
    if (!condition)
        throw std::runtime_error(why);
}
std::vector<std::pair<uint16_t, bool>> captured;
void record(uint16_t code, bool down) { captured.emplace_back(code, down); }

int main(int argc, char **argv) try {
    if (argc == 2 && std::string_view(argv[1]) == "--probe") {
        input::open_keyboard();
        input::close_keyboard();
        return 0;
    }
    if (argc == 3 && std::string_view(argv[1]) == "--score") {
        auto song = load_song(argv[2], {});
        require(song->length == 50000000000LL, "diagnostic duration");
        require(song->tracks.size() == 3 && song->notes == 152, "diagnostic arrangement");
        require(song->pedals.size() == 3 && song->tempos.size() == 6, "diagnostic controls");
        return 0;
    }
    if (argc == 2) {
        auto start = std::chrono::steady_clock::now();
        auto song = load_song(argv[1], {});
        auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - start);
        std::cout << song->size() << " events, " << song->notes << " note-ons, " << elapsed.count()
                  << " s, parse " << song->parseMs << " ms, prepare " << song->prepareMs << " ms\n";
        return 0;
    }
    input::set_recorder(record);
    auto &cfg = midi::Config::getInstance();
    cfg.playback.sustain = midi::SustainMode::Down;
    out::reload();
    unsigned char bytes[] = {'M', 'T', 'h', 'd', 0,  0, 0,    6,  0,   0,  0,    1,  0,    96, 'M', 'T', 'r',
                             'k', 0,   0,   0,   27, 0, 0xb0, 64, 127, 0,  0x90, 60, 100,  0,  61,  90,  12,
                             60,  90,  12,  60,  0,  0, 61,   0,  0,   60, 0,    0,  0xb0, 64, 0};
    char path[] = "/tmp/mpp-test-XXXXXX";
    int fd = mkstemp(path);
    require(fd >= 0, "mkstemp");
    require(write(fd, bytes, sizeof(bytes)) == sizeof(bytes), "fixture write");
    close(fd);
    auto song = load_song(path, {});
    unlink(path);
    require(song->notes == 3 && song->pedals.size() == 2 && song->length == 125000000,
            "parser ordering or tempo");
    Player player;
    std::mutex mutex;
    std::condition_variable wake;
    bool ended = false;
    player.start([&] {
        std::lock_guard lock(mutex);
        ended = true;
        wake.notify_one();
    });
    player.load(song);
    player.play();
    std::unique_lock lock(mutex);
    require(wake.wait_for(lock, 2s, [&] { return ended; }), "player timeout");
    lock.unlock();
    player.shutdown();
    std::vector<std::pair<uint16_t, bool>> expected = {
        {KEY_SPACE, true},      {KEY_T, true},          {KEY_T, false},        {KEY_LEFTSHIFT, true},
        {KEY_T, true},          {KEY_LEFTSHIFT, false}, {KEY_LEFTSHIFT, true}, {KEY_T, false},
        {KEY_LEFTSHIFT, false}, {KEY_T, true},          {KEY_T, false},        {KEY_SPACE, false}};
    require(captured == expected, "unexpected repeated-note, pedal or modifier sequence");
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
