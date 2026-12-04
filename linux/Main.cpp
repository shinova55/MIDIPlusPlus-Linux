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
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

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
    struct stat st{};
    if (!QDir::isAbsolutePath(runtime) || lstat(QFile::encodeName(runtime).constData(), &st) != 0 ||
        !S_ISDIR(st.st_mode) || st.st_uid != geteuid() || (st.st_mode & 0077))
        throw std::runtime_error("XDG_RUNTIME_DIR must be a private directory owned by the desktop user");
    auto socket = runtime + "/midiplusplus.sock";
    if (remote) {
        if (argc != 3 && argc != 4)
            return 2;
        QLocalSocket client;
        client.connectToServer(socket);
        if (!client.waitForConnected(1000))
            return 1;
        QByteArray command = argv[2];
        if (argc == 4) command += QByteArray(" ") + argv[3];
        if (command.size() > 126 || command.contains('\n') || command.contains('\r')) return 2;
        client.write(command + '\n');
        if (!client.waitForBytesWritten(1000)) return 1;
        QByteArray reply;
        do {
            if (!client.bytesAvailable() && !client.waitForReadyRead(3000) && !client.bytesAvailable())
                return 1;
            reply += client.readAll();
        } while (!reply.endsWith('\n'));
        if (reply.startsWith("{")) {
            fwrite(reply.constData(), 1, reply.size(), stdout);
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
            struct ucred peer{};
            socklen_t length = sizeof(peer);
            if (getsockopt(client->socketDescriptor(), SOL_SOCKET, SO_PEERCRED, &peer, &length) != 0 ||
                peer.uid != geteuid()) {
                client->abort();
                client->deleteLater();
                continue;
            }
            client->setReadBufferSize(128);
            QTimer::singleShot(3000, client, [client] {
                if (client->state() == QLocalSocket::ConnectedState) client->disconnectFromServer();
            });
            QObject::connect(client, &QLocalSocket::disconnected, client, &QObject::deleteLater);
            auto read = [&, client] {
                if (client->canReadLine()) {
                    auto line = client->readLine();
                    line.chop(1);
                    if (line.endsWith('\r')) line.chop(1);
                    client->write(window->request(QString::fromLatin1(line)));
                    client->disconnectFromServer();
                } else if (client->bytesAvailable() >= 128) {
                    client->write("invalid\n");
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
