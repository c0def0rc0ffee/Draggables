/**
 * <summary>
 * Entry point of Draggables. Builds the box list for the primary screen,
 * hands it to QML as a model, and maps the layer surface from Main.qml.
 * </summary>
 * <remarks>
 * Milestone 1 of PLAN.md. Boxes live in the settings file (BoxSettings)
 * and are shown on the surface; --demo-boxes instead uses a settings file
 * and folders under the system temp directory, with a few files in them, so
 * a demo never touches the user's own settings or home. One instance runs
 * at a time: a lock file in the runtime directory guards it and a local
 * socket beside it carries --toggle, --quit, --settings, --show and a plain start's "activate"
 * from a second start to the first, which then exits at once; activate
 * shows the boxes if hidden and opens the desktop menu, so the launcher
 * entry is a way in even with no box to right click. A fresh start with no
 * boxes opens that menu too. A stale lock from a crashed instance is
 * detected by the lock file's own liveness check and replaced. Start with
 * the session is an autostart entry written under the user's config, only
 * when the real settings file is in use, with Hidden=true written into it
 * rather than the file removed when the option is turned off, because
 * nothing here deletes. The demo uses its own lock and socket names so a
 * demo and a real instance never fight. Icons come from the installed icon theme through the
 * "theme" image provider below, because a plain QML Image cannot ask QIcon
 * for one itself.
 * The testing options from PLAN.md section 7 are here from the start:
 * --demo-boxes loads the fixed layout, --quit-after stops the program after
 * a number of seconds, and --report prints one line of counters when it
 * quits, so idle CPU and the input region cost can be measured by a script
 * rather than claimed. The report prints no paths.
 * Hiding (PLAN.md section 13, phase 14): the settings file's hidden flag is
 * the one switch. PlasmaDesktop makes Plasma's icons and the chosen panels
 * follow it, puts them back on quit while keeping the flag so the next start
 * hides again, puts back at start anything a crash left hidden, and tries a
 * failed start twice more in case plasmashell was not yet on the bus.
 * --show sets the flag false. A demo run talks to the same Plasma as the
 * real one, with its own state file; both options are off by default.
 * The tray entry (phase 15) is a second way in beside the launcher entry and
 * the way back when everything is hidden; a demo run has its own, named so.
 * A double click on it hides or shows everything (PLAN.md section 14.2a).
 * Updates (PLAN.md section 17): a run on the real settings file makes the
 * updater (Updater.h), which looks on GitHub once a day, is handed to QML as
 * "updater" and holds back any quit while an install is under way. A demo
 * run, or one pointed at another settings file, has none and QML sees null.
 * --wait-for-lock makes a newly installed copy, started by the updater, wait
 * up to fifteen seconds for the old one to quit instead of handing it a
 * command and leaving. Two environment variables, DRAGGABLES_UPDATE_FEED and
 * DRAGGABLES_UPDATE_TRUST, are read by the updater and point it at a test
 * server on this machine.
 * </remarks>
 */
#include "BoxList.h"
#include "BoxSettings.h"
#include "FileOps.h"
#include "FolderModel.h"
#include "IconGrid.h"
#include "InputMask.h"
#include "PlasmaDesktop.h"
#include "TrayEntry.h"
#include "TrayMenu.h"
#include "Updater.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QLocalServer>
#include <QLocalSocket>
#include <QLockFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickImageProvider>
#include <QScreen>
#include <QStandardPaths>
#include <QThread>
#include <QTimer>

#include <memory>

/**
 * <summary>Carries commands that arrived over the socket, or arose at start, to QML.</summary>
 * <remarks>Exposed as the context property "commands". The menu opens at the screen centre, and a new box from the tray goes near it, because a layer surface has no pointer position to offer and the tray has no point on the surface.</remarks>
 */
class Commands : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;
Q_SIGNALS:
    /** <summary>Show the boxes if hidden and open the desktop menu.</summary> */
    void activateRequested();
    /** <summary>Open the settings window on its Appearance section, the look every box has by default.</summary> */
    void settingsRequested();
    /** <summary>Open the settings window on its About section, where a newer version is offered.</summary> */
    void aboutRequested();
    /** <summary>Make a new box at the screen centre, from the tray menu, which has no point on the surface to offer.</summary> */
    void newBoxRequested();
};

/**
 * <summary>Where the lock file and the command socket live: the session's runtime directory, or the temp directory without one.</summary>
 */
static QString runtimeDir()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    return dir.isEmpty() ? QDir::tempPath() : dir;
}

/**
 * <summary>Sends one command to the running instance over its local socket.</summary>
 * <param name="socketPath">Absolute path of the socket.</param>
 * <param name="command">"toggle", "quit", "activate", "settings" or "show".</param>
 * <returns>True when the command was written; the instance's acknowledgement is not waited for beyond a second.</returns>
 * <remarks>
 * Connecting is retried for about two seconds, because a second start at
 * login can arrive in the gap between the first instance taking the lock and
 * opening its socket. Blocks the caller for up to about three seconds in
 * the worst case; the caller is about to exit anyway.
 * </remarks>
 */
static bool sendCommand(const QString &socketPath, const QByteArray &command)
{
    QLocalSocket socket;
    for (int attempt = 0; attempt < 20; ++attempt) {
        socket.connectToServer(socketPath);
        if (socket.waitForConnected(200)) {
            break;
        }
        QThread::msleep(100);
    }
    if (socket.state() != QLocalSocket::ConnectedState) {
        return false;
    }
    socket.write(command + '\n');
    // flush may send everything at once, after which waiting for bytes to
    // be written reports false with nothing left; either way counts.
    socket.flush();
    const bool written = socket.bytesToWrite() == 0 || socket.waitForBytesWritten(1000);
    socket.waitForDisconnected(1000);
    return written;
}

/**
 * <summary>A path quoted for the Exec line of a desktop entry.</summary>
 * <param name="path">Absolute path of the program.</param>
 * <returns>The path in double quotes with backslashes and quotes escaped and each percent doubled, as the specification requires.</returns>
 */
static QString execQuoted(const QString &path)
{
    QString p = path;
    p.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    p.replace(QLatin1Char('"'), QStringLiteral("\\\""));
    p.replace(QLatin1Char('%'), QStringLiteral("%%"));
    return QLatin1Char('"') + p + QLatin1Char('"');
}

/**
 * <summary>Writes the autostart entry under the user's config, on or off.</summary>
 * <param name="on">True to start with the session.</param>
 * <remarks>
 * Off writes the same entry with Hidden=true, which the session ignores,
 * rather than removing the file. Exec is this binary's own path, so a build
 * run from the cache directory starts that build; the packaged install
 * replaces it with the installed path on its first run.
 * </remarks>
 */
static void writeAutostartEntry(bool on)
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/autostart");
    if (!QDir().mkpath(dir)) {
        return;
    }
    QByteArray wanted = "[Desktop Entry]\nType=Application\nName=Draggables\nExec=";
    wanted += execQuoted(QCoreApplication::applicationFilePath()).toUtf8();
    wanted += "\nX-KDE-autostart-phase=2\n";
    if (!on) {
        wanted += "Hidden=true\n";
    }
    QFile file(dir + QStringLiteral("/draggables.desktop"));
    if (file.open(QIODevice::ReadOnly)) {
        const bool same = file.readAll() == wanted;
        file.close();
        if (same) {
            return;
        }
    }
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return;
    }
    file.write(wanted);
}

/**
 * <summary>Serves icon theme icons to QML as image://theme/ followed by the icon's theme name.</summary>
 * <remarks>
 * Looks the name up with QIcon::fromTheme and falls back to the theme's
 * "unknown" icon, so a type the theme lacks still draws something rather
 * than a blank cell. The pixmap is rendered at the requested size, which
 * FileIcon.qml sets to the icon size, so no scaling happens in QML. On
 * Plasma the platform theme names the icon theme; elsewhere "breeze" is
 * assumed as a last resort.
 * </remarks>
 */
class ThemeIconProvider : public QQuickImageProvider
{
public:
    ThemeIconProvider()
        : QQuickImageProvider(QQuickImageProvider::Pixmap)
    {
        if (QIcon::themeName().isEmpty()) {
            QIcon::setThemeName(QStringLiteral("breeze"));
        }
    }

    /**
     * <summary>Renders one theme icon.</summary>
     * <param name="id">Icon theme name, the part after image://theme/.</param>
     * <param name="size">Receives the size rendered.</param>
     * <param name="requestedSize">Size asked for by the Image; the default icon size if not given.</param>
     * <returns>The icon's pixmap at that size, or the "unknown" icon's.</returns>
     */
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        const QSize wanted = requestedSize.isValid() ? requestedSize : QSize(IconGrid::defaultIconSize, IconGrid::defaultIconSize);
        const QIcon icon = QIcon::fromTheme(id, QIcon::fromTheme(QStringLiteral("unknown")));
        const QPixmap pixmap = icon.pixmap(wanted);
        if (size) {
            *size = pixmap.size();
        }
        return pixmap;
    }
};

/**
 * <summary>Writes a small file if it does not exist yet.</summary>
 * <param name="path">Where to write it.</param>
 * <param name="text">What to put in it, so the MIME type is right for the suffix.</param>
 */
static void writeDemoFile(const QString &path, const QByteArray &text)
{
    if (QFile::exists(path)) {
        return;
    }
    QFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(text);
    }
}

/**
 * <summary>Adds the fixed demo layout: three boxes, one with a folder that does not exist.</summary>
 * <param name="model">The model to add them to, when the demo settings file does not exist yet.</param>
 * <remarks>
 * The folders are made under the system temp directory in draggables-demo/
 * and filled with a handful of files of different types, a hidden file that
 * must not show, and a subfolder that must sort first. They are left behind
 * on quit; a temp directory is where such things belong. The third box
 * points at a folder that is never created, to show the missing state.
 * </remarks>
 */
static void addDemoBoxes(BoxListModel &model)
{
    const QString base = QDir::tempPath() + QStringLiteral("/draggables-demo");
    QDir().mkpath(base + QStringLiteral("/Work/Archive"));
    QDir().mkpath(base + QStringLiteral("/Downloads"));
    writeDemoFile(base + QStringLiteral("/Work/notes.txt"), "Notes for the demo.\n");
    writeDemoFile(base + QStringLiteral("/Work/report.md"), "# Report\n");
    writeDemoFile(base + QStringLiteral("/Work/budget.csv"), "item,cost\npaint,12\n");
    writeDemoFile(base + QStringLiteral("/Work/zebra.txt"), "Sorts last.\n");
    writeDemoFile(base + QStringLiteral("/Work/Apple.txt"), "Case insensitive order.\n");
    writeDemoFile(base + QStringLiteral("/Work/.hidden"), "Must not show.\n");
    writeDemoFile(base + QStringLiteral("/Downloads/picture.svg"), "<svg xmlns=\"http://www.w3.org/2000/svg\"/>\n");
    writeDemoFile(base + QStringLiteral("/Downloads/page.html"), "<!doctype html><title>Demo</title>\n");
    writeDemoFile(base + QStringLiteral("/Downloads/script.sh"), "#!/bin/sh\necho demo\n");

    model.add(base + QStringLiteral("/Work"), QStringLiteral("Work"), 120, 120, 420, 300);
    model.add(base + QStringLiteral("/Downloads"), QStringLiteral("Downloads"), 620, 160, 360, 240);
    model.add(base + QStringLiteral("/Gone"), QStringLiteral("Gone"), 160, 520, 300, 220);
}

/**
 * <summary>Runs Draggables until it is told to quit.</summary>
 * <param name="argc">Argument count from the system.</param>
 * <param name="argv">Arguments from the system; see the remarks on the file for the options.</param>
 * <returns>0 on a normal quit, after a command was delivered to a running instance, or for --quit with nothing running; 1 when a command could not be delivered; 2 when the QML failed to load.</returns>
 */
int main(int argc, char *argv[])
{
    // QApplication rather than QGuiApplication: the tray entry's menu is a
    // widget menu (PLAN.md section 13, phase 15). QML is unaffected.
    QApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("draggables"));
    QGuiApplication::setApplicationVersion(QStringLiteral(DRAGGABLES_VERSION_STRING));
    // Must equal the installed launcher entry's file name without ".desktop",
    // so the desktop pairs the settings window with that entry.
    QGuiApplication::setDesktopFileName(QStringLiteral("draggables"));
    // For the settings window's title bar and the task switcher. Found by name
    // in the desktop's icon folders, where the installers put it; if it is not
    // installed the window simply has no icon.
    QGuiApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("draggables")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Titled boxes on the desktop, each showing the files of one folder."));
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption demoBoxes(QStringLiteral("demo-boxes"), QStringLiteral("Load a fixed layout of three boxes. For testing."));
    const QCommandLineOption quitAfter(QStringLiteral("quit-after"), QStringLiteral("Quit after this many seconds. For testing."),
                                       QStringLiteral("seconds"), QStringLiteral("0"));
    const QCommandLineOption report(QStringLiteral("report"), QStringLiteral("Print one line of counters on quit. For testing."));
    const QCommandLineOption toggleOption(QStringLiteral("toggle"), QStringLiteral("Hide every box, with Plasma's icons and the chosen panels if set, or show them all again. Sent to the running instance if there is one."));
    const QCommandLineOption quitOption(QStringLiteral("quit"), QStringLiteral("Stop the running instance."));
    const QCommandLineOption settingsOption(QStringLiteral("settings"), QStringLiteral("Open the settings window. Sent to the running instance if there is one."));
    const QCommandLineOption showOption(QStringLiteral("show"), QStringLiteral("Show everything hidden: the boxes, and Plasma's icons and panels if they were hidden with them. Sent to the running instance if there is one."));
    parser.addOption(demoBoxes);
    parser.addOption(quitAfter);
    parser.addOption(report);
    parser.addOption(toggleOption);
    parser.addOption(quitOption);
    parser.addOption(settingsOption);
    const QCommandLineOption waitForLock(QStringLiteral("wait-for-lock"),
                                         QStringLiteral("Wait up to fifteen seconds for a running instance to quit, instead of handing it a command and leaving. "
                                                        "Used by the updater to start the new version."));
    parser.addOption(showOption);
    parser.addOption(waitForLock);
    parser.process(app);

    // One instance. The lock file knows whether its holder is alive, so a
    // crashed instance's lock is taken over rather than refused. Only a lock
    // held by a live instance means "already running"; any other failure
    // (no runtime directory, say) is reported and the program runs unguarded.
    const bool demo = parser.isSet(demoBoxes);
    const QString instanceName = demo ? QStringLiteral("draggables-demo") : QStringLiteral("draggables");
    const QString socketPath = runtimeDir() + QLatin1Char('/') + instanceName + QStringLiteral(".sock");
    QLockFile lock(runtimeDir() + QLatin1Char('/') + instanceName + QStringLiteral(".lock"));
    // With --wait-for-lock the old instance is on its way out after an update,
    // so its lock is waited for; if it never lets go, this start falls back
    // to what any second start does.
    if (!lock.tryLock(parser.isSet(waitForLock) ? 15000 : 0)) {
        if (lock.error() == QLockFile::LockFailedError) {
            const QByteArray command = parser.isSet(toggleOption) ? QByteArray("toggle")
                                     : parser.isSet(quitOption) ? QByteArray("quit")
                                     : parser.isSet(settingsOption) ? QByteArray("settings")
                                     : parser.isSet(showOption) ? QByteArray("show") : QByteArray("activate");
            return sendCommand(socketPath, command) ? 0 : 1;
        }
        qWarning("The lock file could not be created, so a second instance cannot be detected.");
    }
    if (parser.isSet(quitOption)) {
        return 0;
    }

    QScreen *screen = QGuiApplication::primaryScreen();
    const QSize screenSize = screen ? screen->size() : QSize(1920, 1080);

    // The demo keeps its settings beside its folders in the temp directory.
    const QString settingsPath = demo ? QDir::tempPath() + QStringLiteral("/draggables-demo/draggablesrc") : BoxSettings::defaultPath();
    const SettingsData peek = BoxSettings::load(settingsPath);
    const int iconSize = peek.error.isEmpty() ? peek.iconSize : IconGrid::defaultIconSize;

    BoxListModel model(BoxList(screenSize, iconSize), iconSize);
    BoxSettings settings(settingsPath);
    if (demo) {
        settings.setBoxFolderBase(QDir::tempPath() + QStringLiteral("/draggables-demo/New"));
    }
    settings.attach(&model);
    if (demo && model.rowCount() == 0 && settings.lastError().isEmpty()) {
        addDemoBoxes(model);
    }
    if (parser.isSet(toggleOption)) {
        settings.setHidden(!settings.hidden());
    }
    if (parser.isSet(showOption)) {
        settings.setHidden(false);
    }

    // Plasma's own icons and the chosen panels follow the hidden flag
    // (PLAN.md section 13, phase 14). The state file sits beside the settings
    // file in use, so the demo keeps its own. sync makes Plasma match the flag:
    // at start it puts back anything a crash left hidden, or hides again what
    // a quit put back while the boxes stayed hidden. A change to either option
    // while hidden is applied by putting everything back and hiding again.
    PlasmaDesktop plasma(std::make_unique<DBusScriptRunner>(), PlasmaDesktop::defaultStatePath(settingsPath),
                         PlasmaDesktop::defaultShellRcPath());
    if (!plasma.lastError().isEmpty()) {
        qWarning("%s", qPrintable(plasma.lastError()));
    }
    const auto syncPlasma = [&plasma, &settings] {
        if (settings.hidden()) {
            return plasma.hide(settings.hideDesktopIcons(), settings.hidePanels());
        }
        return plasma.show();
    };
    const auto rehide = [&plasma, &settings] {
        if (settings.hidden()) {
            plasma.show();
            plasma.hide(settings.hideDesktopIcons(), settings.hidePanels());
        }
    };
    QObject::connect(&settings, &BoxSettings::hiddenChanged, &plasma, syncPlasma);
    QObject::connect(&settings, &BoxSettings::hideDesktopIconsChanged, &plasma, rehide);
    QObject::connect(&settings, &BoxSettings::hidePanelsChanged, &plasma, rehide);
    QObject::connect(&plasma, &PlasmaDesktop::lastErrorChanged, &plasma, [&plasma] {
        if (!plasma.lastError().isEmpty()) {
            qWarning("%s", qPrintable(plasma.lastError()));
        }
    });
    QObject::connect(&plasma, &PlasmaDesktop::lastReportChanged, &plasma, [&plasma] {
        if (!plasma.lastReport().isEmpty()) {
            qInfo("%s", qPrintable(plasma.lastReport()));
        }
    });
    // At login the program can start before plasmashell is on the bus, so a
    // failed first sync is tried again after five and after fifteen seconds.
    if (!syncPlasma()) {
        QTimer::singleShot(5000, &plasma, [&plasma, syncPlasma] {
            if (!syncPlasma()) {
                QTimer::singleShot(10000, &plasma, syncPlasma);
            }
        });
    }
    // Quitting never leaves Plasma's icons or panels hidden; the boxes' own
    // hidden flag is kept, and the next start hides everything again.
    QObject::connect(&app, &QCoreApplication::aboutToQuit, &plasma, [&plasma] { plasma.show(); });
    // The autostart entry is the user's: written only for the real settings
    // file, never for the demo or a run pointed at another file by the
    // environment, so a development run cannot register itself.
    const bool realSettings = !demo && qgetenv("DRAGGABLES_SETTINGS_FILE").trimmed().isEmpty();
    if (realSettings) {
        writeAutostartEntry(settings.startWithSession());
        QObject::connect(&settings, &BoxSettings::startWithSessionChanged, &settings,
                         [&settings] { writeAutostartEntry(settings.startWithSession()); });
    }

    // The command socket. removeServer clears a socket file left by a
    // crashed instance; it is safe only because the lock is held, so nothing
    // live can own it. Protocol: one line, "toggle", "quit", "activate",
    // "settings" or "show", then the connection closes. quit is deferred to the event loop so the
    // socket finishes cleanly first. A client that sends nothing is dropped
    // after two seconds.
    Commands commands;
    QLocalServer server;
    QLocalServer::removeServer(socketPath);
    if (server.listen(socketPath)) {
        QObject::connect(&server, &QLocalServer::newConnection, &server, [&server, &settings, &commands, &app] {
            while (QLocalSocket *client = server.nextPendingConnection()) {
                QTimer::singleShot(2000, client, &QObject::deleteLater);
                QObject::connect(client, &QLocalSocket::readyRead, client, [client, &settings, &commands, &app] {
                    const QByteArray command = client->readLine().trimmed();
                    if (command == "toggle") {
                        settings.setHidden(!settings.hidden());
                    } else if (command == "quit") {
                        QTimer::singleShot(0, &app, &QCoreApplication::quit);
                    } else if (command == "activate") {
                        settings.setHidden(false);
                        Q_EMIT commands.activateRequested();
                    } else if (command == "settings") {
                        Q_EMIT commands.settingsRequested();
                    } else if (command == "show") {
                        settings.setHidden(false);
                    }
                    client->disconnectFromServer();
                    client->deleteLater();
                });
            }
        });
    } else {
        qWarning("The command socket could not be opened; --toggle and --quit from a second start will not work.");
    }

    if (screen) {
        QObject::connect(screen, &QScreen::geometryChanged, &model,
                         [&model](const QRect &g) { model.setScreenSize(g.width(), g.height()); });
    }

    // Registered under its own module name: adding a type by hand to the compiled
    // "Draggables" module replaces that module's own registration and its types
    // vanish (seen on 28th November 2026 with Qt 6.10).
    qmlRegisterType<FolderModel>("DraggablesCore", 1, 0, "FolderModel");

    FileOps fileOps;

    // The updater, only for a run on the real settings file (PLAN.md section
    // 17.2): a demo or a run pointed elsewhere must not look for, offer or
    // install anything. QML sees null then and hides the Updates box. Made
    // before the engine so it outlives the QML that binds to it.
    std::unique_ptr<Updater> updater;
    if (realSettings) {
        updater = std::make_unique<Updater>(&settings, QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath(),
                                            QStringLiteral(DRAGGABLES_VERSION_STRING));
    }

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("theme"), new ThemeIconProvider);
    engine.rootContext()->setContextProperty(QStringLiteral("boxModel"), &model);
    engine.rootContext()->setContextProperty(QStringLiteral("fileOps"), &fileOps);
    engine.rootContext()->setContextProperty(QStringLiteral("settings"), &settings);
    engine.rootContext()->setContextProperty(QStringLiteral("commands"), &commands);
    engine.rootContext()->setContextProperty(QStringLiteral("plasmaDesktop"), &plasma);
    engine.rootContext()->setContextProperty(QStringLiteral("updater"), updater.get());
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(2); },
                     Qt::QueuedConnection);
    engine.loadFromModule("Draggables", "Main");

    // The tray entry: left click opens the settings window, the right click
    // menu carries the Draggables submenu's items (PLAN.md section 13, phase 15).
    TrayEntry tray(demo ? QStringLiteral("draggables-demo") : QStringLiteral("draggables"),
                   demo ? QStringLiteral("Draggables (demo)") : QStringLiteral("Draggables"));
    tray.menu()->setHidden(settings.hidden());
    QObject::connect(&settings, &BoxSettings::hiddenChanged, tray.menu(), [&tray, &settings] { tray.menu()->setHidden(settings.hidden()); });
    QObject::connect(tray.menu(), &TrayMenu::toggleRequested, &settings, [&settings] { settings.setHidden(!settings.hidden()); });
    QObject::connect(tray.menu(), &TrayMenu::newBoxRequested, &commands, &Commands::newBoxRequested);
    QObject::connect(tray.menu(), &TrayMenu::settingsRequested, &commands, &Commands::settingsRequested);
    QObject::connect(tray.menu(), &TrayMenu::updateRequested, &commands, &Commands::aboutRequested);
    if (updater) {
        // The menu offers the newer version for as long as the updater does:
        // found by a check, or still there after an install that went wrong.
        Updater *u = updater.get();
        QObject::connect(u, &Updater::changed, tray.menu(), [u, &tray] {
            const bool offered = u->state() == QStringLiteral("available") || u->state() == QStringLiteral("failed");
            tray.menu()->setUpdateVersion(offered ? u->latestVersion() : QString());
        });
        u->start();
    }
    QObject::connect(&tray, &TrayEntry::activated, &commands, &Commands::settingsRequested);
    // A double click on the entry hides as a double click on a box's empty
    // space does, and shows again when everything is hidden (PLAN.md section 14.2a).
    QObject::connect(&tray, &TrayEntry::doubleActivated, &settings, [&settings] { settings.setHidden(!settings.hidden()); });
    QObject::connect(tray.menu(), &TrayMenu::quitRequested, &app, &QCoreApplication::quit, Qt::QueuedConnection);

    InputMask *mask = nullptr;
    if (!engine.rootObjects().isEmpty()) {
        mask = engine.rootObjects().constFirst()->findChild<InputMask *>(QStringLiteral("inputMask"));
    }

    // Nothing to right click yet: offer the way in.
    if (model.rowCount() == 0 && settings.lastError().isEmpty()) {
        QTimer::singleShot(600, &commands, [&commands] { Q_EMIT commands.activateRequested(); });
    }
    if (parser.isSet(settingsOption)) {
        QTimer::singleShot(600, &commands, [&commands] { Q_EMIT commands.settingsRequested(); });
    }

    const int seconds = parser.value(quitAfter).toInt();
    if (seconds > 0) {
        QTimer::singleShot(seconds * 1000, &app, &QCoreApplication::quit);
    }
    if (parser.isSet(report)) {
        QObject::connect(&app, &QCoreApplication::aboutToQuit, [&model, mask] {
            const int applies = mask ? mask->applyCount() : 0;
            const qint64 total = mask ? mask->totalApplyMicros() : 0;
            qInfo("DRAGGABLES report boxes=%d maskApplies=%d maskMaxMicros=%lld maskAvgMicros=%lld", model.rowCount(), applies,
                  mask ? static_cast<long long>(mask->maxApplyMicros()) : 0LL,
                  applies ? static_cast<long long>(total / applies) : 0LL);
        });
    }

    return app.exec();
}

#include "main.moc"
