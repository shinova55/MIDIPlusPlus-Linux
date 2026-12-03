#pragma once
#include <QtDBus>
#include <functional>

// One session owns one set of portal bindings. The desktop chooses the final triggers.
class Shortcuts : public QObject {
    Q_OBJECT
  public:
    Shortcuts(std::function<void(QString)> activate, std::function<void(QString)> status);
    ~Shortcuts();
    bool available() const;
    void bind();
  private slots:
    void response(uint code, QVariantMap results, const QDBusMessage &message);
    void activated(QDBusObjectPath session, QString id, qulonglong, QVariantMap);

  private:
    void request(QString method, QVariantList args, QVariantMap options);
    void reset();
    QDBusConnection bus = QDBusConnection::sessionBus();
    QString session, pending;
    std::function<void(QString)> activate, status;
};
