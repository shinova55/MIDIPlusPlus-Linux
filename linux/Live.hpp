#pragma once
#include "Output.hpp"
#include <QStringList>
#include <alsa/asoundlib.h>
#include <functional>
#include <memory>
#include <vector>
class QSocketNotifier;
class Live {
    snd_seq_t *seq = nullptr;
    int port = -1;
    std::vector<std::unique_ptr<QSocketNotifier>> notifiers;
    snd_seq_addr_t source{};
    bool connected = false;
    std::function<bool()> allowed;
    std::function<void()> changed;
    out::Mode mode = out::Mode::Keys;
    int channel = -1;
    void drain();

  public:
    explicit Live(std::function<bool()> allowed);
    ~Live();
    QStringList sources() const;
    void setDevicesChanged(std::function<void()> callback) { changed = std::move(callback); }
    void setChannel(int selected) {
        stop();
        channel = selected;
    }
    void setOutput(out::Mode selected) {
        stop();
        mode = selected;
    }
    bool connectSource(QString address);
    void stop();
    bool active() const { return connected; }
};
