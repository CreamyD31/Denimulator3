// Exercise the real Qt frontend and Java bridge without a copyrighted ROM.
#include "../integration/randomizer_dialog.h"
#include <QApplication>
#include <QElapsedTimer>
#include <QThread>
#include <iostream>
#include <stdexcept>

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
bool until(const std::function<bool()>& condition) {
    QElapsedTimer timer; timer.start();
    while (timer.elapsed() < 20000) {
        QApplication::processEvents();
        if (condition()) return true;
        QThread::msleep(10);
    }
    return false;
}
QPushButton* find_button(QWidget* parent, const QString& text) {
    for (auto* b : parent->findChildren<QPushButton*>()) if (b->text() == text) return b;
    throw std::runtime_error("Button missing");
}
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    try {
        QTemporaryDir user; require(user.isValid(), "User directory missing");
        QMainWindow main; main.resize(1400, 900); main.show();
        auto open = [&] {
            Denimulator3::ShowRandomizerDialog(&main, user.path(), [](const QString&) {});
            auto* dock = main.findChild<QDockWidget*>(QStringLiteral("DenimulatorPokemonRandomizer"));
            require(dock && dock->parentWidget() == &main && !dock->isFloating(), "Panel must be docked in emulator window");
            require(until([&] { return dock->findChild<QComboBox*>(QStringLiteral("randomizer.profiles"))->count() >= 4; }), "Engine/schema did not load");
            return dock;
        };
        auto* dock = open();
        require(dock->findChild<QTabWidget*>(QStringLiteral("randomizer.tabs"))->count() == 9, "Expected general options plus eight feature tabs");
        auto* profiles = dock->findChild<QComboBox*>(QStringLiteral("randomizer.profiles"));
        profiles->setCurrentText(Denimulator3::RText(u"Vorlage: Schwierigere Trainer"));
        find_button(dock, Denimulator3::RText(u"Profil laden"))->click();
        auto* level = dock->findChild<QSpinBox*>(QStringLiteral("randomizer.trainersLevelModifier"));
        require(until([&] { return level->value() == 20 && level->isEnabled(); }), "Difficulty profile not applied");
        auto* seed = dock->findChild<QLineEdit*>(QStringLiteral("randomizer.seed"));
        seed->setText(QStringLiteral("9223372036854775806"));
        QTimer::singleShot(100, [] {
            for (auto* w : QApplication::topLevelWidgets()) if (auto* input = qobject_cast<QInputDialog*>(w)) {
                input->setTextValue(Denimulator3::RText(u"Mein Testprofil")); input->accept();
            }
        });
        find_button(dock, Denimulator3::RText(u"Profil speichern \u2026"))->click();
        require(profiles->count() == 5, "Custom profile not stored");
        // Recreate frontend to prove persistence, not just an in-memory copy.
        delete dock; dock = open();
        profiles = dock->findChild<QComboBox*>(QStringLiteral("randomizer.profiles"));
        profiles->setCurrentText(Denimulator3::RText(u"Mein Testprofil"));
        find_button(dock, Denimulator3::RText(u"Profil laden"))->click();
        require(until([&] { return dock->findChild<QSpinBox*>(QStringLiteral("randomizer.trainersLevelModifier"))->value() == 20; }), "Saved options were lost");
        require(dock->findChild<QLineEdit*>(QStringLiteral("randomizer.seed"))->text() == QStringLiteral("9223372036854775806"), "64-bit seed lost precision");
        QApplication::processEvents();
        bool visible = false;
        for (auto* group : dock->findChildren<QGroupBox*>()) visible |= group->isVisible();
        require(visible, "Native settings must be visible");
        if (argc > 1) main.grab().save(QString::fromLocal8Bit(argv[1]));
        std::cout << "PASS: docked native tabs, builtin profile, saved profile reload and exact 64-bit seed\n";
        return 0;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
