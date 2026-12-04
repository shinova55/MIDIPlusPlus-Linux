#include "Window.hpp"
#include <QTest>
#include <QtWidgets>
#include <iostream>

void require(bool value, const char *message) {
    if (!value)
        throw std::runtime_error(message);
}
QCheckBox *checkbox(PlaybackWindow &window, QString label) {
    for (auto *box : window.findChildren<QCheckBox *>())
        if (box->text() == label)
            return box;
    throw std::runtime_error("checkbox missing");
}
int main(int argc, char **argv) try {
    QTemporaryDir temp;
    qputenv("XDG_RUNTIME_DIR", temp.path().toUtf8());
    qputenv("XDG_CONFIG_HOME", temp.path().toUtf8());
    qputenv("XDG_STATE_HOME", temp.path().toUtf8());
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("WAYLAND_DISPLAY", "test-missing-display");
    QApplication app(argc, argv);
    app.setApplicationName("midiplusplus");
    auto window = createWindow();
    window->show();
    window->add({QString::fromLocal8Bit(argv[1])});
    auto *table = window->findChild<QTableWidget *>();
    require(table && QTest::qWaitFor([&] { return table->rowCount() == 1; }, 2000), "tracks failed to load");
    require(window->findChild<QListWidget *>()->count() == 1, "playlist");
    table->item(0, 0)->setCheckState(Qt::Checked);
    table->item(0, 1)->setCheckState(Qt::Checked);
    window->control("seek-forward");
    auto state = [&] { return QJsonDocument::fromJson(window->diagnostics()).object(); };
    require(state()["position_ns"].toInteger() > 0, "seek");
    window->control("panic");
    require(state()["position_ns"].toInteger() == 0, "panic position");
    auto *output = window->findChild<QComboBox *>("outputMode");
    require(output, "missing output selector");
    output->setCurrentIndex(1);
    require(state()["output_mode"] == "MidiConnect" && !state()["playing"].toBool(), "output switch");
    auto *theme = window->findChild<QComboBox *>("appearance");
    require(theme && theme->count() == 3, "theme choices");
    theme->setCurrentIndex(2);
    require(QTest::qWaitFor([&] { return window->palette().window().color().lightness() < 128; }, 500),
            "dark palette");
    theme->setCurrentIndex(0);
    theme->setCurrentIndex(1);
    require(QTest::qWaitFor([&] { return window->palette().window().color().lightness() >= 128; }, 500),
            "light palette");
    checkbox(*window, "Compact")->setChecked(true);
    require(!table->isVisible(), "compact tracks");
    checkbox(*window, "Auto transpose")->setChecked(true);
    // Close with analysis outstanding. A subsequent window reloads the shared configuration.
    window.reset();
    window = createWindow();
    require(checkbox(*window, "Compact")->isChecked() && window->findChild<QComboBox *>("appearance")->currentIndex() == 1,
            "settings persistence");
    require(state()["output_mode"] == "MidiConnect", "output persistence");
    QFile invalid(temp.filePath("truncated.mid"));
    require(invalid.open(QIODevice::WriteOnly), "create truncated MIDI");
    invalid.write("MThd");
    invalid.close();
    window->add({invalid.fileName()});
    window.reset(); // A failed load must never throw from window teardown.
    return 0;
} catch (const std::exception &error) {
    std::cerr << error.what() << '\n';
    return 1;
}
