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
    midi::Config::getInstance().playback.sustain = midi::SustainMode::Down;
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
    receiver.setChannel(3);
    if (!receiver.connectSource(address)) return 1;
    auto send = [&](int kind, int ch, int key, int value) {
        snd_seq_event_t ev{};
        snd_seq_ev_set_source(&ev, port);
        snd_seq_ev_set_subs(&ev);
        snd_seq_ev_set_direct(&ev);
        if (kind == SND_SEQ_EVENT_CONTROLLER) snd_seq_ev_set_controller(&ev,ch,key,value);
        else if (kind == SND_SEQ_EVENT_NOTEON) snd_seq_ev_set_noteon(&ev,ch,key,value);
        else snd_seq_ev_set_noteoff(&ev,ch,key,value);
        if (snd_seq_event_output_direct(source, &ev) < 0) throw std::runtime_error("ALSA send");
    };
    auto until = [&](auto condition) {
        QElapsedTimer timer;
        timer.start();
        while (!condition() && timer.elapsed() < 1000)
            app.processEvents(QEventLoop::AllEvents, 10);
        return condition();
    };
    auto on = SND_SEQ_EVENT_NOTEON, off = SND_SEQ_EVENT_NOTEOFF, cc = SND_SEQ_EVENT_CONTROLLER;
    send(on, 2, 60, 90); // filtered channel
    send(on, 3, 60, 99);
    send(on, 3, 60, 88);
    send(cc, 3, 66, 127);
    send(off, 3, 60, 0);
    send(on, 3, 60, 0);
    send(cc, 3, 64, 127);
    send(cc, 3, 66, 0);
    send(cc, 3, 64, 0);
    using Edges = decltype(events);
    const Edges expected{{KEY_T,true},{KEY_T,false},{KEY_T,true},{KEY_SPACE,true},
                         {KEY_T,false},{KEY_SPACE,false}};
    if (!until([&] { return events.size() >= expected.size(); }) || events != expected) return 1;
    events.clear();
    send(on, 3, 60, 80);
    if (!until([&] { return !events.empty(); })) return 1;
    receiver.setOutput(out::Mode::MidiConnect);
    if (receiver.active() || events != Edges{{KEY_T,true},{KEY_T,false}}) return 1;
    if (!receiver.connectSource(address)) return 1;
    events.clear();
    send(on, 3, 60, 99);
    send(cc, 3, 64, 127);
    if (!until([&] { return events.size() >= 20; })) return 1;
    if (snd_seq_delete_simple_port(source, port) < 0 || !until([&] { return !receiver.active(); })) return 1;
    Edges protocol;
    auto frame = [&](int a, int b, int c, int d) {
        for (int k : {int(KEY_KPASTERISK),a,b,c,d}) {
            protocol.emplace_back(k,true);
            protocol.emplace_back(k,false);
        }
    };
    frame(KEY_KP5,KEY_KP0,KEY_KP8,KEY_KP3);
    frame(KEY_KPPLUS,KEY_KPPLUS,KEY_KPMINUS,KEY_KP7);
    frame(KEY_KP5,KEY_KP0,KEY_KP0,KEY_KP0);
    frame(KEY_KPPLUS,KEY_KPPLUS,KEY_KP0,KEY_KP0);
    return events == protocol ? 0 : 1;
}
