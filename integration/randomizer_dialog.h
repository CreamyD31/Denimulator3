// Denimulator3 integration for the unmodified UPR ZX 4.6.1 application.
// GPL-2.0-or-later. This header's contents are included in the upstream patch.
#pragma once
#include <functional>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QLabel>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSaveFile>
#include <QUrl>
#include <QVBoxLayout>

namespace Denimulator3 {

inline void ShowRandomizerDialog(QWidget* parent, const QString& user_directory,
                                 const std::function<void(const QString&)>& boot_game) {
    const QString name = QStringLiteral("DenimulatorPokemonRandomizer");
    if (auto* existing = parent->findChild<QDialog*>(name, Qt::FindDirectChildrenOnly)) {
        existing->showNormal();
        existing->raise();
        existing->activateWindow();
        return;
    }
    auto* dialog = new QDialog(parent);
    dialog->setObjectName(name);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QStringLiteral("Denimulator3 \u2013 Pok\u00e9mon randomisieren"));
    dialog->resize(580, 340);
    auto* layout = new QVBoxLayout(dialog);
    auto* heading = new QLabel(QStringLiteral("Pok\u00e9RandoZX 4.6.1 \u2013 alle Originalfunktionen"), dialog);
    QFont heading_font = heading->font();
    heading_font.setBold(true);
    heading->setFont(heading_font);
    layout->addWidget(heading);
    auto* description = new QLabel(QStringLiteral(
        "1. \u00d6ffne den Randomizer und w\u00e4hle dort deine Ausgangs-ROM.\n"
        "2. Stelle Pok\u00e9mon, Starter, Trainer, Attacken, Items, Seed und weitere Optionen ein.\n"
        "3. Speichere eine neue Datei \u00fcber Randomize (Save).\n"
        "4. \u00d6ffne die fertige 3DS-Datei hier mit \u201eGespeicherte ROM starten\u201c."), dialog);
    description->setWordWrap(true);
    layout->addWidget(description);
    auto* note = new QLabel(QStringLiteral(
        "Die vollst\u00e4ndige Originaloberfl\u00e4che \u00f6ffnet sich in einem eigenen Fenster. "
        "F\u00fcr Denimulator3 bei 3DS-Spielen die Ausgabe als Datei (.cxi) w\u00e4hlen. "
        "Ausgabe als Ordner (LayeredFS) bleibt im Randomizer verf\u00fcgbar, wird hier aber nicht automatisch installiert. "
        "Die verf\u00fcgbaren Optionen h\u00e4ngen wie im Original vom geladenen Spiel ab. "
        "Die Ausgangsdatei unter einem anderen Namen aufbewahren."), dialog);
    note->setWordWrap(true);
    layout->addWidget(note);
    const QString data_directory = QDir(user_directory).filePath(QStringLiteral("randomizer-zx"));
    const QDir tools(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("randomizer")));
    auto* open = new QPushButton(QStringLiteral("Pok\u00e9RandoZX \u00f6ffnen"), dialog);
    auto* result = new QPushButton(QStringLiteral("Gespeicherte 3DS-ROM starten\u2026"), dialog);
    auto* logs = new QPushButton(QStringLiteral("Randomizer-Daten und Protokoll \u00f6ffnen"), dialog);
    auto* close = new QPushButton(QStringLiteral("Schlie\u00dfen"), dialog);
    auto* status = new QLabel(dialog);
    status->setWordWrap(true);
    layout->addWidget(open);
    layout->addWidget(result);
    layout->addWidget(logs);
    layout->addWidget(status);
    layout->addWidget(close);

    QObject::connect(open, &QPushButton::clicked, dialog, [dialog, open, status, tools, data_directory] {
#ifdef _WIN32
        const QString java = tools.filePath(QStringLiteral("runtime/bin/javaw.exe"));
#else
        const QString java = tools.filePath(QStringLiteral("runtime/bin/java"));
#endif
        const QString bundled_jar = tools.filePath(QStringLiteral("PokeRandoZX.jar"));
        if (!QFileInfo::exists(java) || !QFileInfo::exists(bundled_jar)) {
            QMessageBox::critical(dialog, QStringLiteral("Randomizer fehlt"), QStringLiteral(
                "Die mitgelieferten Randomizer-Dateien sind unvollst\u00e4ndig. "
                "Bitte entpacke das gesamte neue Denimulator3-Paket einschlie\u00dflich des Ordners randomizer."));
            return;
        }
        if (!QDir().mkpath(data_directory)) {
            QMessageBox::critical(dialog, QStringLiteral("Ordner nicht beschreibbar"),
                QStringLiteral("Der Ordner f\u00fcr Randomizer-Einstellungen konnte nicht angelegt werden."));
            return;
        }
        // Upstream stores settings and custom names beside its JAR. Keep
        // that working copy in the user's profile, even for read-only installs.
        const QString working_jar = QDir(data_directory).filePath(QStringLiteral("PokeRandoZX-4.6.1.jar"));
        QFile source(bundled_jar);
        if (!source.open(QIODevice::ReadOnly)) {
            QMessageBox::critical(dialog, QStringLiteral("Randomizer nicht lesbar"), bundled_jar);
            return;
        }
        const QByteArray contents = source.readAll();
        if (contents.isEmpty() || source.error() != QFileDevice::NoError) {
            QMessageBox::critical(dialog, QStringLiteral("Lesefehler"),
                QStringLiteral("Die Randomizer-Datei konnte nicht vollst\u00e4ndig gelesen werden."));
            return;
        }
        QFile existing(working_jar);
        const bool current = existing.open(QIODevice::ReadOnly) && existing.readAll() == contents;
        existing.close();
        if (!current) {
            QSaveFile output(working_jar);
            if (!output.open(QIODevice::WriteOnly) || output.write(contents) != contents.size() || !output.commit()) {
                QMessageBox::critical(dialog, QStringLiteral("Randomizer nicht speicherbar"),
                    QStringLiteral("Die Arbeitskopie des Randomizers konnte nicht gespeichert werden."));
                return;
            }
        }
        QProcess process;
        process.setProgram(java);
        process.setArguments({QStringLiteral("-Xmx4608M"), QStringLiteral("-jar"), working_jar,
                              QStringLiteral("please-use-the-launcher")});
        process.setWorkingDirectory(data_directory);
        process.setProcessChannelMode(QProcess::MergedChannels);
        process.setStandardOutputFile(QDir(data_directory).filePath(QStringLiteral("launcher.log")), QIODevice::Append);
        // A detached process lets a save finish even if the integration dialog
        // or emulator closes. Never kill a randomization operation implicitly.
        if (!process.startDetached()) {
            QMessageBox::critical(dialog, QStringLiteral("Start fehlgeschlagen"), process.errorString());
            return;
        }
        open->setEnabled(false);
        status->setText(QStringLiteral(
            "Der Randomizer wurde gestartet. Nach dem Speichern kannst du die neue 3DS-ROM hier \u00f6ffnen. "
            "Du kannst dieses Fenster schlie\u00dfen; der Randomizer bleibt ge\u00f6ffnet."));
    });
    QObject::connect(result, &QPushButton::clicked, dialog, [dialog, boot_game] {
        const QString file = QFileDialog::getOpenFileName(dialog, QStringLiteral("Randomisierte 3DS-ROM \u00f6ffnen"),
            QString(), QStringLiteral("3DS-ROM (*.cxi *.cci *.3ds *.app)"));
        if (file.isEmpty()) return;
        if (!QFileInfo(file).isFile() || !QFileInfo(file).isReadable()) {
            QMessageBox::warning(dialog, QStringLiteral("Datei nicht lesbar"), file);
            return;
        }
        const auto launch = boot_game;
        dialog->close();
        launch(file);
    });
    QObject::connect(logs, &QPushButton::clicked, dialog, [data_directory] {
        if (QDir().mkpath(data_directory)) QDesktopServices::openUrl(QUrl::fromLocalFile(data_directory));
    });
    QObject::connect(close, &QPushButton::clicked, dialog, &QDialog::close);
    dialog->show();
}
} // namespace Denimulator3
