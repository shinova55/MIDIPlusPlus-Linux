#include "Live.hpp"
#include "Output.hpp"
#include <QSocketNotifier>
#include <QTimer>
Live::Live(std::function<bool()> check) : allowed(std::move(check)) {
    if (snd_seq_open(&seq, "default", SND_SEQ_OPEN_INPUT, SND_SEQ_NONBLOCK) < 0)
        return;
    snd_seq_set_client_name(seq, "MIDI++");
    port = snd_seq_create_simple_port(seq, "Keyboard input",
                                      SND_SEQ_PORT_CAP_WRITE | SND_SEQ_PORT_CAP_SUBS_WRITE,
                                      SND_SEQ_PORT_TYPE_MIDI_GENERIC | SND_SEQ_PORT_TYPE_APPLICATION);
    if (port < 0)
        return;
    snd_seq_connect_from(seq, port, SND_SEQ_CLIENT_SYSTEM, SND_SEQ_PORT_SYSTEM_ANNOUNCE);
    int count = snd_seq_poll_descriptors_count(seq, POLLIN);
    if (count <= 0)
        return;
    std::vector<pollfd> fds(count);
    snd_seq_poll_descriptors(seq, fds.data(), count, POLLIN);
    for (auto &fd : fds) {
        auto watch = std::make_unique<QSocketNotifier>(fd.fd, QSocketNotifier::Read);
        QObject::connect(watch.get(), &QSocketNotifier::activated, [this] { drain(); });
        notifiers.push_back(std::move(watch));
    }
}
Live::~Live() {
    stop();
    notifiers.clear();
    if (seq)
        snd_seq_close(seq);
}
QStringList Live::sources() const {
    QStringList result;
    if (port < 0)
        return result;
    snd_seq_client_info_t *client;
    snd_seq_client_info_alloca(&client);
    snd_seq_port_info_t *info;
    snd_seq_port_info_alloca(&info);
    snd_seq_client_info_set_client(client, -1);
    while (snd_seq_query_next_client(seq, client) >= 0) {
        int id = snd_seq_client_info_get_client(client);
        if (id == 0 || id == snd_seq_client_id(seq))
            continue;
        snd_seq_port_info_set_client(info, id);
        snd_seq_port_info_set_port(info, -1);
        while (snd_seq_query_next_port(seq, info) >= 0) {
            unsigned caps = snd_seq_port_info_get_capability(info);
            unsigned required = SND_SEQ_PORT_CAP_READ | SND_SEQ_PORT_CAP_SUBS_READ;
            if ((caps & required) == required)
                result << QString("%1:%2 %3")
                              .arg(id)
                              .arg(snd_seq_port_info_get_port(info))
                              .arg(snd_seq_port_info_get_name(info));
        }
    }
    return result;
}
bool Live::connectSource(QString address) {
    stop();
    if (port < 0 ||
        snd_seq_parse_address(seq, &source, address.section(' ', 0, 0).toLatin1().constData()) < 0)
        return false;
    connected = snd_seq_connect_from(seq, port, source.client, source.port) >= 0;
    return connected;
}
void Live::stop() {
    if (!connected)
        return;
    connected = false;
    snd_seq_disconnect_from(seq, port, source.client, source.port);
    snd_seq_drop_input(seq);
    input::Batch b;
    out::sink(mode).reset(b);
}
void Live::drain() {
    snd_seq_event_t *event = nullptr;
    for (int i = 0; i < 128; ++i) {
        int result = snd_seq_event_input(seq, &event);
        if (result < 0 || !event) {
            if (result < 0 && result != -EAGAIN && result != -EINTR)
                stop();
            return;
        }
        if (event->source.client == SND_SEQ_CLIENT_SYSTEM) {
            const bool lostSource = event->type == SND_SEQ_EVENT_PORT_EXIT &&
                                    event->data.addr.client == source.client && event->data.addr.port == source.port;
            const bool unsubscribed = event->type == SND_SEQ_EVENT_PORT_UNSUBSCRIBED &&
                                      event->data.connect.sender.client == source.client &&
                                      event->data.connect.sender.port == source.port &&
                                      event->data.connect.dest.client == snd_seq_client_id(seq) &&
                                      event->data.connect.dest.port == port;
            if (connected && (lostSource || unsubscribed)) stop();
            if (changed &&
                (event->type == SND_SEQ_EVENT_PORT_START || event->type == SND_SEQ_EVENT_PORT_EXIT ||
                 event->type == SND_SEQ_EVENT_PORT_CHANGE))
                changed();
            continue;
        }
        if (!connected || event->source.client != source.client || event->source.port != source.port)
            continue;
        if (!allowed()) {
            stop();
            return;
        }
        input::Batch b;
        auto &sk = out::sink(mode);
        switch (event->type) {
        case SND_SEQ_EVENT_NOTEON:
        case SND_SEQ_EVENT_NOTEOFF: {
            const auto &note = event->data.note;
            if (channel >= 0 && note.channel != channel) continue;
            if (event->type == SND_SEQ_EVENT_NOTEON && note.velocity)
                sk.on(b, note.channel, note.note, note.velocity);
            else
                sk.off(b, note.channel, note.note);
            break;
        }
        case SND_SEQ_EVENT_CONTROLLER: {
            const auto &ctrl = event->data.control;
            if (channel >= 0 && ctrl.channel != channel) continue;
            if (ctrl.param == 64)
                sk.pedal(b, ctrl.value);
            if (ctrl.param == 66)
                sk.sostenuto(b, ctrl.value);
            if (ctrl.param == 120 || ctrl.param == 123)
                sk.reset(b);
            break;
        }
        }
        sk.commit(b);
    }
    QTimer::singleShot(0, notifiers.front().get(), [this] { drain(); });
}
