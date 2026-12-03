#pragma once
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
    void drain();

  public:
    explicit Live(std::function<bool()> allowed);
    ~Live();
    QStringList sources() const;
    bool connectSource(QString address);
    void stop();
    bool active() const { return connected; }
};
