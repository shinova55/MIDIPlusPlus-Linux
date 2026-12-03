#include "Shortcuts.hpp"
#include "config.hpp"
namespace {
const QString service = "org.freedesktop.portal.Desktop", root = "/org/freedesktop/portal/desktop";
const QString portal = "org.freedesktop.portal.GlobalShortcuts",
              requestInterface = "org.freedesktop.portal.Request";
struct Shortcut {
    QString id;
    QVariantMap options;
};
QDBusArgument &operator<<(QDBusArgument &arg, const Shortcut &key) {
    arg.beginStructure();
    arg << key.id << key.options;
    arg.endStructure();
    return arg;
}
const QDBusArgument &operator>>(const QDBusArgument &arg, Shortcut &key) {
    arg.beginStructure();
    arg >> key.id >> key.options;
    arg.endStructure();
    return arg;
}
QString token() { return "mpp" + QUuid::createUuid().toString(QUuid::Id128); }
QString sessionAddress() {
    const QString address = qEnvironmentVariable("DBUS_SESSION_BUS_ADDRESS");
    if (!address.isEmpty())
        return address;
    const QString runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (!runtime.isEmpty() && QFileInfo::exists(runtime + "/bus"))
        return "unix:path=" + QString::fromLatin1(QUrl::toPercentEncoding(runtime + "/bus", "/"));
    return "autolaunch:";
}
} // namespace
Shortcuts::Shortcuts(std::function<void(QString)> a, std::function<void(QString)> s)
    // Opening the advertised address directly avoids libdbus's global bus registry lock.
    : connectionName(token()), bus(QDBusConnection::connectToBus(sessionAddress(), connectionName)),
      activate(std::move(a)), status(std::move(s)) {
    qDBusRegisterMetaType<Shortcut>();
    qDBusRegisterMetaType<QList<Shortcut>>();
    bus.connect(service, root, portal, "Activated", this,
                SLOT(activated(QDBusObjectPath, QString, qulonglong, QVariantMap)));
}
Shortcuts::~Shortcuts() {
    reset();
    QDBusConnection::disconnectFromBus(connectionName);
}
bool Shortcuts::available() const {
    QDBusMessage message =
        QDBusMessage::createMethodCall(service, root, "org.freedesktop.DBus.Properties", "Get");
    message << portal << "version";
    return bus.call(message, QDBus::Block, 500).type() == QDBusMessage::ReplyMessage;
}
void Shortcuts::reset() {
    if (!pending.isEmpty()) {
        bus.disconnect(service, pending, requestInterface, "Response", this,
                       SLOT(response(uint, QVariantMap, QDBusMessage)));
        bus.asyncCall(QDBusMessage::createMethodCall(service, pending, requestInterface, "Close"));
    }
    if (!session.isEmpty())
        bus.asyncCall(
            QDBusMessage::createMethodCall(service, session, "org.freedesktop.portal.Session", "Close"));
    pending.clear();
    session.clear();
}
void Shortcuts::request(QString method, QVariantList args, QVariantMap options) {
    QString sender = bus.baseService().mid(1).replace('.', '_');
    QString handle = token();
    pending = root + "/request/" + sender + "/" + handle;
    options["handle_token"] = handle;
    args << options;
    bus.connect(service, pending, requestInterface, "Response", this,
                SLOT(response(uint, QVariantMap, QDBusMessage)));
    auto call = QDBusMessage::createMethodCall(service, root, portal, method);
    call.setArguments(args);
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, path = pending] {
        QDBusPendingReply<QDBusObjectPath> reply = *watcher;
        watcher->deleteLater();
        if (pending != path)
            return;
        if (reply.isError() || reply.value().path() != path) {
            reset();
            status("Shortcut request failed · use compositor bindings");
        }
    });
}
void Shortcuts::bind() {
    reset();
    request("CreateSession", {}, {{"session_handle_token", token()}});
}
void Shortcuts::response(uint code, QVariantMap results, const QDBusMessage &message) {
    if (message.path() != pending)
        return;
    bus.disconnect(service, pending, requestInterface, "Response", this,
                   SLOT(response(uint, QVariantMap, QDBusMessage)));
    pending.clear();
    if (code) {
        reset();
        status("Global shortcuts were not granted");
        return;
    }
    if (session.isEmpty()) {
        session = results.value("session_handle").toString();
        if (!session.startsWith(root + "/session/")) {
            session.clear();
            status("Invalid portal session");
            return;
        }
        auto &keys = midi::Config::getInstance().hotkeys;
        QList<Shortcut> list;
        for (auto [command, key] : {std::pair{"play-pause", keys.PLAY_PAUSE_KEY},
                                    {"seek-backward", keys.REWIND_KEY},
                                    {"seek-forward", keys.SKIP_KEY},
                                    {"panic", keys.EMERGENCY_EXIT_KEY}}) {
            QString trigger = QString::fromStdString(key);
            if (trigger.startsWith("VK_"))
                trigger.remove(0, 3);
            list.append(
                {command, {{"description", QString("MIDI++ ") + command}, {"preferred_trigger", trigger}}});
        }
        request("BindShortcuts",
                {QVariant::fromValue(QDBusObjectPath(session)), QVariant::fromValue(list), QString()}, {});
    } else {
        auto bindings = qdbus_cast<QList<Shortcut>>(results.value("shortcuts"));
        QStringList active;
        for (auto &key : bindings)
            active << key.id + " " + key.options.value("trigger_description").toString();
        status("Portal bindings · " + active.join(", "));
    }
}
void Shortcuts::activated(QDBusObjectPath path, QString id, qulonglong, QVariantMap) {
    if (!session.isEmpty() && path.path() == session)
        activate(id);
}
