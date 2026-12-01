/**
 * <summary>
 * Entry point of the phase 0 proof (PLAN.md section 6). Maps one full screen
 * layer surface on the bottom layer, draws two boxes on it with the input
 * region cut to them, and reports what happens, so the risky assumptions
 * are settled by observation before Draggables itself is written.
 * </summary>
 * <remarks>
 * Throwaway evidence, never packaged. All results are printed as lines
 * starting "PHASE0" so the run script can pick them out. Three things are
 * for the person at the desk to observe and the program cannot: whether the
 * boxes sit above the wallpaper and below windows, whether a click between
 * the boxes opens Plasma's own desktop menu, and whether the boxes stay
 * visible under "show desktop". The program logs its own expose and hide
 * events so that last one has a record beside the observation, with the
 * caveat that being covered produces no event: only the observation decides.
 * The watch is installed after the QML loads, so the first show and expose
 * are not logged. Whether the surface is a layer surface at all is settled
 * by the checklist, not the log; see the note after the watch is installed.
 * </remarks>
 */
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QEvent>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QDir>
#include <QTemporaryFile>
#include <QUrl>
#include <QWindow>

/**
 * <summary>Logs the surface's expose, show and hide events as PHASE0 lines.</summary>
 * <remarks>
 * Installed on the root window after the QML loads. "show desktop" in Plasma
 * may hide, unmap or simply cover a bottom layer surface; whichever it is
 * shows up here as the presence or absence of these events.
 * </remarks>
 */
class WindowWatch : public QObject
{
public:
    /**
     * <summary>Creates a watch for one window.</summary>
     * <param name="window">The window to watch; the watch is parented to it.</param>
     */
    explicit WindowWatch(QWindow *window)
        : QObject(window)
        , m_window(window)
    {
        window->installEventFilter(this);
    }

protected:
    /**
     * <summary>Prints a line for each event of interest and lets every event through.</summary>
     * <param name="watched">The window.</param>
     * <param name="event">The event.</param>
     * <returns>Always false, so nothing is swallowed.</returns>
     */
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        switch (event->type()) {
        case QEvent::Expose:
            qInfo("PHASE0 event=expose exposed=%d", m_window->isExposed() ? 1 : 0);
            break;
        case QEvent::Show:
            qInfo("PHASE0 event=show");
            break;
        case QEvent::Hide:
            qInfo("PHASE0 event=hide");
            break;
        default:
            break;
        }
        return QObject::eventFilter(watched, event);
    }

private:
    QWindow *m_window;
};

/**
 * <summary>Runs the proof until it quits by its menu or by timer.</summary>
 * <param name="argc">Argument count from the system.</param>
 * <param name="argv">Arguments from the system. "auto-quit", "strip" and "layer" are understood.</param>
 * <returns>0 on a normal quit, 2 when the QML failed to load.</returns>
 * <remarks>
 * The options are handed to QML as context properties named autoQuitSeconds,
 * keepStrip and layerName, which Phase0.qml reads without declaring them.
 * "layer" exists so the fallbacks in PLAN.md section 6 can be tried with the
 * same binary: bottom (the plan), background (fallback A) or top (fallback B).
 * </remarks>
 */
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("draggables-phase0"));

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption autoQuit(QStringLiteral("auto-quit"),
                                      QStringLiteral("Report and quit after this many seconds. 0 stays open until Quit is chosen."),
                                      QStringLiteral("seconds"), QStringLiteral("0"));
    const QCommandLineOption strip(QStringLiteral("strip"),
                                   QStringLiteral("Keep a thin strip along the top edge in the input region, to see whether it gets in Plasma's way."));
    const QCommandLineOption layer(QStringLiteral("layer"),
                                   QStringLiteral("Layer to map on: bottom, background or top."),
                                   QStringLiteral("name"), QStringLiteral("bottom"));
    parser.addOption(autoQuit);
    parser.addOption(strip);
    parser.addOption(layer);
    parser.process(app);

    // A real file for the "drag me out" token to offer, so a drop into Dolphin
    // or a text editor has something to copy. Removed when the program ends.
    // The template carries the temp directory because a relative one is made
    // in the current directory, and the URL is fully encoded because a
    // text/uri-list entry with a bare space in it is split by the receiver.
    QTemporaryFile dragOutFile(QDir::tempPath() + QStringLiteral("/draggables-phase0-XXXXXX.txt"));
    if (dragOutFile.open()) {
        dragOutFile.write("Dragged out of the Draggables phase 0 proof.\n");
        dragOutFile.flush();
    }
    const QString dragOutUrl = dragOutFile.isOpen()
        ? QUrl::fromLocalFile(dragOutFile.fileName()).toString(QUrl::FullyEncoded) : QString();

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("autoQuitSeconds"), parser.value(autoQuit).toInt());
    engine.rootContext()->setContextProperty(QStringLiteral("keepStrip"), parser.isSet(strip));
    engine.rootContext()->setContextProperty(QStringLiteral("layerName"), parser.value(layer));
    engine.rootContext()->setContextProperty(QStringLiteral("dragOutUrl"), dragOutUrl);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(2); },
                     Qt::QueuedConnection);
    engine.loadFromModule("DraggablesPhase0", "Phase0");

    if (!engine.rootObjects().isEmpty()) {
        if (auto *window = qobject_cast<QWindow *>(engine.rootObjects().constFirst())) {
            new WindowWatch(window);
            // Whether the surface really is a layer surface cannot be read
            // from the window: LayerShellQt attaches its shell integration
            // through Qt Wayland's private window class and leaves no
            // property behind (checked on 28th November 2026 against
            // LayerShellQt 6.6.4). The run checklist settles it instead: a
            // layer surface never appears in the task manager, while a full
            // screen ordinary window would.
        }
    }

    qInfo("PHASE0 platform=%s layer=%s strip=%d dragOutFile=%d", qPrintable(QGuiApplication::platformName()),
          qPrintable(parser.value(layer)), parser.isSet(strip) ? 1 : 0, dragOutFile.isOpen() ? 1 : 0);
    return app.exec();
}
