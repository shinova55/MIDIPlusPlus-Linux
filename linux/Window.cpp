#include "Window.hpp"
#include "Focus.hpp"
#include "Live.hpp"
#include "Player.hpp"
#include "Shortcuts.hpp"
#include "Transpose.h"
#include <QtConcurrent>
#include <QtWidgets>
#include <csignal>

namespace {

class Spectrum : public QWidget {
    Player &player;
    std::array<int, 32> levels{};
    std::array<uint32_t, 128> previous{};

  public:
    Spectrum(Player &p) : player(p) {
        setMinimumSize(160, 48);
        setAccessibleName("Note activity spectrum");
    }
    void paintEvent(QPaintEvent *) override {
        QPainter painter(this);
        painter.fillRect(rect(), QColor("#17171d"));
        auto hits = player.hits();
        for (int i = 0; i < 32; ++i) {
            levels[i] = std::max(0, levels[i] - 1);
            for (int k = i * 4; k < i * 4 + 4; ++k)
                if (previous[k] != hits[k])
                    levels[i] = 1 + (hits[k] & 127) / 16;
            for (int j = 0; j < 8; ++j)
                painter.fillRect(i * width() / 32, (7 - j) * height() / 8, width() / 32 - 1, height() / 8 - 1,
                                 j < levels[i] ? QColor("#54cf71") : QColor("#303038"));
        }
        previous = hits;
    }
};

class Window : public PlaybackWindow {
    Player player;
    std::unique_ptr<Focus> focus;
    std::unique_ptr<Shortcuts> shortcuts;
    midi::Config &cfg = midi::Config::getInstance();
    std::unique_ptr<Live> liveInput;
    QComboBox sources;
    QTimer liveArm;
    QFile logfile;
    QString configPath;
    std::vector<std::string> unavailableFiles;
    QSettings prefs;
    QListWidget library;
    QTableWidget tracks;
    QLabel title, status, metadata;
    QLCDNumber lcd{8};
    Spectrum spectrum{player};
    QSlider timeline{Qt::Horizontal};
    QCheckBox guard{"Sober only"}, compact{"Compact"}, next{"Auto next"};
    QPushButton play{"Play"}, stop{"Stop all keys"};
    QTimer arm, refresh, pitchAdjust;
    int gameShift = 0, desiredShift = 0;
    QDoubleSpinBox speed;
    QSpinBox manualKey;
    QComboBox appearance;
    QCheckBox autoPitch{"Auto transpose"};
    uint64_t analysisId = 0;
    bool analyzing = false;
    QThreadPool background;
    QFutureWatcher<std::shared_ptr<Song>> loader;
    std::atomic<bool> cancel{};
    QString pending;
    std::atomic<uint64_t> transportEpoch{};
    bool loading = false;
    bool continueAfterLoad = false;
    int64_t loopA = 0, loopB = 0;
    QComboBox loop;
    void log(QString text) {
        status.setText(text);
        if (logfile.isOpen()) {
            logfile.write(QDateTime::currentDateTime().toString(Qt::ISODate).toUtf8() + " " + text.toUtf8() +
                          "\n");
            logfile.flush();
        }
    }
    void editVelocity() {
        QDialog dialog(this);
        dialog.setWindowTitle("Velocity curve");
        QVBoxLayout layout(&dialog);
        QCheckBox use("Send velocity keys");
        use.setChecked(cfg.playback.velocityKeys);
        layout.addWidget(&use);
        QComboBox curves;
        curves.addItems({"Linear coarse", "Linear fine", "Low volume", "Logarithmic", "Exponential"});
        for (auto &c : cfg.playback.customVelocityCurves)
            curves.addItem(QString::fromStdString(c.name));
        curves.setCurrentIndex(cfg.playback.velocityCurveIndex);
        layout.addWidget(&curves);
        QTableWidget points(4, 8);
        points.setAccessibleName("Velocity levels 1 through 32");
        layout.addWidget(&points);
        auto fill = [&] {
            int i = curves.currentIndex();
            auto values =
                i >= 5 ? cfg.playback.customVelocityCurves.at(i - 5).velocityValues : out::builtin_curve(i);
            for (int j = 0; j < 32; ++j) {
                auto *spin = new QSpinBox;
                spin->setRange(1, 127);
                spin->setValue(values[j]);
                points.setCellWidget(j / 8, j % 8, spin);
            }
            points.resizeColumnsToContents();
        };
        fill();
        connect(&curves, &QComboBox::currentIndexChanged, &dialog, fill);
        QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        layout.addWidget(&buttons);
        connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        if (dialog.exec() != QDialog::Accepted)
            return;
        int i = curves.currentIndex();
        auto values =
            i >= 5 ? cfg.playback.customVelocityCurves.at(i - 5).velocityValues : out::builtin_curve(i);
        auto original = values;
        for (int j = 0; j < 32; ++j)
            values[j] = static_cast<QSpinBox *>(points.cellWidget(j / 8, j % 8))->value();
        if (values != original) {
            if (i < 5) {
                i = 5 + cfg.playback.customVelocityCurves.size();
                cfg.playback.customVelocityCurves.push_back({"Custom " + std::to_string(i - 4), values});
            } else
                cfg.playback.customVelocityCurves[i - 5].velocityValues = values;
        }
        cfg.playback.velocityKeys = use.isChecked();
        cfg.playback.velocityCurveIndex = i;
        cfg.playback.velocityCurve = static_cast<midi::VelocityCurveType>(std::min(i, 5));
        out::reload();
    }
    void save() {
        cfg.playlistFiles = unavailableFiles;
        for (int i = 0; i < library.count(); ++i)
            cfg.playlistFiles.push_back(library.item(i)->data(Qt::UserRole).toString().toStdString());
        cfg.ui.darkMode = appearance.currentIndex() - 1;
        cfg.ui.compact = compact.isChecked();
        try {
            cfg.saveToFile(configPath.toStdString());
        } catch (const std::exception &e) {
            log(e.what());
        }
    }
    void enqueue(QString path) {
        if (!QFileInfo(path).isFile() ||
            !QRegularExpression("\\.midi?$", QRegularExpression::CaseInsensitiveOption)
                 .match(path)
                 .hasMatch())
            return;
        for (int i = 0; i < library.count(); ++i)
            if (library.item(i)->data(Qt::UserRole) == path)
                return;
        auto *item = new QListWidgetItem(QFileInfo(path).fileName(), &library);
        item->setData(Qt::UserRole, path);
    }
    void load(QString path) {
        panic();
        player.load(nullptr);
        tracks.setRowCount(0);
        title.setText("Loading…");
        if (loading) {
            pending = path;
            cancel = true;
            return;
        }
        cancel = false;
        loading = true;
        LoadOptions opt{cfg.playback.noteHandlingMode, cfg.legit, cfg.midi.DETECT_DRUMS};
        loader.setFuture(QtConcurrent::run(&background,
            [this, path, opt] { return load_song(path.toStdString(), opt, nullptr, &cancel); }));
    }
    void loaded() {
        loading = false;
        if (!pending.isEmpty()) {
            load(std::exchange(pending, {}));
            return;
        }
        try {
            auto s = loader.result();
            if (!s)
                return;
            player.load(s);
            title.setText(QString::fromStdString(s->path.filename().string()));
            QSignalBlocker blocked(tracks);
            tracks.setRowCount(s->tracks.size());
            for (int i = 0; i < tracks.rowCount(); ++i) {
                const auto &t = s->tracks[i];
                for (int j = 0; j < 2; ++j) {
                    auto *check = new QTableWidgetItem;
                    check->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsSelectable);
                    check->setCheckState(Qt::Unchecked);
                    tracks.setItem(i, j, check);
                }
                QStringList cells = {QString::fromStdString(t.name), QString::fromStdString(t.instrument),
                                     QString::number(t.notes), ""};
                for (int j = 0; j < cells.size(); ++j)
                    tracks.setItem(i, 2 + j, new QTableWidgetItem(cells[j]));
            }
            loopA = 0;
            loopB = s->length;
            updateLoop();
            auto seconds = s->length / 1000000000;
            metadata.setText(QString("%1 notes · %2 tracks · %3 BPM · %4:%5")
                                 .arg(s->notes)
                                 .arg(s->tracks.size())
                                 .arg(s->bpm)
                                 .arg(seconds / 60)
                                 .arg(seconds % 60, 2, 10, QChar('0')));
            log(QString("%1 notes · %2 BPM · %3 tracks").arg(s->notes).arg(s->bpm).arg(s->tracks.size()));
            prefs.setValue("last", QString::fromStdString(s->path.string()));
            analyze();
            if (!analyzing && std::exchange(continueAfterLoad, false) && guard.isChecked() && focus->sober())
                start();
        } catch (const std::exception &e) {
            title.setText("Load failed");
            log(e.what());
        } catch (...) {
            title.setText("Load failed");
            log("Unable to read MIDI file");
        }
    }
    void analyze() {
        auto id = ++analysisId;
        analyzing = false;
        desiredShift = 0;
        auto song = player.song();
        if (!song || !autoPitch.isChecked() || cfg.playback.output == out::Mode::MidiConnect)
            return;
        analyzing = true;
        TransposeOptions opt;
        opt.key = manualKey.value();
        opt.range = 12;
        opt.fold = cfg.playback.outOfRange;
        opt.layout = cfg.playback.keys88 ? "FULL" : "LIMITED";
        opt.batchMs = cfg.playback.batchMs;
        bool solo = false;
        for (int i = 0; i < tracks.rowCount(); ++i)
            solo |= tracks.item(i, 1)->checkState() == Qt::Checked;
        for (int i = 0; i < tracks.rowCount(); ++i)
            opt.tracks.push_back(tracks.item(i, 0)->checkState() != Qt::Checked &&
                                 (!solo || tracks.item(i, 1)->checkState() == Qt::Checked));
        auto *watcher = new QFutureWatcher<TransposePlan>(this);
        connect(watcher, &QFutureWatcherBase::finished, this, [this, watcher, id, song] {
            watcher->deleteLater();
            if (id != analysisId || song != player.song())
                return;
            analyzing = false;
            try {
                auto plan = watcher->result();
                desiredShift = plan.semitones;
                log(QString("Auto transpose · %1 · piano shift %2")
                        .arg(QString::fromStdString(plan.key))
                        .arg(desiredShift));
                if (std::exchange(continueAfterLoad, false) && guard.isChecked() && focus->sober())
                    start();
            } catch (...) {
                continueAfterLoad = false;
                log("Transposition analysis failed");
            }
        });
        watcher->setFuture(QtConcurrent::run(&background, [song, opt] { return TransposeEngine{}.plan(*song, opt); }));
    }
    void updateLoop() { player.set_loop(loop.currentIndex(), loopA, loopB); }
    void openOutput() {
        input::open_keyboard();
        if (cfg.playback.output == out::Mode::MidiConnect) {
            input::Batch batch;
            out::sink(out::Mode::MidiConnect).reset(batch);
        }
    }
    void start() {
        if (!player.song())
            return;
        if (analyzing) {
            log("Calculating transposition · press Play when ready");
            return;
        }
        liveArm.stop();
        liveInput->stop();
        if (guard.isChecked() && !focus->sober()) {
            log("Select the Sober piano and press Play again using your compositor shortcut.");
            return;
        }
        try {
            openOutput();
            if (cfg.playback.output == out::Mode::Keys && gameShift != desiredShift) {
                int step = gameShift < desiredShift ? 1 : -1;
                auto &at = cfg.auto_transpose;
                auto stroke = input::parse_key(step > 0 ? at.TRANSPOSE_UP_KEY : at.TRANSPOSE_DOWN_KEY);
                if (!stroke) {
                    log("Invalid transpose key mapping");
                    return;
                }
                {
                    input::Batch batch;
                    batch.tap(*stroke);
                }
                if (input::keyboard_failed()) {
                    log("Piano adjustment failed");
                    return;
                }
                gameShift += step;
                pitchAdjust.start(50);
                return;
            }
            player.set_key(manualKey.value() - (cfg.playback.output == out::Mode::Keys ? gameShift : 0));
            player.play();
            log(guard.isChecked() ? "Playing to focused Sober"
                                  : "Playing to focused application · focus guard off");
        } catch (const std::exception &e) {
            log(e.what());
        }
    }

  public:
    static QString songId(const QString &path) {
        return QString::fromLatin1(QCryptographicHash::hash(path.toUtf8(), QCryptographicHash::Sha256).toHex());
    }
    QByteArray request(QString command) override {
        auto json = [](const QJsonObject &object) {
            return QJsonDocument(object).toJson(QJsonDocument::Compact) + '\n';
        };
        auto song = player.song();
        if (command == "status") return diagnostics();
        if (command == "current-song") {
            if (!song) return json({{"song", QJsonValue::Null}});
            const auto path = QString::fromStdString(song->path.string());
            return json({{"song", QJsonObject{{"id", songId(path)}, {"path", path}}}});
        }
        if (command == "duration") return json({{"duration_ns", song ? song->length : qint64(0)}});
        if (command == "position") return json({{"position_ns", qint64(player.position())}});
        if (command == "speed") return json({{"speed", player.speed()}});
        if (command == "output-mode") return json({{"output_mode", QString::fromLatin1(out::mode_name(player.output()))}});
        if (command == "list-songs") {
            QJsonArray songs;
            for (int i = 0; i < library.count(); ++i) {
                auto path = library.item(i)->data(Qt::UserRole).toString();
                songs.append(QJsonObject{{"id", songId(path)}, {"path", path}});
            }
            return json({{"songs", songs}});
        }
        if (command.startsWith("select-song ")) {
            const auto id = command.mid(12);
            for (int i = 0; i < library.count(); ++i) {
                if (songId(library.item(i)->data(Qt::UserRole).toString()) == id) {
                    library.setCurrentRow(i);
                    return "ok\n";
                }
            }
            return "invalid\n";
        }
        if (command == "previous" || command == "next") {
            const int row = library.currentRow() + (command == "next" ? 1 : -1);
            if (row < 0 || row >= library.count()) return "invalid\n";
            library.setCurrentRow(row);
            return "ok\n";
        }
        if (command.startsWith("set-speed ")) {
            static const QRegularExpression syntax("^([0-9]+)(\\.[0-9]{1,2})?$");
            const auto argument = command.mid(10);
            bool valid = false;
            double value = argument.toDouble(&valid);
            if (!valid || !syntax.match(argument).hasMatch() || value < speed.minimum() || value > speed.maximum())
                return "invalid\n";
            speed.setValue(value);
            return "ok\n";
        }
        if (command.startsWith("seek-ns ")) {
            const auto argument = command.mid(8);
            static const QRegularExpression syntax("^[0-9]+$");
            bool valid = false;
            const auto ns = argument.toLongLong(&valid);
            if (!valid || !syntax.match(argument).hasMatch() || !song || ns > song->length)
                return "invalid\n";
            player.seek(ns);
            return "ok\n";
        }
        return control(command) ? "ok\n" : "invalid\n";
    }
    QByteArray diagnostics() const override {
        auto song = player.song();
        return QJsonDocument(QJsonObject{{"playing", player.playing()},
                                         {"position_ns", qint64(player.position())},
                                         {"loading", loading},
                                         {"speed", player.speed()},
                                         {"duration_ns", qint64(song ? song->length : 0)},
                                         {"output_mode", QString::fromLatin1(out::mode_name(player.output()))},
                                         {"midiconnect_dropped", qint64(out::dropped())},
                                         {"events", song ? qint64(song->size()) : 0},
                                         {"focus_guard", guard.isChecked()},
                                         {"focus_available", focus->available()},
                                         {"sober_active", focus->sober()},
                                         {"uinput_edges", qint64(input::submitted_edges())},
                                         {"write_failures", qint64(input::write_failures())},
                                         {"notes_scheduled", qint64(player.notes_played())}})
                   .toJson(QJsonDocument::Compact) +
               "\n";
    }
    void panic() {
        ++transportEpoch;
        pitchAdjust.stop();
        const bool canReset = !guard.isChecked() || (focus && focus->sober());
        if (!canReset) input::close_keyboard();
        player.pause();
        liveArm.stop();
        if (liveInput)
            liveInput->stop();
        arm.stop();
        input::close_keyboard(canReset && cfg.playback.output == out::Mode::MidiConnect);
        continueAfterLoad = false;
        player.release();
        player.seek(0);
        log("Stopped");
    }
    bool control(QString command) override {
        if (command == "panic" || command == "stop") {
            // A previous focus loss can leave receiver-side state pending after uinput closes.
            if (cfg.playback.output == out::Mode::MidiConnect && guard.isChecked() && focus->sober() &&
                out::receiver_needs_reset()) {
                try {
                    input::open_keyboard();
                } catch (const std::exception &e) {
                    log(e.what());
                }
            }
            panic();
        }
        else if (command == "play-pause") {
            if (arm.isActive() || pitchAdjust.isActive() || player.playing()) {
                pitchAdjust.stop();
                arm.stop();
                player.pause();
                log("Paused");
            } else if (player.song()) {
                if (guard.isChecked() && focus->sober())
                    start();
                else {
                    log("Playback in 3 seconds · focus the piano now");
                    arm.start(3000);
                }
            }
        } else if (command == "seek-forward")
            player.skip(10000000000LL);
        else if (command == "seek-backward")
            player.skip(-10000000000LL);
        else
            return false;
        return true;
    }
    void add(QStringList paths) override {
        int initial = library.count();
        for (auto &p : paths)
            enqueue(QFileInfo(p).absoluteFilePath());
        if (library.count() > initial)
            library.setCurrentRow(initial);
    }
    Window() {
        setWindowTitle(QStringLiteral("MIDI++ " MPP_VERSION " · Unofficial Linux port"));
        setAcceptDrops(true);
        resize(940, 580);
        auto dir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
        if (!QDir().mkpath(dir))
            throw std::runtime_error("Cannot create configuration directory");
        auto logDir =
            qEnvironmentVariable("XDG_STATE_HOME", QDir::homePath() + "/.local/state") + "/midiplusplus/logs";
        if (QDir().mkpath(logDir)) {
            logfile.setFileName(logDir + "/player.log");
            if (logfile.size() > 1024 * 1024) {
                QFile::remove(logDir + "/previous.log");
                QFile::rename(logfile.fileName(), logDir + "/previous.log");
            }
            if (!logfile.open(QIODevice::WriteOnly | QIODevice::Append))
                qWarning("Cannot open MIDI++ log");
        }
        configPath = dir + "/config.json";
        QString legacy = QDir(QCoreApplication::applicationDirPath()).filePath("config.json");
        if (!QFileInfo::exists(configPath) && QFileInfo(legacy).isFile() && !QFile::copy(legacy, configPath))
            throw std::runtime_error("Could not import config.json");
        auto warnings = cfg.loadFromFile(configPath.toStdString());
        out::reload();
        player.set_batching(cfg.playback.batchMs);
        auto *root = new QVBoxLayout(this);
        auto *upper = new QHBoxLayout;
        root->addLayout(upper);
        auto *lib = new QGroupBox("Library");
        upper->addWidget(lib, 1);
        auto *left = new QVBoxLayout(lib);
        left->addWidget(&library);
        auto button = [this](QBoxLayout *row, QString name, auto f) {
            auto *b = new QPushButton(name);
            row->addWidget(b);
            connect(b, &QPushButton::clicked, this, f);
            return b;
        };
        button(left, "Add MIDI files…", [this] {
            add(QFileDialog::getOpenFileNames(this, "Open MIDI", {}, "MIDI (*.mid *.midi *.MID *.MIDI)"));
        });
        button(left, "Add library folder…", [this] {
            auto dir =
                QFileDialog::getExistingDirectory(this, "Music library", prefs.value("folder").toString());
            if (dir.isEmpty())
                return;
            prefs.setValue("folder", dir);
            QStringList files;
            for (auto f : QDir(dir).entryList(QDir::Files, QDir::Name))
                files << QDir(dir).filePath(f);
            add(files);
        });
        auto *nav = new QHBoxLayout;
        left->addLayout(nav);
        button(nav, "Previous", [this] { library.setCurrentRow(std::max(0, library.currentRow() - 1)); });
        button(nav, "Next", [this] {
            if (library.currentRow() + 1 < library.count())
                library.setCurrentRow(library.currentRow() + 1);
        });
        auto *deck = new QGroupBox("Now playing");
        upper->addWidget(deck, 3);
        auto *controls = new QVBoxLayout(deck);
        title.setText("Choose a MIDI file");
        title.setTextFormat(Qt::PlainText);
        controls->addWidget(&title);
        controls->addWidget(&metadata);
        auto *display = new QHBoxLayout;
        controls->addLayout(display);
        display->addWidget(&lcd);
        display->addWidget(&spectrum);
        auto *row = new QHBoxLayout;
        controls->addLayout(row);
        row->addWidget(&play);
        connect(&play, &QPushButton::clicked, [this] { control("play-pause"); });
        button(row, "Restart", [this] {
            panic();
            control("play-pause");
        });
        button(row, "−10s", [this] { control("seek-backward"); });
        button(row, "+10s", [this] { control("seek-forward"); });
        row->addWidget(&stop);
        connect(&stop, &QPushButton::clicked, [this] { panic(); });
        timeline.setRange(0, 10000);
        timeline.setAccessibleName("Song position");
        controls->addWidget(&timeline);
        connect(&timeline, &QSlider::sliderReleased, [this] {
            if (auto s = player.song())
                player.seek(s->length * (timeline.value() / 10000.0));
        });
        auto *options = new QVBoxLayout;
        controls->addLayout(options);
        row = new QHBoxLayout;
        options->addLayout(row);
        speed.setRange(.1, 4);
        speed.setSingleStep(.1);
        speed.setValue(1);
        speed.setSuffix("×");
        row->addWidget(new QLabel("Tempo"));
        row->addWidget(&speed);
        connect(&speed, &QDoubleSpinBox::valueChanged, [this](double v) { player.set_speed(v); });
        manualKey.setRange(-24, 24);
        row->addWidget(new QLabel("Key"));
        row->addWidget(&manualKey);
        row->addWidget(&autoPitch);
        autoPitch.setChecked(cfg.auto_transpose.ENABLED);
        connect(&manualKey, &QSpinBox::valueChanged, [this](int value) {
            player.set_key(value - (cfg.playback.output == out::Mode::Keys ? gameShift : 0));
            analyze();
        });
        connect(&autoPitch, &QCheckBox::toggled, [this](bool on) {
            panic();
            cfg.auto_transpose.ENABLED = on;
            analyze();
        });
        pitchAdjust.setSingleShot(true);
        connect(&pitchAdjust, &QTimer::timeout, [this] { start(); });
        row = new QHBoxLayout;
        options->addLayout(row);
        row->addWidget(&loop);
        loop.addItems({"Loop off", "Loop song", "Loop A–B"});
        connect(&loop, &QComboBox::currentIndexChanged, [this] { updateLoop(); });
        button(row, "Set A", [this] {
            loopA = std::max<int64_t>(0, player.position());
            updateLoop();
        });
        button(row, "Set B", [this] {
            loopB = player.position();
            updateLoop();
        });
        row->addWidget(&next);
        row = new QHBoxLayout;
        options->addLayout(row);
        auto *sustain = new QComboBox;
        sustain->addItems({"Sustain off", "Pedal", "Inverted pedal", "Hold notes", "Always"});
        sustain->setCurrentIndex(static_cast<int>(cfg.playback.sustain));
        row->addWidget(sustain);
        connect(sustain, &QComboBox::currentIndexChanged, [this](int v) {
            cfg.playback.sustain = static_cast<midi::SustainMode>(v);
            out::reload();
        });
        auto *full = new QCheckBox("88 keys");
        full->setChecked(cfg.playback.keys88);
        row->addWidget(full);
        connect(full, &QCheckBox::toggled, [this](bool v) {
            cfg.playback.keys88 = v;
            out::reload();
            analyze();
        });
        button(row, "Velocity…", [this] { editVelocity(); });
        row->addWidget(&guard);
        appearance.setAccessibleName("Appearance");
        appearance.setObjectName("appearance");
        appearance.addItems({"System default", "Light", "Dark"});
        row->addWidget(&appearance);
        row->addWidget(&compact);
        row = new QHBoxLayout;
        options->addLayout(row);
        liveInput = std::make_unique<Live>([this] { return !guard.isChecked() || focus->sober(); });
        auto *output = new QComboBox;
        output->setAccessibleName("Output mode");
        output->setObjectName("outputMode");
        output->addItems({"Keys", "MidiConnect"});
        output->setCurrentIndex(cfg.playback.output == out::Mode::MidiConnect);
        player.set_output(cfg.playback.output);
        liveInput->setOutput(cfg.playback.output);
        row->addWidget(new QLabel("Output"));
        row->addWidget(output);
        connect(output, &QComboBox::currentIndexChanged, [this](int index) {
            panic();
            cfg.playback.output = index ? out::Mode::MidiConnect : out::Mode::Keys;
            liveInput->setOutput(cfg.playback.output);
            player.set_output(cfg.playback.output);
            analyze();
            save();
        });
        row->addWidget(new QLabel("Live MIDI"));
        row->addWidget(&sources);
        auto enumerate = [this] {
            auto previous = sources.currentText();
            sources.clear();
            sources.addItems(liveInput->sources());
            int index = sources.findText(previous);
            if (index >= 0)
                sources.setCurrentIndex(index);
        };
        liveInput->setDevicesChanged(enumerate);
        enumerate();
        auto *channels = new QComboBox;
        channels->addItem("All channels");
        for (int i = 1; i <= 16; ++i)
            channels->addItem(QString("Ch %1").arg(i));
        channels->setCurrentIndex(std::clamp(cfg.ui.midiChannel, -1, 15) + 1);
        liveInput->setChannel(channels->currentIndex() - 1);
        row->addWidget(channels);
        connect(channels, &QComboBox::currentIndexChanged, [this](int i) {
            cfg.ui.midiChannel = i - 1;
            liveInput->setChannel(i - 1);
        });
        button(row, "Refresh", enumerate);
        button(row, "Enable input", [this] {
            panic();
            if (sources.currentIndex() < 0) {
                log("No ALSA MIDI source selected");
                return;
            }
            log("Focus the piano within 3 seconds");
            liveArm.start(3000);
        });
        liveArm.setSingleShot(true);
        connect(&liveArm, &QTimer::timeout, [this] {
            if (guard.isChecked() && !focus->sober()) {
                log("Sober is not focused");
                return;
            }
            try {
                openOutput();
                log(liveInput->connectSource(sources.currentText()) ? "Live MIDI active"
                                                                    : "ALSA connection failed");
            } catch (const std::exception &e) {
                log(e.what());
            }
        });
        shortcuts = std::make_unique<Shortcuts>([this](QString id) { control(id); },
                                                [this](QString text) { log(text); });
        if (shortcuts->available())
            button(row, "Bind shortcuts…", [this] { shortcuts->bind(); });
        root->addWidget(&tracks);
        tracks.setColumnCount(6);
        tracks.setHorizontalHeaderLabels({"Mute", "Solo", "Track", "Instrument", "Notes", "Level"});
        tracks.horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        tracks.setEditTriggers(QAbstractItemView::NoEditTriggers);
        connect(&tracks, &QTableWidget::itemChanged, [this](QTableWidgetItem *item) {
            if (item->column() > 1)
                return;
            bool solo = false;
            for (int i = 0; i < tracks.rowCount(); ++i)
                solo |= tracks.item(i, 1)->checkState() == Qt::Checked;
            for (int i = 0; i < tracks.rowCount(); ++i)
                player.set_track_enabled(i, tracks.item(i, 0)->checkState() != Qt::Checked &&
                                                (!solo || tracks.item(i, 1)->checkState() == Qt::Checked));
        });
        status.setWordWrap(true);
        status.setTextFormat(Qt::PlainText);
        root->addWidget(&status);
        connect(&compact, &QCheckBox::toggled, [this, lib](bool v) {
            lib->setVisible(!v);
            tracks.setVisible(!v);
            adjustSize();
        });
        auto applyAppearance = [this](int index) {
            constexpr Qt::ColorScheme schemes[]{Qt::ColorScheme::Unknown, Qt::ColorScheme::Light,
                                                Qt::ColorScheme::Dark};
            QGuiApplication::styleHints()->setColorScheme(schemes[index]);
            setPalette(QPalette()); // Restore native palette inheritance in System mode.
            const bool darkRequested = index == 2;
            if (index && (palette().window().color().lightness() < 128) != darkRequested) {
                // Some platform plugins ignore explicit color-scheme requests.
                QPalette fallback(darkRequested ? QColor("#27272d") : QColor("#ededf0"));
                fallback.setColor(QPalette::Highlight, QColor("#356848"));
                fallback.setColor(QPalette::HighlightedText, Qt::white);
                setPalette(fallback);
            }
        };
        appearance.setCurrentIndex(cfg.ui.darkMode + 1);
        applyAppearance(appearance.currentIndex());
        connect(&appearance, &QComboBox::currentIndexChanged, this, applyAppearance);
        compact.setChecked(cfg.ui.compact);
        focus = std::make_unique<Focus>([this] {
            if (focus && guard.isChecked() && !focus->sober()) input::close_keyboard();
            if (focus && guard.isChecked() && liveInput->active() && !focus->sober())
                liveInput->stop();
            if (focus && guard.isChecked() && (player.playing() || pitchAdjust.isActive()) &&
                !focus->sober()) {
                pitchAdjust.stop();
                player.pause();
                log("Paused · Sober lost focus");
            }
        });
        guard.setChecked(true);
        connect(&guard, &QCheckBox::toggled, [this](bool enabled) {
            panic();
            if (!enabled)
                log("Focus guard off · output follows keyboard focus");
        });
        log(focus->available() ? "COSMIC focus monitoring ready"
                               : "Focus detection unavailable · uncheck Sober only for manual playback");
        if (!warnings.empty())
            log(QString::fromStdString(warnings.front()));
        connect(&loader, &QFutureWatcherBase::finished, [this] { loaded(); });
        arm.setSingleShot(true);
        connect(&arm, &QTimer::timeout, [this] { start(); });
        player.start([this] {
            auto endedEpoch = transportEpoch.load();
            QMetaObject::invokeMethod(
                this,
                [this, endedEpoch] {
                    if (endedEpoch == transportEpoch.load() && next.isChecked() && guard.isChecked() &&
                        focus->sober() && library.currentRow() + 1 < library.count()) {
                        library.setCurrentRow(library.currentRow() + 1);
                        continueAfterLoad = true;
                    }
                },
                Qt::QueuedConnection);
        });
        connect(&refresh, &QTimer::timeout, [this] {
            if (input::keyboard_failed() && (player.playing() || liveInput->active())) {
                panic();
                log("Virtual keyboard disconnected");
            }
            play.setText(player.playing()                             ? "Pause"
                         : (arm.isActive() || pitchAdjust.isActive()) ? "Cancel"
                                                                      : "Play");
            auto pos = std::max<int64_t>(0, player.position());
            auto sec = pos / 1000000000;
            lcd.display(QString("%1:%2").arg(sec / 60).arg(sec % 60, 2, 10, QChar('0')));
            if (auto s = player.song(); s && s->length && !timeline.isSliderDown())
                timeline.setValue(10000.0 * pos / s->length);
            spectrum.update();
            auto live = player.tracks();
            for (int i = std::max(0, tracks.rowAt(0));
                 i < tracks.rowCount() && i < int(live.count) &&
                 tracks.rowViewportPosition(i) < tracks.viewport()->height();
                 ++i) {
                auto &a = live.live[i];
                auto active = a.mask[0].load() || a.mask[1].load();
                tracks.item(i, 5)->setText(active ? QString((a.hit.load() & 127) / 16 + 1, QChar(0x2588))
                                                  : QString());
            }
        });
        refresh.start(50);
        connect(&library, &QListWidget::currentRowChanged, [this](int i) {
            if (i >= 0)
                load(library.item(i)->data(Qt::UserRole).toString());
        });
        int last = 0;
        for (auto &f : cfg.playlistFiles) {
            if (!QFileInfo::exists(QString::fromStdString(f)))
                unavailableFiles.push_back(f);
            enqueue(QString::fromStdString(f));
            if (QString::fromStdString(f) == prefs.value("last").toString())
                last = library.count() - 1;
        }
        if (library.count())
            library.setCurrentRow(last);
        for (auto [key, cmd] : {std::pair{cfg.hotkeys.PLAY_PAUSE_KEY, "play-pause"},
                                {cfg.hotkeys.REWIND_KEY, "seek-backward"},
                                {cfg.hotkeys.SKIP_KEY, "seek-forward"},
                                {cfg.hotkeys.EMERGENCY_EXIT_KEY, "panic"}}) {
            auto name = QString::fromStdString(key);
            if (name.startsWith("VK_", Qt::CaseInsensitive))
                name.remove(0, 3);
            connect(new QShortcut(QKeySequence::fromString(name), this), &QShortcut::activated,
                    [this, cmd] { control(cmd); });
        }
    }
    ~Window() {
        refresh.stop();
        panic();
        cancel = true;
        liveInput->stop();
        player.shutdown();
        input::close_keyboard();
        background.waitForDone();
        save();
    }
    void dragEnterEvent(QDragEnterEvent *e) override {
        if (e->mimeData()->hasUrls())
            e->acceptProposedAction();
    }
    void dropEvent(QDropEvent *e) override {
        QStringList files;
        for (auto u : e->mimeData()->urls())
            files << u.toLocalFile();
        add(files);
    }
};
} // namespace

std::unique_ptr<PlaybackWindow> createWindow() { return std::make_unique<Window>(); }
