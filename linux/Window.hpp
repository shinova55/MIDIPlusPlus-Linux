#pragma once
#include <QWidget>
#include <memory>

class PlaybackWindow : public QWidget {
  public:
    virtual void add(QStringList files) = 0;
    virtual bool control(QString command) = 0;
    virtual QByteArray request(QString command) = 0;
    virtual QByteArray diagnostics() const = 0;
};
std::unique_ptr<PlaybackWindow> createWindow();
