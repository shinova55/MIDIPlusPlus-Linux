#include "Live.hpp"
#include "Output.hpp"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <iostream>
#include <linux/input.h>

std::vector<std::pair<uint16_t, bool>> events;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    input::set_recorder([](uint16_t key, bool down) { events.emplace_back(key, down); });
    out::reload();
    snd_seq_t *source = nullptr;
    if (snd_seq_open(&source, "default", SND_SEQ_OPEN_OUTPUT, 0) < 0)
        return 77;
    std::unique_ptr<snd_seq_t, decltype(&snd_seq_close)> handle(source, snd_seq_close);
    int port = snd_seq_create_simple_port(source, "MIDI++ test fixture",
                                          SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ,
                                          SND_SEQ_PORT_TYPE_APPLICATION);
    if (port < 0)
        return 77;
    Live receiver([] { return true; });
    QString address = QString("%1:%2").arg(snd_seq_client_id(source)).arg(port);
    if (!receiver.sources().join("\n").contains(address + " ") || !receiver.connectSource(address))
        return 1;
    for (bool press : {true, false}) {
        snd_seq_event_t ev{};
        snd_seq_ev_set_source(&ev, port);
        snd_seq_ev_set_subs(&ev);
        snd_seq_ev_set_direct(&ev);
        if (press)
            snd_seq_ev_set_noteon(&ev, 3, 60, 99);
        else
            snd_seq_ev_set_noteoff(&ev, 3, 60, 0);
        if (snd_seq_event_output_direct(source, &ev) < 0)
            return 1;
    }
    QElapsedTimer timer;
    timer.start();
    while (events.size() < 2 && timer.elapsed() < 500)
        app.processEvents(QEventLoop::AllEvents, 10);
    receiver.stop();
    return events == std::vector<std::pair<uint16_t, bool>>{{KEY_T, true}, {KEY_T, false}} ? 0 : 1;
}
