#include "Focus.hpp"
#include "Shortcuts.hpp"
#include "Window.hpp"
#include <QApplication>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QTimer>
#include <csignal>

namespace {
volatile std::sig_atomic_t terminating = 0;
void terminate_handler(int) { terminating = 1; }
} // namespace
int main(int argc, char **argv) try {
    bool remote = argc >= 2 && std::string_view(argv[1]) == "--control";
    std::unique_ptr<QCoreApplication> app;
    bool capabilities = argc == 2 && std::string_view(argv[1]) == "--capabilities";
    if (remote || capabilities)
        app = std::make_unique<QCoreApplication>(argc, argv);
    else
        app = std::make_unique<QApplication>(argc, argv);
    app->setApplicationName("midiplusplus");
    app->setOrganizationDomain("midiplusplus.local");
    if (capabilities) {
        Focus focus([] {});
        Shortcuts shortcuts([](QString) {}, [](QString) {});
        QJsonObject caps{{"cosmic_focus", focus.available()},
                         {"sober_window", focus.hasSoberWindow()},
                         {"sober_active", focus.sober()},
                         {"global_shortcuts_portal", shortcuts.available()},
                         {"uinput_writable", QFileInfo("/dev/uinput").isWritable()}};
        puts(QJsonDocument(caps).toJson(QJsonDocument::Compact).constData());
        return 0;
    }
    QString runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (runtime.isEmpty())
        throw std::runtime_error("XDG_RUNTIME_DIR required");
    auto socket = runtime + "/midiplusplus.sock";
    if (remote) {
        if (argc != 3)
            return 2;
        QLocalSocket client;
        client.connectToServer(socket);
        if (!client.waitForConnected(1000))
            return 1;
        client.write(QByteArray(argv[2]) + "\n");
        if (!client.waitForBytesWritten(1000) || !client.waitForReadyRead(2000))
            return 1;
        auto reply = client.readAll();
        if (std::string_view(argv[2]) == "status" && reply.startsWith("{")) {
            fputs(reply.constData(), stdout);
            return 0;
        }
        return reply == "ok\n" ? 0 : 2;
    }
    QLockFile lock(runtime + "/midiplusplus.lock");
    if (!lock.tryLock())
        throw std::runtime_error("Another MIDI++ instance is running");
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    QLocalServer::removeServer(socket);
    if (!server.listen(socket))
        throw std::runtime_error(server.errorString().toStdString());
    auto window = createWindow();
    QTimer signalsTimer;
    QObject::connect(&signalsTimer, &QTimer::timeout, [&] {
        if (terminating)
            window->close();
    });
    signalsTimer.start(25);
    QObject::connect(&server, &QLocalServer::newConnection, [&] {
        while (auto *client = server.nextPendingConnection()) {
            client->setReadBufferSize(128);
            QObject::connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
            auto read = [&, client] {
                if (client->canReadLine()) {
                    auto command = QString::fromLatin1(client->readLine().trimmed());
                    if (command == "status")
                        client->write(window->diagnostics());
                    else
                        client->write(window->control(command) ? "ok\n" : "invalid\n");
                    client->disconnectFromServer();
                }
            };
            QObject::connect(client, &QLocalSocket::readyRead, client, read);
            read();
        }
    });
    std::signal(SIGTERM, terminate_handler);
    std::signal(SIGINT, terminate_handler);
    auto files = app->arguments().mid(1);
    if (files.contains("--diagnostic") || files.contains("--diagnostic-long")) {
        QString name = files.contains("--diagnostic-long") ? "diagnostic-50s.mid" : "diagnostic.mid";
        auto fixture = QDir(app->applicationDirPath()).filePath("../share/midiplusplus/" + name);
        if (!QFileInfo::exists(fixture))
            fixture = QDir(app->applicationDirPath()).filePath("../resources/" + name);
        if (!QFileInfo::exists(fixture))
            throw std::runtime_error("Diagnostic fixture missing");
        files = {fixture};
    }
    window->add(files);
    window->show();
    return app->exec();
} catch (const std::exception &e) {
    qCritical("%s", e.what());
    return 1;
}
