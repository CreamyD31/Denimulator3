// GPL-2.0-or-later. Native Qt frontend for the separate GPL3 Java engine.
#pragma once
#include <functional>
#include <memory>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFont>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QDockWidget>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMap>
#include <QStringList>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSpinBox>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

namespace Denimulator3 {
inline QString RText(const char16_t* text) { return QString::fromUtf16(text); }

class NativeRandomizerDock : public QDockWidget {
    QDir tools;
    QString data_directory;
    std::function<void(const QString&)> boot_game;
    QTabWidget* tabs;
    QWidget* controls;
    QLineEdit *source, *update, *seed;
    QComboBox *profiles, *format;
    QLabel* status;
    QPushButton* launch;
    QJsonArray schema;
    QJsonObject defaults;
    QMap<QString, QWidget*> editors;
    QMap<QString, QJsonObject> profile_data;
    QString last_output;
    bool busy = false;

    static QPushButton* button(const QString& text, QLayout* layout) {
        auto* b = new QPushButton(text);
        layout->addWidget(b);
        return b;
    }
    void notice(const QString& text) { QMessageBox::information(this, RText(u"Pok\u00e9mon-Randomizer"), text); }
    bool save_json(const QString& file, const QJsonObject& object) {
        QSaveFile out(file);
        const QByteArray bytes = QJsonDocument(object).toJson();
        if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() || !out.commit()) {
            notice(RText(u"Die Datei konnte nicht gespeichert werden: ") + file);
            return false;
        }
        return true;
    }
    QJsonObject collect() const {
        QJsonObject values;
        for (auto it = editors.cbegin(); it != editors.cend(); ++it) {
            QWidget* w = it.value();
            QString value;
            if (auto* check = qobject_cast<QCheckBox*>(w)) value = check->isChecked() ? QStringLiteral("true") : QStringLiteral("false");
            else if (auto* combo = qobject_cast<QComboBox*>(w)) value = combo->currentData().toString();
            else if (auto* spin = qobject_cast<QSpinBox*>(w)) value = QString::number(spin->value());
            else if (w->property("kind").toString() == QStringLiteral("flags")) {
                int flags = 0;
                for (auto* flag_check : w->findChildren<QCheckBox*>()) if (flag_check->isChecked()) flags |= flag_check->property("bit").toInt();
                value = QString::number(flags);
            } else {
                QStringList starters;
                for (auto* starter_combo : w->findChildren<QComboBox*>()) starters.append(starter_combo->currentData().toString());
                value = starters.join(QLatin1Char(','));
            }
            values.insert(it.key(), value);
        }
        return values;
    }
    void apply(const QJsonObject& values) {
        for (auto it = values.begin(); it != values.end(); ++it) {
            QWidget* w = editors.value(it.key(), nullptr);
            if (!w) continue;
            QString v = it.value().toString();
            if (auto* check = qobject_cast<QCheckBox*>(w)) check->setChecked(v == QStringLiteral("true"));
            else if (auto* combo = qobject_cast<QComboBox*>(w)) {
                int index = combo->findData(v);
                if (index >= 0) combo->setCurrentIndex(index);
            } else if (auto* spin = qobject_cast<QSpinBox*>(w)) spin->setValue(v.toInt());
            else if (w->property("kind").toString() == QStringLiteral("flags")) {
                for (auto* flag_check : w->findChildren<QCheckBox*>()) flag_check->setChecked((v.toInt() & flag_check->property("bit").toInt()) != 0);
            } else {
                const QStringList starters = v.split(QLatin1Char(','));
                const auto boxes = w->findChildren<QComboBox*>();
                for (int i = 0; i < boxes.size() && i < starters.size(); ++i) {
                    int index = boxes[i]->findData(starters[i]);
                    if (index < 0) { boxes[i]->addItem(starters[i], starters[i]); index = boxes[i]->count() - 1; }
                    boxes[i]->setCurrentIndex(index);
                }
            }
        }
        dependencies();
    }
    void dependencies() {
        const auto v = collect();
        for (auto* editor : editors) editor->setEnabled(!editor->property("unsupported").toBool());
        const QMap<QString, QString> rules = {
            {QStringLiteral("customStarters"), QStringLiteral("startersMod=CUSTOM")},
            {QStringLiteral("currentRestrictions"), QStringLiteral("limitPokemon=true")},
            {QStringLiteral("trainersLevelModifier"), QStringLiteral("trainersLevelModified=true")},
            {QStringLiteral("wildLevelModifier"), QStringLiteral("wildLevelsModified=true")},
            {QStringLiteral("staticLevelModifier"), QStringLiteral("staticLevelModified=true")},
            {QStringLiteral("totemLevelModifier"), QStringLiteral("totemLevelsModified=true")},
            {QStringLiteral("minimumCatchRateLevel"), QStringLiteral("useMinimumCatchRate=true")},
            {QStringLiteral("guaranteedMoveCount"), QStringLiteral("startWithGuaranteedMoves=true")},
            {QStringLiteral("trainersForceFullyEvolvedLevel"), QStringLiteral("trainersForceFullyEvolved=true")},
            {QStringLiteral("movesetsGoodDamagingPercent"), QStringLiteral("movesetsForceGoodDamaging=true")},
            {QStringLiteral("tmsGoodDamagingPercent"), QStringLiteral("tmsForceGoodDamaging=true")},
            {QStringLiteral("tutorsGoodDamagingPercent"), QStringLiteral("tutorsForceGoodDamaging=true")},
            {QStringLiteral("updateBaseStatsToGeneration"), QStringLiteral("updateBaseStats=true")},
            {QStringLiteral("updateMovesToGeneration"), QStringLiteral("updateMoves=true")},
        };
        for (auto it = rules.begin(); it != rules.end(); ++it) {
            const QStringList pair = it.value().split(QLatin1Char('='));
            if (editors.contains(it.key())) editors[it.key()]->setEnabled(!editors[it.key()]->property("unsupported").toBool() && v.value(pair[0]).toString() == pair[1]);
        }
    }
    QMap<QString, QString> request(bool settings = true) const {
        QMap<QString, QString> result;
        if (settings) {
            const auto v = collect();
            for (auto it = v.begin(); it != v.end(); ++it) result.insert(QStringLiteral("setting.") + it.key(), it.value().toString());
        }
        result.insert(QStringLiteral("source"), source->text());
        result.insert(QStringLiteral("update"), update->text());
        result.insert(QStringLiteral("seed"), seed->text());
        const QString names = QDir(data_directory).filePath(QStringLiteral("customnames.rncn"));
        if (QFileInfo::exists(names)) result.insert(QStringLiteral("customNames"), names);
        return result;
    }
    void call(const QString& operation, const QMap<QString, QString>& args,
              const std::function<void(const QJsonObject&)>& done) {
        if (busy) return;
#ifdef _WIN32
        const QString java = tools.filePath(QStringLiteral("runtime/bin/java.exe"));
        const QString separator = QStringLiteral(";");
#else
        const QString java = tools.filePath(QStringLiteral("runtime/bin/java"));
        const QString separator = QStringLiteral(":");
#endif
        if (!QFileInfo::exists(java) || !QFileInfo::exists(tools.filePath(QStringLiteral("bridge/RandomizerBridge.class")))) {
            notice(RText(u"Randomizer-Dateien fehlen. Bitte das vollst\u00e4ndige neue ZIP einschlie\u00dflich randomizer entpacken.")); return;
        }
        if (!QDir().mkpath(data_directory)) { notice(RText(u"Benutzerordner ist nicht beschreibbar.")); return; }
        auto job = std::make_shared<QTemporaryDir>(QDir(data_directory).filePath(QStringLiteral("job-XXXXXX")));
        if (!job->isValid()) { notice(RText(u"Arbeitsordner konnte nicht angelegt werden.")); return; }
        QFile input(job->filePath(QStringLiteral("request.properties")));
        QByteArray payload;
        for (auto it = args.begin(); it != args.end(); ++it) payload += it.key().toUtf8() + '=' + it.value().toUtf8().toBase64() + '\n';
        if (!input.open(QIODevice::WriteOnly) || input.write(payload) != payload.size()) { notice(RText(u"Auftrag konnte nicht gespeichert werden.")); return; }
        input.close();
        busy = true;
        controls->setEnabled(false); tabs->setEnabled(false); launch->setEnabled(false);
        status->setText(RText(u"Bitte warten \u2026 Die Randomizer-Engine arbeitet."));
        auto* process = new QProcess(this);
        process->setWorkingDirectory(data_directory);
        process->setProcessChannelMode(QProcess::MergedChannels);
        process->setProgram(java);
        process->setArguments({QStringLiteral("-Xmx4608M"), QStringLiteral("-Djava.awt.headless=true"),
            QStringLiteral("-cp"), tools.filePath(QStringLiteral("PokeRandoZX.jar")) + separator + tools.filePath(QStringLiteral("bridge")),
            QStringLiteral("RandomizerBridge"), operation, input.fileName(), job->filePath(QStringLiteral("response.json"))});
        auto completed = std::make_shared<bool>(false);
        auto finish = [this, process, job, done, completed] {
            if (*completed) return;
            *completed = true;
            busy = false; controls->setEnabled(true); tabs->setEnabled(true); launch->setEnabled(!last_output.isEmpty());
            const QByteArray log = process->readAll();
            QFile logfile(QDir(data_directory).filePath(QStringLiteral("native-launcher.log")));
            if (logfile.open(QIODevice::WriteOnly | QIODevice::Append)) logfile.write(log);
            QFile output(job->filePath(QStringLiteral("response.json")));
            QJsonObject reply;
            if (output.open(QIODevice::ReadOnly)) reply = QJsonDocument::fromJson(output.readAll()).object();
            process->deleteLater();
            if (!reply.value(QStringLiteral("ok")).toBool()) {
                status->setText(RText(u"Der Auftrag ist fehlgeschlagen."));
                QString error = reply.value(QStringLiteral("error")).toString();
                if (error.isEmpty()) error = RText(u"Engine konnte nicht gestartet werden oder wurde beendet.\n") + QString::fromUtf8(log.right(3000));
                notice(error); return;
            }
            status->setText(RText(u"Bereit.")); done(reply);
        };
        connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [finish](int, QProcess::ExitStatus) { finish(); });
        connect(process, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError error) { if (error == QProcess::FailedToStart) finish(); });
        process->start();
    }
    void build(const QJsonObject& reply) {
        schema = reply.value(QStringLiteral("schema")).toArray();
        defaults = reply.value(QStringLiteral("values")).toObject();
        QMap<QString, QVBoxLayout*> pages;
        QMap<QString, QFormLayout*> groups;
        const QStringList tab_order = {RText(u"Allgemein"), RText(u"Eigenschaften"), RText(u"Starter & Tausch"),
            RText(u"Attacken"), RText(u"Trainer"), RText(u"Wilde Pok\u00e9mon"), RText(u"TM & Tutoren"), RText(u"Items"), RText(u"Zusatzoptionen")};
        for (const auto& tab : tab_order) {
            auto* area = new QScrollArea; area->setWidgetResizable(true);
            auto* page = new QWidget; auto* box = new QVBoxLayout(page); box->setAlignment(Qt::AlignTop);
            area->setWidget(page); tabs->addTab(area, QString(tab).replace(QLatin1Char('&'), QStringLiteral("&&"))); pages.insert(tab, box);
        }
        for (const auto& entry : schema) {
            const auto item = entry.toObject();
            const QString tab = item.value(QStringLiteral("tab")).toString();
            const QString group = tab + QLatin1Char('/') + item.value(QStringLiteral("group")).toString();
            if (!pages.contains(tab)) {
                auto* area = new QScrollArea; area->setWidgetResizable(true);
                auto* page = new QWidget; auto* box = new QVBoxLayout(page); box->setAlignment(Qt::AlignTop);
                area->setWidget(page); tabs->addTab(area, tab); pages.insert(tab, box);
            }
            if (!groups.contains(group)) {
                auto* box = new QGroupBox(item.value(QStringLiteral("group")).toString());
                auto* form = new QFormLayout(box); form->setRowWrapPolicy(QFormLayout::WrapLongRows);
                form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
                pages[tab]->addWidget(box); groups.insert(group, form);
            }
            const QString key = item.value(QStringLiteral("key")).toString();
            const QString type = item.value(QStringLiteral("type")).toString();
            const QString label = item.value(QStringLiteral("label")).toString();
            QWidget* editor = nullptr;
            if (type == QStringLiteral("bool")) {
                auto* check = new QCheckBox(label); editor = check;
                groups[group]->addRow(check);
                connect(check, &QCheckBox::toggled, this, [this] { dependencies(); });
            } else if (type == QStringLiteral("enum")) {
                auto* combo = new QComboBox; editor = combo;
                for (const auto& choice : item.value(QStringLiteral("choices")).toArray()) {
                    auto c = choice.toObject(); combo->addItem(c.value(QStringLiteral("label")).toString(), c.value(QStringLiteral("value")).toString());
                }
                connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { dependencies(); });
                groups[group]->addRow(label, editor);
            } else if (type == QStringLiteral("int")) {
                auto* spin = new QSpinBox; editor = spin;
                spin->setRange(item.value(QStringLiteral("min")).toInt(), item.value(QStringLiteral("max")).toInt());
                groups[group]->addRow(label, editor);
            } else {
                editor = new QWidget; editor->setProperty("kind", type);
                auto* box = new QVBoxLayout(editor); box->setContentsMargins(0, 0, 0, 0);
                if (type == QStringLiteral("flags")) {
                    for (const auto& choice : item.value(QStringLiteral("choices")).toArray()) {
                        auto c = choice.toObject(); auto* check = new QCheckBox(c.value(QStringLiteral("label")).toString());
                        check->setProperty("bit", c.value(QStringLiteral("value")).toInt()); box->addWidget(check);
                    }
                } else for (int i = 0; i < 3; ++i) {
                    auto* combo = new QComboBox; box->addWidget(combo);
                    combo->addItem(RText(u"ROM laden, um Pok\u00e9mon-Namen anzuzeigen"), QString::number(i + 1));
                }
                groups[group]->addRow(label, editor);
            }
            editor->setObjectName(QStringLiteral("randomizer.") + key);
            editor->setToolTip(item.value(QStringLiteral("help")).toString());
            editors.insert(key, editor);
        }
        apply(defaults);
        load_profiles();
    }
    void load_profiles() {
        profile_data.clear(); profiles->clear();
        auto preset = [this](const QString& name, const QJsonObject& changes) {
            QJsonObject settings = defaults;
            for (auto it = changes.begin(); it != changes.end(); ++it) settings.insert(it.key(), it.value());
            profile_data.insert(name, QJsonObject{{QStringLiteral("version"), 1}, {QStringLiteral("engine"), QStringLiteral("4.6.1")},
                {QStringLiteral("values"), settings}, {QStringLiteral("seed"), QString()}});
            profiles->addItem(name);
        };
        preset(RText(u"Vorlage: Unver\u00e4ndert"), {});
        preset(RText(u"Vorlage: Zuf\u00e4llige Starter"), {{QStringLiteral("startersMod"), QStringLiteral("RANDOM_WITH_TWO_EVOLUTIONS")}});
        preset(RText(u"Vorlage: Nuzlocke-Basis"), {{QStringLiteral("startersMod"), QStringLiteral("RANDOM_WITH_TWO_EVOLUTIONS")},
            {QStringLiteral("wildPokemonMod"), QStringLiteral("AREA_MAPPING")}, {QStringLiteral("wildPokemonRestrictionMod"), QStringLiteral("SIMILAR_STRENGTH")},
            {QStringLiteral("trainersMod"), QStringLiteral("RANDOM")}, {QStringLiteral("trainersUsePokemonOfSimilarStrength"), QStringLiteral("true")},
            {QStringLiteral("changeImpossibleEvolutions"), QStringLiteral("true")}});
        preset(RText(u"Vorlage: Schwierigere Trainer"), {{QStringLiteral("trainersMod"), QStringLiteral("RANDOM")},
            {QStringLiteral("trainersLevelModified"), QStringLiteral("true")}, {QStringLiteral("trainersLevelModifier"), QStringLiteral("20")},
            {QStringLiteral("betterTrainerMovesets"), QStringLiteral("true")}, {QStringLiteral("randomizeHeldItemsForBossTrainerPokemon"), QStringLiteral("true")},
            {QStringLiteral("sensibleItemsOnlyForTrainerPokemon"), QStringLiteral("true")}});
        QDir dir(QDir(data_directory).filePath(QStringLiteral("profiles"))); dir.mkpath(QStringLiteral("."));
        for (const auto& file : dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Name)) {
            QFile input(dir.filePath(file)); if (!input.open(QIODevice::ReadOnly)) continue;
            const auto p = QJsonDocument::fromJson(input.readAll()).object();
            if (p.value(QStringLiteral("version")).toInt() != 1 || p.value(QStringLiteral("engine")).toString() != QStringLiteral("4.6.1") || !p.value(QStringLiteral("values")).isObject()) continue;
            const QString name = p.value(QStringLiteral("name")).toString();
            if (name.isEmpty() || profile_data.contains(name)) continue;
            profile_data.insert(name, p); profiles->addItem(name);
        }
    }
    void original() {
        const QString bundled = tools.filePath(QStringLiteral("PokeRandoZX.jar"));
        const QString working = QDir(data_directory).filePath(QStringLiteral("PokeRandoZX-4.6.1.jar"));
        QFile source_file(bundled);
        if (!source_file.open(QIODevice::ReadOnly)) { notice(RText(u"Original-Randomizer fehlt.")); return; }
        const auto bytes = source_file.readAll();
        if (bytes.isEmpty() || source_file.error() != QFileDevice::NoError) { notice(RText(u"Original-Randomizer konnte nicht gelesen werden.")); return; }
        QFile existing(working);
        const bool current = existing.open(QIODevice::ReadOnly) && existing.readAll() == bytes;
        existing.close();
        if (!current) {
            QSaveFile output(working);
            if (!output.open(QIODevice::WriteOnly) || output.write(bytes) != bytes.size() || !output.commit()) { notice(RText(u"Arbeitskopie konnte nicht angelegt werden.")); return; }
        }
#ifdef _WIN32
        const QString java = tools.filePath(QStringLiteral("runtime/bin/javaw.exe"));
#else
        const QString java = tools.filePath(QStringLiteral("runtime/bin/java"));
#endif
        QProcess process; process.setProgram(java);
        process.setArguments({QStringLiteral("-Xmx4608M"), QStringLiteral("-jar"), working, QStringLiteral("please-use-the-launcher")});
        process.setWorkingDirectory(data_directory);
        if (!process.startDetached()) notice(RText(u"Originaloberfl\u00e4che konnte nicht gestartet werden."));
    }
protected:
    bool eventFilter(QObject* object, QEvent* event) override {
        if (object == parentWidget() && event->type() == QEvent::Close && busy) {
            notice(RText(u"Der Randomizer arbeitet noch. Bitte den Auftrag abschlie\u00dfen lassen, bevor du Denimulator3 beendest."));
            event->ignore(); return true;
        }
        return QDockWidget::eventFilter(object, event);
    }
public:
    NativeRandomizerDock(QMainWindow* parent, const QString& user_directory,
                         std::function<void(const QString&)> boot)
        : QDockWidget(RText(u"Pok\u00e9mon-Randomizer \u00b7 Profile"), parent),
          tools(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("randomizer"))),
          data_directory(QDir(user_directory).filePath(QStringLiteral("randomizer-zx"))), boot_game(std::move(boot)) {
        setObjectName(QStringLiteral("DenimulatorPokemonRandomizer"));
        setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
        setMinimumSize(620, 520);
        parent->installEventFilter(this);
        auto* root = new QWidget; auto* layout = new QVBoxLayout(root); setWidget(root);
        auto* title = new QLabel(RText(u"Pok\u00e9mon nach deinen Regeln"));
        QFont font = title->font(); font.setBold(true); font.setPointSize(font.pointSize() + 2); title->setFont(font); layout->addWidget(title);
        controls = new QWidget; auto* top = new QVBoxLayout(controls); top->setContentsMargins(0, 0, 0, 0); layout->addWidget(controls);
        auto* source_row = new QHBoxLayout; top->addLayout(source_row);
        source = new QLineEdit; source->setPlaceholderText(RText(u"Entschl\u00fcsselte Pok\u00e9mon-3DS-ROM")); source_row->addWidget(source);
        auto* browse = button(RText(u"ROM laden \u2026"), source_row);
        connect(browse, &QPushButton::clicked, this, [this] {
            const QString file = QFileDialog::getOpenFileName(this, RText(u"Ausgangs-ROM w\u00e4hlen"), source->text(), QStringLiteral("3DS-ROM (*.cxi *.cci *.3ds *.app)"));
            if (file.isEmpty()) return; source->setText(file);
            call(QStringLiteral("inspect"), request(), [this](const QJsonObject& r) {
                const auto saved = collect();
                auto* starter = editors.value(QStringLiteral("customStarters"));
                if (starter) for (auto* combo : starter->findChildren<QComboBox*>()) {
                    combo->clear();
                    for (const auto& entry : r.value(QStringLiteral("pokemon")).toArray()) {
                        auto p = entry.toObject(); combo->addItem(QString::number(p.value(QStringLiteral("id")).toInt()) + QStringLiteral(" \u00b7 ") + p.value(QStringLiteral("name")).toString(), QString::number(p.value(QStringLiteral("id")).toInt()));
                    }
                }
                apply(saved);
                const int generation = r.value(QStringLiteral("generation")).toInt();
                for (const auto& entry : schema) {
                    const auto item = entry.toObject(); auto* w = editors.value(item.value(QStringLiteral("key")).toString());
                    if (item.value(QStringLiteral("group")).toString().contains(RText(u"Herrscher"))) w->setProperty("unsupported", generation != 7);
                    if (item.value(QStringLiteral("group")).toString().contains(RText(u"Tutor"))) w->setProperty("unsupported", !r.value(QStringLiteral("tutors")).toBool());
                }
                auto* tweaks = editors.value(QStringLiteral("currentMiscTweaks"));
                if (tweaks) for (auto* check : tweaks->findChildren<QCheckBox*>()) check->setEnabled((r.value(QStringLiteral("tweaks")).toInt() & check->property("bit").toInt()) != 0);
                dependencies();
                status->setText(RText(u"Geladen: ") + r.value(QStringLiteral("romName")).toString());
            });
        });
        auto* profile_row = new QHBoxLayout; top->addLayout(profile_row);
        profiles = new QComboBox; profiles->setObjectName(QStringLiteral("randomizer.profiles")); profile_row->addWidget(profiles, 1);
        auto* load = button(RText(u"Profil laden"), profile_row);
        connect(load, &QPushButton::clicked, this, [this] {
            const auto p = profile_data.value(profiles->currentText());
            if (p.isEmpty()) return;
            QMap<QString, QString> req;
            const auto v = p.value(QStringLiteral("values")).toObject();
            for (auto it = v.begin(); it != v.end(); ++it) req.insert(QStringLiteral("setting.") + it.key(), it.value().toString());
            const auto saved_seed = p.value(QStringLiteral("seed")).toString();
            const bool nuzlocke = profiles->currentText().contains(QStringLiteral("Nuzlocke"));
            call(QStringLiteral("schema"), req, [this, saved_seed, nuzlocke](const QJsonObject& reply) {
                apply(reply.value(QStringLiteral("values")).toObject()); seed->setText(saved_seed);
                status->setText(nuzlocke ? RText(u"Profil geladen. Nuzlocke-Regeln werden nicht automatisch durchgesetzt.") : RText(u"Profil geladen."));
            });
        });
        auto* save = button(RText(u"Profil speichern \u2026"), profile_row);
        connect(save, &QPushButton::clicked, this, [this] {
            bool ok = false;
            QString name = QInputDialog::getText(this, RText(u"Eigenes Profil speichern"), RText(u"Profilname (Optionen und Seed werden gespeichert):"), QLineEdit::Normal, QString(), &ok).trimmed();
            if (!ok || name.isEmpty()) return;
            if (name.size() > 80) { notice(RText(u"Bitte einen Profilnamen mit maximal 80 Zeichen verwenden.")); return; }
            if (name.startsWith(RText(u"Vorlage:"))) { notice(RText(u"Bitte einen eigenen Profilnamen w\u00e4hlen.")); return; }
            if (profile_data.contains(name) && QMessageBox::question(this, RText(u"Profil ersetzen"), RText(u"Das vorhandene Profil \u00fcberschreiben?")) != QMessageBox::Yes) return;
            auto p = QJsonObject{{QStringLiteral("version"), 1}, {QStringLiteral("engine"), QStringLiteral("4.6.1")}, {QStringLiteral("name"), name},
                {QStringLiteral("seed"), seed->text()}, {QStringLiteral("values"), collect()}};
            const QString filename = QString::fromLatin1(QCryptographicHash::hash(name.toUtf8(), QCryptographicHash::Sha256).toHex()) + QStringLiteral(".json");
            if (save_json(QDir(data_directory).filePath(QStringLiteral("profiles/") + filename), p)) { load_profiles(); profiles->setCurrentText(name); status->setText(RText(u"Profil gespeichert.")); }
        });
        auto* option_row = new QHBoxLayout; top->addLayout(option_row);
        seed = new QLineEdit; seed->setPlaceholderText(RText(u"Seed: leer = zuf\u00e4llig")); seed->setObjectName(QStringLiteral("randomizer.seed")); option_row->addWidget(seed);
        format = new QComboBox; format->addItem(RText(u"Neue CXI-Datei"), false); format->addItem(RText(u"LayeredFS-Ordner"), true); option_row->addWidget(format);
        update = new QLineEdit; update->setPlaceholderText(RText(u"Optionales Spielupdate (.cia)")); option_row->addWidget(update);
        auto* update_button = button(RText(u"Update \u2026"), option_row);
        connect(update_button, &QPushButton::clicked, this, [this] { const auto path = QFileDialog::getOpenFileName(this, RText(u"Spielupdate laden"), QString(), QStringLiteral("3DS-Update (*.cia)")); if (!path.isEmpty()) { update->setText(path); format->setCurrentIndex(1); } });
        tabs = new QTabWidget; tabs->setObjectName(QStringLiteral("randomizer.tabs")); tabs->setUsesScrollButtons(true); layout->addWidget(tabs, 1);
        auto* actions = new QHBoxLayout; top->addLayout(actions);
        auto* import_button = button(RText(u"Einstellungen laden \u2026"), actions);
        auto* export_button = button(RText(u"Einstellungen speichern \u2026"), actions);
        auto* string_button = button(RText(u"Einstellungsstring \u2026"), actions);
        connect(import_button, &QPushButton::clicked, this, [this] { const auto file = QFileDialog::getOpenFileName(this, RText(u"Pok\u00e9RandoZX-Einstellungen laden"), QString(), QStringLiteral("Randomizer-Einstellungen (*.rnqs)")); if (file.isEmpty()) return; auto r = request(false); r.insert(QStringLiteral("settingsFile"), file); call(QStringLiteral("import"), r, [this](const QJsonObject& v) { apply(v.value(QStringLiteral("values")).toObject()); }); });
        connect(export_button, &QPushButton::clicked, this, [this] { const auto file = QFileDialog::getSaveFileName(this, RText(u"Pok\u00e9RandoZX-Einstellungen speichern"), QString(), QStringLiteral("Randomizer-Einstellungen (*.rnqs)")); if (file.isEmpty()) return; auto r = request(); r.insert(QStringLiteral("settingsFile"), file); call(QStringLiteral("export"), r, [](const QJsonObject&) {}); });
        connect(string_button, &QPushButton::clicked, this, [this] {
            call(QStringLiteral("schema"), request(), [this](const QJsonObject& r) {
                bool ok = false; const auto text = QInputDialog::getMultiLineText(this, RText(u"Einstellungsstring kopieren oder laden"), RText(u"Diesen String kopieren oder durch einen 4.6.1-String ersetzen:"), r.value(QStringLiteral("settingsString")).toString(), &ok);
                if (!ok) return; auto req = request(false); req.insert(QStringLiteral("settingsString"), text); call(QStringLiteral("import"), req, [this](const QJsonObject& reply) { apply(reply.value(QStringLiteral("values")).toObject()); });
            });
        });
        auto* bottom = new QHBoxLayout; layout->addLayout(bottom);
        auto* run = button(RText(u"Randomisieren und speichern \u2026"), bottom);
        run->setObjectName(QStringLiteral("randomizer.run"));
        launch = button(RText(u"Ergebnis spielen"), bottom); launch->setEnabled(false);
        connect(run, &QPushButton::clicked, this, [this] {
            if (busy || editors.isEmpty()) return;
            bool seed_ok = true; if (!seed->text().isEmpty()) { const auto n = seed->text().toLongLong(&seed_ok); seed_ok = seed_ok && n >= 0; }
            if (!seed_ok) { notice(RText(u"Bitte einen positiven ganzzahligen Seed bis 9223372036854775807 eingeben oder das Feld leer lassen.")); return; }
            if (!QFileInfo(source->text()).isFile()) { notice(RText(u"Bitte zuerst eine Ausgangs-ROM laden.")); return; }
            const bool directory = format->currentData().toBool();
            if (!update->text().isEmpty() && !directory) { notice(RText(u"Mit Spielupdate bitte LayeredFS-Ordner ausw\u00e4hlen.")); return; }
            QString output;
            if (directory) {
                const auto output_parent = QFileDialog::getExistingDirectory(this, RText(u"\u00dcbergeordneten Ordner ausw\u00e4hlen")); if (output_parent.isEmpty()) return;
                bool ok = false; const auto name = QInputDialog::getText(this, RText(u"Neuer Ausgabeordner"), RText(u"Name des neuen Unterordners:"), QLineEdit::Normal, QStringLiteral("randomisiert"), &ok);
                if (!ok || name.isEmpty() || name.contains(QLatin1Char('/')) || name.contains(QLatin1Char('\\')) || name == QStringLiteral("..") || name == QStringLiteral(".")) return;
                output = QDir(output_parent).filePath(name);
            } else { output = QFileDialog::getSaveFileName(this, RText(u"Neue randomisierte ROM speichern"), QString(), QStringLiteral("3DS-ROM (*.cxi)")); if (output.isEmpty()) return; if (!output.endsWith(QStringLiteral(".cxi"), Qt::CaseInsensitive)) output += QStringLiteral(".cxi"); }
            auto r = request(); r.insert(QStringLiteral("output"), output); r.insert(QStringLiteral("directory"), directory ? QStringLiteral("true") : QStringLiteral("false"));
            call(QStringLiteral("run"), r, [this, directory](const QJsonObject& reply) {
                seed->setText(reply.value(QStringLiteral("seed")).toString());
                last_output = directory ? QString() : reply.value(QStringLiteral("output")).toString(); launch->setEnabled(!directory);
                QString text = RText(u"Fertig. Seed: ") + seed->text() + RText(u"\nEinstellungen (.rnqs) und Protokoll (.log) liegen neben der Ausgabe.");
                if (!reply.value(QStringLiteral("adjusted")).toArray().isEmpty()) text += RText(u"\nDie Engine hat spielabh\u00e4ngig einige Optionen angepasst. Die wirksamen Optionen stehen in der erzeugten .rnqs-Datei.");
                if (directory) text += RText(u"\nLayeredFS muss vor dem Spielen als Mod installiert werden.");
                status->setText(text);
            });
        });
        connect(launch, &QPushButton::clicked, this, [this] { if (!busy && !last_output.isEmpty()) { hide(); boot_game(last_output); } });
        auto* more = new QHBoxLayout; layout->addLayout(more);
        auto* original_button = button(RText(u"Originaloberfl\u00e4che / weitere Werkzeuge \u2026"), more);
        connect(original_button, &QPushButton::clicked, this, [this] { if (!busy) original(); });
        auto* folder = button(RText(u"Profile und Protokolle \u00f6ffnen"), more);
        connect(folder, &QPushButton::clicked, this, [this] { QDir().mkpath(data_directory); QDesktopServices::openUrl(QUrl::fromLocalFile(data_directory)); });
        status = new QLabel(RText(u"Engine wird geladen \u2026")); status->setWordWrap(true); status->setTextFormat(Qt::PlainText); layout->addWidget(status);
        QTimer::singleShot(0, this, [this] { call(QStringLiteral("schema"), {}, [this](const QJsonObject& r) { build(r); }); });
    }
};

inline void ShowRandomizerDialog(QWidget* parent, const QString& user_directory,
                                 const std::function<void(const QString&)>& boot_game) {
    auto* main = qobject_cast<QMainWindow*>(parent);
    if (!main) return;
    if (auto* existing = parent->findChild<QDockWidget*>(QStringLiteral("DenimulatorPokemonRandomizer"))) { existing->show(); existing->raise(); return; }
    auto* panel = new NativeRandomizerDock(main, user_directory, boot_game);
    main->addDockWidget(Qt::RightDockWidgetArea, panel); panel->show();
}
} // namespace Denimulator3
