#include "../src/backend.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QScopeGuard>
#include <QTemporaryDir>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlPropertyMap>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QtTest>

class BackendTests : public QObject {
    Q_OBJECT
private slots:
    void profilesAndRenderer();
    void existingConfigIsBackedUp();
    void invalidProfilesArePreserved();
    void symbolicLinkIsNotOverwritten();
    void statusAndOriginalLayout();
    void changedLayoutIsNotRestored();
    void invalidSnapshotIsPreserved();
    void widgetsAndExamples();
    void previewUsesTemporaryConfig();
    void positionsAndGraphOptions();
    void themedLayoutFollowsChangesSafely();
    void concurrentProfileEdits();
    void controlsAndSceneSwitching();
    void textItemsBackupsAndDiagnosis();
    void commonAppearanceUpgradeAndStrip();
    void windowDrivesTheBackend();
};

// Loads the real window over a throwaway configuration and operates its controls.
void BackendTests::windowDrivesTheBackend() {
    QTemporaryDir tmp;
    // A stand-in renderer that takes its time, so the window closes while a preview is still being drawn.
    QFile script(tmp.path() + "/omarchy-glance");
    QVERIFY(script.open(QIODevice::WriteOnly));
    script.write("#!/bin/sh\nexec /usr/bin/sleep 30\n");
    script.close();
    QVERIFY(script.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
    const QByteArray oldPath = qgetenv("PATH");
    const auto restorePath = qScopeGuard([&] { qputenv("PATH", oldPath); });
    qputenv("PATH", tmp.path().toUtf8());
    Backend model(tmp.path() + "/config");
    QQmlPropertyMap desktop;
    desktop.insert("accent", "#FFD60A");
    QQuickStyle::setStyle("Material");
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("backend", &model);
    engine.rootContext()->setContextProperty("desktop", &desktop);
    engine.load(QUrl::fromLocalFile(TBAR_QML));
    QCOMPARE(engine.rootObjects().size(), 1);
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
    QVERIFY(window);
    const auto find = [&](const char *name) {
        QObject *object = window->findChild<QObject *>(name);
        if (!object) qWarning("missing object %s", name);
        return object;
    };
    for (const char *name : {"sceneList", "itemList", "previewBox", "addDialog", "addKind", "labelInput", "commandInput",
                             "keyRadius", "scopeOwn", "sceneName", "duplicateScene", "applyConfirm", "createProfile",
                             "profileName", "problemBanner", "tabs"})
        QVERIFY2(find(name), name);

    // At the smallest supported size the preview and the item list are both on screen.
    window->resize(900, 600);
    QCoreApplication::processEvents();
    auto *items = qobject_cast<QQuickItem *>(find("itemList"));
    auto *preview = qobject_cast<QQuickItem *>(find("previewBox"));
    const QPointF itemsBottom = items->mapToScene(QPointF(0, items->height()));
    QVERIFY2(items->height() >= 100, qPrintable(QString::number(items->height())));
    QVERIFY(itemsBottom.y() <= 600 && preview->mapToScene(QPointF(0, 0)).y() >= 0);
    QVERIFY(preview->width() > 800);
    QCOMPARE(find("sceneList")->property("count").toInt(), 1);

    // A new scene, then a button added through the dialog.
    find("profileName")->setProperty("text", "Okno");
    QVERIFY(QMetaObject::invokeMethod(find("createProfile"), "accept"));
    QCOMPARE(model.profiles(), QStringList({"Omarchy", "Okno"}));
    QCOMPARE(find("sceneList")->property("count").toInt(), 2);
    QCOMPARE(find("sceneName")->property("text").toString(), QString("Okno"));
    find("labelInput")->setProperty("text", "Prvni");
    find("commandInput")->setProperty("text", "true");
    QVERIFY(QMetaObject::invokeMethod(find("addDialog"), "accept"));
    find("labelInput")->setProperty("text", "Druhy");
    find("commandInput")->setProperty("text", "false");
    QVERIFY(QMetaObject::invokeMethod(find("addDialog"), "accept"));
    QCOMPARE(model.buttons().size(), 2);
    QCOMPARE(items->property("count").toInt(), 2);
    // A refused item changes nothing.
    find("labelInput")->setProperty("text", "");
    QVERIFY(QMetaObject::invokeMethod(find("addDialog"), "accept"));
    QCOMPARE(model.buttons().size(), 2);
    QVERIFY(QMetaObject::invokeMethod(find("addDialog"), "reject"));
    QVERIFY(model.moveButton(1, 0));
    QCOMPARE(items->property("count").toInt(), 2);
    QCOMPARE(model.buttons().first().toMap().value("label").toString(), QString("Druhy"));

    // The look is saved as it is edited: for every scene, or for this one with the box ticked.
    find("keyRadius")->setProperty("value", 12);
    QVERIFY(QMetaObject::invokeMethod(find("keyRadius"), "valueModified"));
    QCOMPARE(model.commonAppearance().value("keyRadius").toInt(), 12);
    QCOMPARE(model.exportProfile("Omarchy").value("keyRadius").toInt(), 12);
    find("scopeOwn")->setProperty("checked", true);
    find("keyRadius")->setProperty("value", 20);
    QVERIFY(QMetaObject::invokeMethod(find("keyRadius"), "valueModified"));
    QCOMPARE(model.commonAppearance().value("keyRadius").toInt(), 12);
    QCOMPARE(model.exportProfile("Okno").value("keyRadius").toInt(), 20);
    QCOMPARE(model.exportProfile("Omarchy").value("keyRadius").toInt(), 12);
    QVERIFY(model.ownLook());

    // Copy, rename by the name field, apply.
    QVERIFY(QMetaObject::invokeMethod(find("duplicateScene"), "clicked"));
    QCOMPARE(model.profiles(), QStringList({"Omarchy", "Okno", "Okno 2"}));
    find("sceneName")->setProperty("text", "Kopie");
    QVERIFY(QMetaObject::invokeMethod(find("sceneName"), "editingFinished"));
    QCOMPARE(model.profiles().last(), QString("Kopie"));
    QVERIFY(QMetaObject::invokeMethod(find("applyConfirm"), "accept"));
    QCOMPARE(model.appliedProfile(), QString("Kopie"));
    QVERIFY(QFile::exists(tmp.path() + "/config/omarchy-glance/touchbar.json"));
    for (const auto &check : model.diagnose())
        QVERIFY(check.toMap().value("id") != "layout" || check.toMap().value("status") == "ok");
    // "Restore original" brings back what was there before the first apply: here, nothing.
    QVERIFY2(find("restoreConfirm"), "restoreConfirm");
    QVERIFY(QMetaObject::invokeMethod(find("restoreConfirm"), "accept"));
    QVERIFY2(!QFile::exists(tmp.path() + "/config/omarchy-glance/touchbar.json"), qPrintable(model.message()));
    QCOMPARE(model.appliedProfile(), QString());
}

void BackendTests::commonAppearanceUpgradeAndStrip() {
    QTemporaryDir tmp;
    QDir().mkpath(tmp.path() + "/tbar");
    const QString path = tmp.path() + "/tbar/profiles.json";
    // A version 1 file: A and B share the rounding, B has its own theme, C has neither.
    const char *v1 = R"({"version":1,"selected":1,"profiles":[
        {"name":"A","theme":"#cba6f7","keyRadius":14,"idleDim":30,"buttons":[{"label":"a","command":"true"}]},
        {"name":"B","theme":"#202040","keyRadius":14,"idleDim":30,"buttons":[{"label":"b","command":"true","section":"right"}]},
        {"name":"C","keyRadius":14,"idleDim":30,"font":"Mono","buttons":[]}]})";
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(v1);
    file.close();
    QHash<QString, QJsonObject> before;
    {
        Backend loaded(tmp.path());
        QCOMPARE(loaded.profiles(), QStringList({"A", "B", "C"}));
        for (const QString &name : loaded.profiles()) before.insert(name, loaded.exportProfile(name));
        QCOMPARE(before["A"].value("colors").toObject().value("key").toString(), QString("#cba6f7"));
        QCOMPARE(before["C"].value("font").toString(), QString("Mono"));
        QVERIFY(!before["C"].contains("colors"));
        QCOMPARE(before["B"].value("keyRadius").toInt(), 14);
        // Only what every scene shares moved to the common appearance.
        QCOMPARE(loaded.commonAppearance(), QJsonObject({{"keyRadius", 14}, {"idleDim", 30}}));
        QVERIFY(loaded.profile("A").contains("theme") && !loaded.profile("A").contains("keyRadius"));
        QVERIFY(loaded.select(0));  // any save upgrades the file, after a backup of the old one
    }
    QCOMPARE(QDir(tmp.path() + "/tbar").entryList({"profiles.json.backup-*"}).size(), 1);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(QJsonDocument::fromJson(file.readAll()).object().value("version").toInt(), 2);
    file.close();
    Backend model(tmp.path());
    for (const QString &name : model.profiles()) QCOMPARE(model.exportProfile(name), before[name]);
    // A common change reaches every scene; a scene keeps what it set itself.
    QVERIFY(model.setKeys(20, 100, "", 0, 0, true));
    QVERIFY(model.setThemeStyle("#ffffff", true));
    QCOMPARE(model.exportProfile("C").value("keyRadius").toInt(), 20);
    QCOMPARE(model.exportProfile("C").value("colors").toObject().value("key").toString(), QString("#ffffff"));
    QCOMPARE(model.exportProfile("B").value("colors").toObject().value("key").toString(), QString("#202040"));
    // An empty value in a scene means "none here" over the common one.
    QVERIFY(model.selectProfile("B"));
    QVERIFY(model.setThemeStyle("", false));
    QVERIFY(!model.exportProfile("B").contains("colors"));
    QCOMPARE(model.profile("B").value("theme").toString(), QString(""));
    QVERIFY(model.clearOwnLook());
    QCOMPARE(model.exportProfile("B").value("colors").toObject().value("key").toString(), QString("#ffffff"));
    // The common strip follows every scene's right section unless the scene opts out.
    QVERIFY(model.addText("clock", "Cas", "", 5));
    QVERIFY(model.moveToStrip(model.buttons().size() - 1));
    QCOMPARE(model.stripItems().size(), 1);
    const auto right = [&](const QString &name) {
        return model.exportProfile(name).value("layers").toObject().value("default").toObject().value("right").toArray();
    };
    QCOMPARE(right("A").size(), 1);
    QCOMPARE(right("B").size(), 2);
    QCOMPARE(right("B").last().toObject().value("exec").toString(), QString("date +'%H:%M'"));
    QVERIFY(model.setStripEnabled(false));
    QCOMPARE(right("B").size(), 1);
    QCOMPARE(right("C").size(), 1);
    QVERIFY(model.removeFromStrip(0));
    QCOMPARE(right("C").size(), 0);
    const auto appearance = [](const char *json) {
        return Backend::validateAppearance(QJsonDocument::fromJson(json).object()).isEmpty();
    };
    const char *okLook = R"({"theme":"tinted","keyRadius":14,"strip":[{"label":"t","kind":"clock"}]})";
    QVERIFY(appearance(okLook));
    for (const char *bad : {R"({"name":"x"})", R"({"keyRadius":99})", R"({"strip":[{"label":"t","kind":"nope"}]})",
                            R"({"strip":[{"label":"1","kind":"clock"},{"label":"2","kind":"clock"},{"label":"3","kind":"clock"},{"label":"4","kind":"clock"},{"label":"5","kind":"clock"}]})"})
        QVERIFY2(!appearance(bad), bad);
    QVERIFY(model.setCommonAppearance(QJsonDocument::fromJson(okLook).object()));
    QCOMPARE(right("C").size(), 1);
}

void BackendTests::textItemsBackupsAndDiagnosis() {
    QTemporaryDir tmp;
    Backend model(tmp.path());
    QVERIFY(model.addText("clock", "Cas", "", 5));
    QVERIFY(model.addText("workspaces", "Plochy", "", 5));
    QVERIFY(model.addText("text", "Uptime", "uptime -p", 60));
    QVERIFY(!model.addText("text", "Empty", "  ", 5));
    QVERIFY(!model.addText("text", "Slow", "true", 4000));
    QVERIFY(!model.addText("ticker", "X", "true", 5));
    const auto left = model.rendererConfig().value("layers").toObject().value("default").toObject()
                          .value("left").toArray();
    const QJsonObject clock = left[6].toObject(), spaces = left[7].toObject(), text = left[8].toObject();
    QCOMPARE(clock.value("type").toString(), QString("command"));
    QCOMPARE(clock.value("exec").toString(), QString("date +'%H:%M'"));
    QVERIFY(spaces.value("exec").toString().startsWith("hyprctl workspaces -j"));
    QCOMPARE(text.value("exec").toString(), QString("uptime -p"));
    QCOMPARE(text.value("interval").toInt(), 60);
    const auto valid = [](const char *json) {
        return Backend::validateProfile(QJsonDocument::fromJson(json).object()).isEmpty();
    };
    const char *good = R"({"name":"x","buttons":[{"label":"t","kind":"text","command":"date","interval":900,"tap":"true"},{"label":"c","kind":"clock","format":"%H:%M:%S"}]})";
    QVERIFY(valid(good));
    for (const char *bad : {R"({"name":"x","buttons":[{"label":"c","kind":"clock","format":"%H'; rm -rf x"}]})",
                            R"({"name":"x","buttons":[{"label":"c","kind":"clock","command":"date"}]})",
                            R"({"name":"x","buttons":[{"label":"b","command":"true","tap":"true"}]})",
                            R"({"name":"x","buttons":[{"label":"w","kind":"widget","command":"cpu","interval":61}]})"})
        QVERIFY2(!valid(bad), bad);
    // Nothing applied yet: only the missing renderer may be reported, never the layout.
    for (const auto &check : model.diagnose())
        QVERIFY(check.toMap().value("id") != "layout" || check.toMap().value("status") == "ok");
    QVERIFY(model.apply());
    QFile renderer(tmp.path() + "/omarchy-glance/touchbar.json");
    QVERIFY(renderer.open(QIODevice::Append));
    renderer.write(" ");
    renderer.close();
    QVariantMap layout;
    for (const auto &check : model.diagnose())
        if (check.toMap().value("id") == "layout") layout = check.toMap();
    QCOMPARE(layout.value("status").toString(), QString("warn"));
    QCOMPARE(layout.value("fix").toString(), QString("tbar apply 'Omarchy' --json"));
    QVERIFY(model.problemFixable() || !model.rendererAvailable());
    QVERIFY(model.applyProfile("Omarchy"));
    for (const auto &check : model.diagnose())
        QVERIFY(check.toMap().value("id") != "layout" || check.toMap().value("status") == "ok");
    // Thirty saves with a backup leave only the newest twenty.
    const QByteArray before = [&] { QFile f(tmp.path() + "/tbar/profiles.json"); f.open(QIODevice::ReadOnly); return f.readAll(); }();
    for (int i = 0; i < 30; ++i) {
        Backend session(tmp.path());  // one session keeps one backup, so thirty sessions try to keep thirty
        QVERIFY(session.setThemeStyle(i % 2 ? "auto" : "tinted", true));
        QVERIFY(session.setThemeStyle("blue", true));
        QVERIFY(session.setThemeStyle(i % 2 ? "auto" : "tinted", true));
    }
    QCOMPARE(QDir(tmp.path() + "/tbar").entryList({"profiles.json.backup-*"}).size(), 20);
    Backend fresh(tmp.path());
    QCOMPARE(fresh.themeStyle(), QString("auto"));
    int profileBackups = 0;
    for (const auto &backup : model.backups()) profileBackups += backup.toMap().value("file") == "profiles";
    QCOMPARE(profileBackups, 20);
    // Restoring a backup brings back its exact scenes and keeps the current ones as a backup.
    QVERIFY(QFile::copy(tmp.path() + "/tbar/profiles.json", tmp.path() + "/tbar/profiles.json.backup-known"));
    QVERIFY(fresh.setThemeStyle("magenta", true));
    QVERIFY(!fresh.restoreBackup("../profiles.json"));
    QVERIFY(!fresh.restoreBackup("missing"));
    QVERIFY(fresh.restoreBackup("known"));
    QCOMPARE(fresh.themeStyle(), QString("auto"));
    // Scenes can be renamed, copied and reordered; keys that point at a scene follow its new name.
    QVERIFY(fresh.addProfile("Target"));
    QVERIFY(fresh.selectProfile("Omarchy"));
    QVERIFY(fresh.addSceneButton("Go", "Target"));
    QVERIFY(fresh.setApps("firefox"));
    QVERIFY(fresh.duplicateProfile());
    QCOMPARE(fresh.profiles(), QStringList({"Omarchy", "Omarchy 2", "Target"}));
    QVERIFY(fresh.apps().isEmpty());
    QVERIFY(fresh.selectProfile("Target"));
    QVERIFY(fresh.applyProfile("Target"));
    QVERIFY(!fresh.renameProfile("Omarchy"));
    QVERIFY(fresh.renameProfile("Cil"));
    QCOMPARE(fresh.appliedProfile(), QString("Cil"));
    QCOMPARE(fresh.profile("Omarchy").value("buttons").toArray().last().toObject().value("command").toString(), QString("Cil"));
    QVERIFY(fresh.moveProfile(2, 0));
    QCOMPARE(fresh.profiles(), QStringList({"Cil", "Omarchy", "Omarchy 2"}));
    QCOMPARE(fresh.selected(), 0);
    QCOMPARE(fresh.scenes().first().toMap().value("applied").toBool(), true);
    QCOMPARE(fresh.scenes()[1].toMap().value("apps").toBool(), true);
    Q_UNUSED(before);
}

void BackendTests::controlsAndSceneSwitching() {
    QTemporaryDir tmp;
    const QString renderer = tmp.path() + "/omarchy-glance/touchbar.json";
    const auto backups = [&] {
        return QDir(tmp.path() + "/omarchy-glance").entryList({"touchbar.json.backup-*"}).size();
    };
    {
        Backend model(tmp.path());
        QVERIFY(model.addControl("volume"));
        QVERIFY(model.addControl("brightness"));
        QVERIFY(model.addControl("media"));
        QVERIFY(!model.addControl("slider"));
        QVERIFY(model.addSceneButton("Next", ""));
        QVERIFY(!model.addSceneButton("Web", "Missing"));
        QVERIFY(model.addProfile("Web"));
        QVERIFY(model.setApps("Firefox, code"));
        QCOMPARE(model.apps(), QString("Firefox, code"));
        QVERIFY(!model.setApps("bad class!"));
        QVERIFY(model.addSceneButton("Back", "Omarchy"));
        const auto web = model.rendererConfig().value("layers").toObject().value("default").toObject()
                             .value("left").toArray();
        QVERIFY(web.last().toObject().value("exec").toString().contains(" scene "));
        // Nothing may be switched before the user applied a layout once.
        QVERIFY(!model.switchProfile("Omarchy", true));
        QVERIFY(!QFile::exists(renderer));
        QVERIFY(model.applyProfile("Omarchy"));
        QCOMPARE(model.appliedProfile(), QString("Omarchy"));
        QCOMPARE(model.nextProfile(), QString("Web"));
    }
    QFile file(renderer);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto left = QJsonDocument::fromJson(file.readAll()).object().value("layers").toObject()
                          .value("default").toObject().value("left").toArray();
    file.close();
    QStringList ids;
    for (const auto &item : left) ids.append(item.toObject().value("id").toString());
    QVERIFY(ids.contains("glance.mute") && ids.contains("glance.volume-up") && ids.contains("glance.media"));
    QCOMPARE(left.size(), 13);  // Esc, 5 buttons, volume x3, brightness x2, media, Next
    QVERIFY(left[9].toObject().value("exec").toString().startsWith("omarchy-brightness-display"));
    QVERIFY(left[9].toObject().value("repeat").toBool());
    QVERIFY(left.last().toObject().value("exec").toString().endsWith(" scene-next"));
    QCOMPARE(backups(), 0);
    {
        Backend model(tmp.path());
        QCOMPARE(model.targetForApp("FIREFOX"), QString("Web"));
        QCOMPARE(model.targetForApp("kitty"), QString());
        QVERIFY(model.switchProfile("Web", false));
        QCOMPARE(model.appliedProfile(), QString("Web"));
        QCOMPARE(model.manualProfile(), QString("Omarchy"));
        QCOMPARE(model.targetForApp("firefox"), QString());
        QCOMPARE(model.targetForApp("kitty"), QString("Omarchy"));
        QCOMPARE(model.targetForApp(""), QString("Omarchy"));
        QCOMPARE(model.nextProfile(), QString("Omarchy"));
        QCOMPARE(backups(), 0);
        // A layout changed outside tbar is never replaced by a switch.
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write("external change");
        file.close();
        QVERIFY(!model.switchProfile("Omarchy", true));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(), QByteArray("external change"));
        file.close();
        QCOMPARE(model.appliedProfile(), QString("Web"));
    }
    for (const char *bad : {R"({"name":"x","buttons":[{"label":"x","kind":"control","command":"slider"}]})",
                            R"({"name":"x","buttons":[{"label":"x","kind":"scene","command":""}]})",
                            R"({"name":"x","buttons":[{"label":"x","kind":"scene-next","command":"y"}]})",
                            R"({"name":"x","apps":["a b"],"buttons":[]})",
                            R"({"name":"x","theme":"rainbow","buttons":[]})",
                            R"({"name":"x","theme":"#12","buttons":[]})",
                            R"({"name":"x","idleDim":1.5,"buttons":[]})",
                            R"({"name":"x","screensaver":5000,"buttons":[]})",
                            R"({"name":"x","backgroundImage":"bg.png","buttons":[]})",
                            R"({"name":"x","screensaverImage":"/tmp/logo.jpg","buttons":[]})",
                            R"({"name":"x","escLabel":"a\nb","buttons":[]})",
                            R"({"name":"x","buttons":[{"label":"x","kind":"widget","command":"cpu","icon":"K"}]})",
                            R"({"name":"x","apps":"firefox","buttons":[]})"})
        QVERIFY2(!Backend::validateProfile(QJsonDocument::fromJson(bad).object()).isEmpty(), bad);
    QVERIFY(Backend::validateProfile(QJsonDocument::fromJson(
        R"({"name":"x","apps":["firefox"],"buttons":[{"label":"Vol","kind":"control","command":"volume"},
            {"label":"N","kind":"scene-next"},{"label":"W","kind":"scene","command":"Web"}]})").object()).isEmpty());
}

void BackendTests::concurrentProfileEdits() {
    QTemporaryDir tmp;
    Backend first(tmp.path()), second(tmp.path());
    QVERIFY(first.addProfile("One"));
    QVERIFY(!second.addProfile("Two"));
    QVERIFY(second.message().contains("changed"));
    Backend third(tmp.path()), fourth(tmp.path());
    QVERIFY(third.addProfile("Three"));
    QVERIFY(!fourth.addProfile("Four"));
    QVERIFY(!fourth.apply());
    QVERIFY(!QFile::exists(tmp.path() + "/omarchy-glance/touchbar.json"));
    Backend reload(tmp.path());
    QCOMPARE(reload.profiles(), QStringList({"Omarchy", "One", "Three"}));
}

void BackendTests::profilesAndRenderer() {
    QTemporaryDir tmp;
    Backend model(tmp.path());
    QCOMPARE(model.profiles().size(), 1);
    QVERIFY(model.addProfile("Work"));
    QVERIFY(!model.addProfile("Work"));
    QVERIFY(model.addButton("Theme", "omarchy menu toggle appearance.theme"));
    QVERIFY(model.addButton("Keys", "omarchy menu keybindings"));
    QVERIFY(model.moveButton(1, 0));
    QCOMPARE(model.buttons().first().toMap().value("label").toString(), QString("Keys"));
    QVERIFY(model.apply());
    QFile file(tmp.path() + "/omarchy-glance/touchbar.json");
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto layers = QJsonDocument::fromJson(file.readAll()).object().value("layers").toObject();
    const auto buttons = layers.value("default").toObject().value("left").toArray();
    QCOMPARE(buttons.size(), 3);
    QCOMPARE(buttons.first().toObject().value("id").toString(), QString("glance.esc"));
    QVERIFY(buttons[1].toObject().value("exec").toString().contains(
        QString::fromLatin1(QByteArray("omarchy menu keybindings").toBase64())));
    QCOMPARE(layers.value("fn").toObject().value("left").toArray().size(), 13);
    Backend reload(tmp.path());
    QCOMPARE(reload.profiles().last(), QString("Work"));
    QCOMPARE(reload.buttons().size(), 2);
}

void BackendTests::existingConfigIsBackedUp() {
    QTemporaryDir tmp;
    QDir().mkpath(tmp.path() + "/omarchy-glance");
    QFile file(tmp.path() + "/omarchy-glance/touchbar.json");
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("original");
    file.close();
    Backend model(tmp.path());
    QVERIFY(model.apply());
    const auto backups = QDir(tmp.path() + "/omarchy-glance").entryList({"touchbar.json.backup-*"});
    QCOMPARE(backups.size(), 1);
    QFile backup(tmp.path() + "/omarchy-glance/" + backups.first());
    QVERIFY(backup.open(QIODevice::ReadOnly));
    QCOMPARE(backup.readAll(), QByteArray("original"));
}

void BackendTests::invalidProfilesArePreserved() {
    QTemporaryDir tmp;
    QDir().mkpath(tmp.path() + "/tbar");
    QFile file(tmp.path() + "/tbar/profiles.json");
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("invalid");
    file.close();
    Backend model(tmp.path());
    QVERIFY(!model.addProfile("Test"));
    QVERIFY(!model.apply());
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("invalid"));
}

void BackendTests::symbolicLinkIsNotOverwritten() {
    QTemporaryDir tmp;
    QDir().mkpath(tmp.path() + "/omarchy-glance");
    QFile original(tmp.path() + "/original");
    QVERIFY(original.open(QIODevice::WriteOnly));
    original.write("keep");
    original.close();
    QVERIFY(QFile::link(original.fileName(), tmp.path() + "/omarchy-glance/touchbar.json"));
    Backend model(tmp.path());
    QVERIFY(!model.apply());
    QVERIFY(original.open(QIODevice::ReadOnly));
    QCOMPARE(original.readAll(), QByteArray("keep"));
}

void BackendTests::statusAndOriginalLayout() {
    QTemporaryDir tmp;
    Backend model(tmp.path());
    QVERIFY(model.addStatus("internet", "Net", ""));
    QVERIFY(model.addStatus("temperature", "CPU", ""));
    QVERIFY(model.addStatus("process", "Browser", "firefox"));
    QVERIFY(!model.addStatus("process", "Oops", "firefox;id"));
    const auto items = model.rendererConfig().value("layers").toObject()
                           .value("default").toObject().value("left").toArray();
    const auto last = items.last().toObject();
    QCOMPARE(last.value("type").toString(), QString("command"));
    QCOMPARE(last.value("interval").toInt(), 5);
    QVERIFY(last.value("exec").toString().contains(" status process "));
    QVERIFY(model.apply());
    QVERIFY(model.restoreOriginal());
    QVERIFY(!QFile::exists(tmp.path() + "/omarchy-glance/touchbar.json"));
}

void BackendTests::changedLayoutIsNotRestored() {
    QTemporaryDir tmp;
    QDir().mkpath(tmp.path() + "/omarchy-glance");
    const QString path = tmp.path() + "/omarchy-glance/touchbar.json";
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("original");
    file.close();
    Backend model(tmp.path());
    QVERIFY(model.apply());
    QVERIFY(model.restoreOriginal());
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("original"));
    file.close();
    QVERIFY(model.apply());
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write("external change");
    file.close();
    QVERIFY(!model.restoreOriginal());
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(file.readAll(), QByteArray("external change"));
}

void BackendTests::invalidSnapshotIsPreserved() {
    QTemporaryDir tmp;
    QDir().mkpath(tmp.path() + "/omarchy-glance");
    QFile file(tmp.path() + "/omarchy-glance/touchbar.json");
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("original");
    file.close();
    Backend model(tmp.path());
    QVERIFY(model.apply());
    QFile snapshot(tmp.path() + "/tbar/original-renderer.json");
    QVERIFY(snapshot.open(QIODevice::ReadOnly));
    const auto valid = QJsonDocument::fromJson(snapshot.readAll()).object();
    snapshot.close();
    for (const auto &bad : {QJsonValue(QJsonValue::Undefined), QJsonValue("!!!")}) {
        auto modified = valid;
        if (bad.isUndefined()) modified.remove("data");
        else modified.insert("data", bad);
        QVERIFY(snapshot.open(QIODevice::WriteOnly | QIODevice::Truncate));
        snapshot.write(QJsonDocument(modified).toJson());
        snapshot.close();
        QVERIFY(!model.restoreOriginal());
        QVERIFY(!model.apply());
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(file.readAll() != QByteArray("original"));
        file.close();
    }
}

void BackendTests::widgetsAndExamples() {
    QTemporaryDir tmp;
    Backend model(tmp.path());
    QVERIFY(model.addProfile("Work"));
    QVERIFY(model.addButton("Mine", "true"));
    QVERIFY(model.addWidget("cpu"));
    QVERIFY(!model.addWidget("invalid"));
    QVERIFY(model.addExamples());
    QCOMPARE(model.selected(), 1);
    QCOMPARE(model.profiles(), QStringList({"Omarchy", "Work", "Monitor", "IT Demo"}));
    QCOMPARE(model.buttons().first().toMap().value("label").toString(), QString("Mine"));
    const auto layout = model.rendererConfig().value("layers").toObject()
                            .value("default").toObject().value("left").toArray();
    QCOMPARE(layout.last().toObject().value("id").toString(), QString("glance.cpu"));
    QVERIFY(!model.addExamples());
    Backend reload(tmp.path());
    QCOMPARE(reload.profiles(), model.profiles());
    QVERIFY(reload.select(3));
    const auto demo = reload.rendererConfig().value("layers").toObject()
                          .value("default").toObject().value("left").toArray();
    QCOMPARE(demo.size(), 8);
    QCOMPARE(demo[4].toObject().value("id").toString(), QString("glance.cpu"));
    QCOMPARE(demo[5].toObject().value("id").toString(), QString("glance.memory"));
}

void BackendTests::previewUsesTemporaryConfig() {
    QTemporaryDir tmp;
    const QString renderer = tmp.path() + "/omarchy-glance";
    QFile script(renderer);
    QVERIFY(script.open(QIODevice::WriteOnly));
    script.write("#!/bin/sh\n/bin/cp \"$XDG_CONFIG_HOME/omarchy-glance/touchbar.json\" \"$2.capture\"\n"
                 "printf '%s' \"$3\" > \"$2.layer\"\nprintf 'image' > \"$2\"\n");
    script.close();
    QVERIFY(script.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
    const QByteArray oldPath = qgetenv("PATH");
    const auto restorePath = qScopeGuard([&] { qputenv("PATH", oldPath); });
    qputenv("PATH", tmp.path().toUtf8());
    Backend model(tmp.path() + "/user-config");
    model.startPreview();
    QTRY_VERIFY_WITH_TIMEOUT(!model.preview().isEmpty(), 5000);
    const QString image = model.preview().toLocalFile();
    QVERIFY(image.startsWith(QDir::tempPath()));
    QVERIFY(!QFile::exists(tmp.path() + "/user-config/omarchy-glance/touchbar.json"));
    const auto readFile = [](const QString &path) {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    };
    QVERIFY(model.addWidget("cpu"));
    QTRY_VERIFY_WITH_TIMEOUT(readFile(image + ".capture").contains("glance.cpu"), 5000);
    model.setPreviewFn(true);
    QTRY_COMPARE_WITH_TIMEOUT(readFile(image + ".layer"), QByteArray("fn"), 5000);
}

void BackendTests::positionsAndGraphOptions() {
    QTemporaryDir tmp;
    Backend model(tmp.path());
    QVERIFY(model.addProfile("Layout"));
    QVERIFY(model.addButton("Keys", "true"));
    QVERIFY(model.addWidget("cpu"));
    QVERIFY(model.addSpacer());
    QVERIFY(model.editItem(0, "center", 200, "dots", 1, false));
    QVERIFY(model.editItem(1, "right", 130, "bars", 3, true));
    QVERIFY(model.editItem(2, "left", 60, "dots", 1, false));
    QVERIFY(!model.editItem(0, "invalid", 100, "dots", 1, false));
    const auto layers = model.rendererConfig().value("layers").toObject();
    const auto main = layers.value("default").toObject();
    QCOMPARE(main.value("left").toArray().size(), 2);
    QCOMPARE(main.value("left").toArray()[1].toObject().value("size").toInt(), 60);
    QCOMPARE(main.value("center").toArray()[0].toObject().value("width").toInt(), 200);
    const auto graph = main.value("right").toArray()[0].toObject();
    QCOMPARE(graph.value("id").toString(), QString("glance.cpu"));
    QCOMPARE(graph.value("graphWidth").toInt(), 130);
    QCOMPARE(graph.value("style").toString(), QString("bars"));
    QCOMPARE(graph.value("interval").toInt(), 3);
    QVERIFY(graph.value("temperature").toBool());
    QCOMPARE(layers.value("fn").toObject().value("left").toArray()[0].toObject().value("id").toString(),
             QString("glance.esc"));
    Backend reload(tmp.path());
    QCOMPARE(reload.rendererConfig(), model.rendererConfig());
}

void BackendTests::themedLayoutFollowsChangesSafely() {
    QTemporaryDir tmp;
    const QByteArray oldState = qgetenv("XDG_STATE_HOME");
    const bool hadState = qEnvironmentVariableIsSet("XDG_STATE_HOME");
    const auto restoreState = qScopeGuard([&] {
        if (hadState) qputenv("XDG_STATE_HOME", oldState);
        else qunsetenv("XDG_STATE_HOME");
    });
    qputenv("XDG_STATE_HOME", tmp.path().toUtf8());
    QVERIFY(QDir().mkpath(tmp.path() + "/omarchy/current/theme"));
    QFile theme(tmp.path() + "/omarchy/current/theme/colors.toml");
    QVERIFY(theme.open(QIODevice::WriteOnly));
    theme.write("accent = \"#123456\"\nlighter_background = \"#202020\"\nforeground = \"#eeeeee\"\n"
                "magenta = \"#f5c2e7\"\ndarker_background = \"#101019\"\nbackground = \"#1e1e2e\"\n"
                "selection = \"#45475a\"\n");
    theme.close();
    Backend model(tmp.path() + "/config");
    QVERIFY(!model.setThemeStyle("rainbow", false));
    QVERIFY(model.addProfile("Second"));
    QVERIFY(model.setThemeStyle("magenta", true));
    auto colors = model.exportProfile("Omarchy").value("colors").toObject();
    QCOMPARE(colors.value("key").toString(), QString("#f5c2e7"));
    QCOMPARE(colors.value("text").toString(), QString("#101019"));
    QCOMPARE(colors.value("background").toString(), QString("#101019"));
    QVERIFY(model.setThemeStyle("tinted", false));
    colors = model.rendererConfig().value("colors").toObject();
    QCOMPARE(colors.value("background").toString(), QString("#1e1e2e"));
    QCOMPARE(colors.value("key").toString(), QString("#45475a"));
    QVERIFY(model.setThemeStyle("", true));
    QVERIFY(!model.exportProfile("Omarchy").contains("colors"));
    QVERIFY(!model.setThemeStyle("#12345", false));
    QVERIFY(model.setThemeStyle("#CBA6F7", false));
    colors = model.rendererConfig().value("colors").toObject();
    QCOMPARE(colors.value("key").toString(), QString("#cba6f7"));
    QCOMPARE(colors.value("text").toString(), QString("#000000"));
    QVERIFY(model.setThemeStyle("#202040", false));
    QCOMPARE(model.rendererConfig().value("colors").toObject().value("text").toString(), QString("#ffffff"));
    QVERIFY(model.syncTheme());
    QVERIFY(model.setLook("  ", "", "Some Font", 120));
    QVERIFY(!model.setLook("this label is far too long", "", "", 0));
    QVERIFY(!model.setLook("", "", "", 4000));
    auto look = model.rendererConfig();
    QCOMPARE(look.value("font").toString(), QString("Some Font"));
    QCOMPARE(look.value("idleDimSeconds").toInt(), 120);
    auto escKey = look.value("layers").toObject().value("default").toObject().value("left").toArray()[0].toObject();
    QCOMPARE(escKey.value("id").toString(), QString("glance.esc"));
    QVERIFY(model.setLook("zpet", "", "", 0));
    look = model.rendererConfig();
    QVERIFY(!look.contains("font") && !look.contains("idleDimSeconds"));
    escKey = look.value("layers").toObject().value("fn").toObject().value("left").toArray()[0].toObject();
    QCOMPARE(escKey.value("key").toString(), QString("esc"));
    QCOMPARE(escKey.value("label").toString(), QString("zpet"));
    QVERIFY(model.setLook("zpet", "X", "", 0));
    escKey = model.rendererConfig().value("layers").toObject().value("default").toObject()
                 .value("left").toArray()[0].toObject();
    QCOMPARE(escKey.value("icon").toString(), QString("X"));
    QVERIFY(!escKey.contains("label"));
    QVERIFY(model.setLook("", "", "", 0));
    QVERIFY(model.setThemeStyle("magenta", false));
    QVERIFY(!model.setSaver(120, "Not A Style", "", "", "", false));
    QVERIFY(model.setSaver(120, "plasma", "", "", "", false));
    QVERIFY(model.ownLook());
    // The scene's own screensaver wins over the common one until it is given up.
    QVERIFY(model.setSaver(60, "waves", "", "", "", true));
    QCOMPARE(model.rendererConfig().value("screensaverStyle").toString(), QString("plasma"));
    QCOMPARE(model.exportProfile("Omarchy").value("screensaverStyle").toString(), QString("waves"));
    QVERIFY(model.setSaver(60, "waves", "", "", "", false));
    QVERIFY(!model.setSaver(120, "image", "", "relative.png", "", false));
    QVERIFY(!model.setSaver(120, "matrix", "", "", "/nonexistent/background.png", false));
    QVERIFY(model.setSaver(120, "text", "Ahoj", "", "", true));
    auto saver = model.rendererConfig();
    QCOMPARE(saver.value("screensaverSeconds").toInt(), 120);
    QCOMPARE(saver.value("screensaverStyle").toString(), QString("text"));
    QCOMPARE(saver.value("screensaverText").toString(), QString("Ahoj"));
    QCOMPARE(saver.value("screensaverColor").toString(), QString("#f5c2e7"));
    QVERIFY(model.exportProfile("Second").contains("screensaverSeconds"));
    QVERIFY(model.setSaver(0, "matrix", "", "", "", true));
    QVERIFY(!model.rendererConfig().contains("screensaverSeconds"));
    QVERIFY(!model.setKeys(40, 100, "", 0, 0, false));
    QVERIFY(!model.setKeys(10, 5, "", 0, 0, false));
    QVERIFY(!model.setKeys(10, 100, "", 4, 0, false));
    QVERIFY(model.setKeys(14, 75, "waves", 1, 3, true));
    auto rounded = model.rendererConfig();
    QCOMPARE(rounded.value("keyRadius").toInt(), 14);
    QCOMPARE(rounded.value("keyOpacity").toDouble(), 0.75);
    QCOMPARE(rounded.value("backgroundStyle").toString(), QString("waves"));
    QCOMPARE(rounded.value("screensaverColor").toString(), QString("#f5c2e7"));
    QCOMPARE(rounded.value("keyBorder").toInt(), 1);
    QCOMPARE(rounded.value("keyShadow").toInt(), 3);
    QVERIFY(model.setKeys(0, 100, "", 0, 0, true));
    QVERIFY(!model.rendererConfig().contains("keyRadius") && !model.rendererConfig().contains("backgroundStyle"));
    QVERIFY(model.setThemeStyle("", false));
    QVERIFY(model.addButton("Keys", "true"));
    const int last = model.buttons().size() - 1;
    QVERIFY(model.setItemIcon(last, "K"));
    QVERIFY(!model.setItemIcon(last, "too long"));
    auto keys = model.rendererConfig().value("layers").toObject().value("default").toObject()
                    .value("left").toArray().last().toObject();
    QCOMPARE(keys.value("icon").toString(), QString("K"));
    QVERIFY(!keys.contains("label"));
    QVERIFY(model.addWidget("cpu"));
    QVERIFY(!model.setItemIcon(last + 1, "K"));
    QVERIFY(model.removeButton(last + 1));
    QVERIFY(model.removeButton(last));
    QVERIFY(model.setThemeStyle("", true));
    QVERIFY(model.setThemeAuto(true));
    QVERIFY(model.apply());
    const QString path = tmp.path() + "/config/omarchy-glance/touchbar.json";
    QFile config(path);
    QVERIFY(theme.open(QIODevice::WriteOnly | QIODevice::Truncate));
    theme.write("accent = \"#abcdef\"\nlighter_background = \"#303030\"\nforeground = \"#ffffff\"\n");
    theme.close();
    QVERIFY(model.syncTheme());
    QVERIFY(config.open(QIODevice::ReadOnly));
    const auto changed = QJsonDocument::fromJson(config.readAll()).object();
    config.close();
    QCOMPARE(changed.value("colors").toObject().value("keyPressed").toString(), QString("#abcdef"));
    QVERIFY(model.restoreOriginal());
    QVERIFY(!QFile::exists(path));
    QVERIFY(model.apply());
    QVERIFY(config.open(QIODevice::Append));
    config.write(" ");
    config.close();
    QVERIFY(!model.syncTheme());
    QVERIFY(!model.restoreOriginal());
    QVERIFY(config.open(QIODevice::ReadOnly));
    QVERIFY(config.readAll().endsWith(" "));
}

QTEST_MAIN(BackendTests)
#include "tbar_tests.moc"
