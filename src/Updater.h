/**
 * <summary>
 * Looks on GitHub for a newer release of Draggables, says so, and installs it
 * when asked, the way the running copy was installed. Exposed to QML as the
 * context property "updater", which is null in a run that has none.
 * </summary>
 * <remarks>
 * PLAN.md section 17. Once a day while the settings' checkForUpdates option is
 * on, the first time a minute and a half after start, it asks GitHub for the
 * latest release (UpdateRules::kFeedUrl). Nothing is sent but that one
 * request with a User-Agent naming the program and its version; there is no
 * account, no identifier and no record kept anywhere. A newer release is
 * announced once per run with a desktop notification offering Update now,
 * Release notes and Not this version, and is shown in the settings window's
 * About section and in the tray icon's menu.
 *
 * How it installs depends on UpdateRules::installKind:
 * - UserZip: downloads the release zip and SHA256SUMS, checks the sum, checks
 *   the zip's file list, unpacks it into a folder of its own under the cache
 *   folder, runs the new program with --version to prove it starts and is
 *   the version promised, keeps the running program as
 *   "draggables.previous" beside it, runs the zip's own install.sh, and
 *   starts the new program. No password is needed.
 * - Package: downloads the .deb and SHA256SUMS, checks the sum, and runs
 *   "pkexec apt-get install" on it, so the desktop asks for the password and
 *   the system's package tool does the rest. Then starts the new program.
 *   The root side script first checks that the file is the draggables
 *   package, of the version and for the processor expected.
 * - Other: never changes anything; it only says a new version is out.
 * The tools (unzip, bash, pkexec) are run from the system's own folders,
 * never found through the PATH. If install.sh fails, the old program is put
 * back from draggables.previous. A quit asked for while installing is
 * carried out when the install ends, in place of the restart.
 * A failure at any step before install.sh or apt-get runs leaves the
 * installed program exactly as it was; the one file the zip route may have
 * written by then is a fresh draggables.previous, the same program again.
 * The .deb's sum is checked a second time by the root side script, on a
 * copy only root can write (kDebScript in Updater.cpp). Redirects are
 * followed only to GitHub's own hosts (UpdateRules::redirectAllowed), and a
 * zip holding links is refused (UpdateRules::zipListingSafe). The --version
 * run proves the new program starts on this machine; it proves nothing
 * about where it came from, which rests on HTTPS and the trusted address.
 *
 * The new program is started with --wait-for-lock before this one quits, so
 * it waits for this one to put Plasma's icons and panels back and let go of
 * the one instance lock (main.cpp) instead of handing over a command and
 * leaving at once.
 *
 * main.cpp makes no updater at all for a demo run or a run pointed at
 * another settings file by DRAGGABLES_SETTINGS_FILE, so neither can touch
 * the real install or the real settings (PLAN.md section 17.2).
 *
 * Two environment variables exist for testing against a local server and
 * do nothing unless both are set, and nothing at all in a copy installed
 * from the .deb, which updates as root: DRAGGABLES_UPDATE_FEED replaces the feed
 * address and DRAGGABLES_UPDATE_TRUST the trusted address every file must
 * sit under. Both must be on 127.0.0.1 or localhost, on the same scheme and
 * port, so no server elsewhere can stand in for GitHub.
 *
 * Quitting while an install runs would cut install.sh or apt-get short, so
 * the updater watches the application for Qt's quit request, which every
 * way of quitting sends (the Draggables menu, the tray entry's menu, --quit),
 * and refuses it while installing; the program then quits when the install
 * ends, by the restart or after a failure. Qt 6 lets an application refuse
 * a quit this way. Logging out or a kill signal is not a quit request and
 * is not held back.
 * </remarks>
 */
#pragma once

#include "UpdateRules.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QUrl>

#include <functional>
#include <memory>

class BoxSettings;
class QNetworkAccessManager;
class QNetworkReply;
class QTemporaryDir;

/** <summary>The updater, for QML as the context property "updater".</summary> */
class Updater : public QObject
{
    Q_OBJECT

    /**
     * <summary>What the updater is doing or found last.</summary>
     * <remarks>One of "idle", "checking", "upToDate", "available", "downloading", "installing" or "failed". "failed" is only for an install that went wrong; a check that could not reach GitHub goes back to "idle" with a message, unless a newer version was already on offer, which then stays on offer ("available" or "failed" as it was) with a message saying the look failed.</remarks>
     */
    Q_PROPERTY(QString state READ state NOTIFY changed)
    /** <summary>The newest version GitHub reported, or empty before the first answer.</summary> */
    Q_PROPERTY(QString latestVersion READ latestVersion NOTIFY changed)
    /** <summary>One sentence for the user on where things stand, for the settings window.</summary> */
    Q_PROPERTY(QString message READ message NOTIFY changed)
    /**
     * <summary>Whether "Update now" can be offered.</summary>
     * <remarks>True only while the state is "available" or "failed" (so not while anything is under way, and not after Not this version until Check now finds it again), the release carries both SHA256SUMS and the file this kind of install needs, and the tools for it are in the system's own folders, not merely on the PATH: unzip and bash for a zip install; pkexec, apt-get and dpkg-deb for a .deb. The tray item and the Update now button both follow it.</remarks>
     */
    Q_PROPERTY(bool canInstall READ canInstall NOTIFY changed)
    /** <summary>Whether a check or an install is under way, so the buttons that start one can be greyed out.</summary> */
    Q_PROPERTY(bool busy READ busy NOTIFY changed)

public:
    /**
     * <summary>Makes the updater. Nothing is fetched until start() is called.</summary>
     * <param name="settings">The settings, for checkForUpdates and skippedUpdate. Must outlive this object.</param>
     * <param name="programPath">The running program's real path, with links resolved.</param>
     * <param name="version">The running program's version, as main.cpp stamps it.</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    Updater(BoxSettings *settings, const QString &programPath, const QString &version, QObject *parent = nullptr);
    /** <summary>Lets go of the download folder, if one is still held.</summary> */
    ~Updater() override;

    /** <summary>Starts the daily check, the first a minute and a half from now, while the option is on.</summary> */
    void start();

    /** <summary>The state property's value.</summary> */
    QString state() const { return m_state; }
    /** <summary>The latestVersion property's value.</summary> */
    QString latestVersion() const { return m_release.version.toString(); }
    /** <summary>The message property's value.</summary> */
    QString message() const { return m_message; }
    /** <summary>The canInstall property's value.</summary> */
    bool canInstall() const;
    /** <summary>The busy property's value.</summary> */
    bool busy() const;

    /** <summary>Asks GitHub now, whether or not the daily check is on. A version passed over with Not this version is still shown.</summary> */
    Q_INVOKABLE void checkNow();
    /** <summary>Downloads and installs the newer version, then starts it and quits. Does nothing unless canInstall.</summary> */
    Q_INVOKABLE void install();
    /** <summary>Opens the newer release's page on GitHub in the browser.</summary> */
    Q_INVOKABLE void openReleasePage();
    /** <summary>Stops offering the newer version, until one newer still comes out. Ignored while anything is under way.</summary> */
    Q_INVOKABLE void skipThisVersion();
    /**
     * <summary>Holds back the application's quit request while an install runs.</summary>
     * <param name="watched">The object the event is for; only the application is watched.</param>
     * <param name="event">The event.</param>
     * <returns>True to swallow a quit request that arrives while installing, which is then carried out when the install ends. False for everything else, which goes on as usual.</returns>
     */
    bool eventFilter(QObject *watched, QEvent *event) override;

Q_SIGNALS:
    /** <summary>Any property changed.</summary> */
    void changed();

private Q_SLOTS:
    /**
     * <summary>The desktop says one of the notification's buttons was chosen.</summary>
     * <param name="id">The notification's number; anything but ours is ignored.</param>
     * <param name="key">Which button.</param>
     */
    void notificationAction(uint id, const QString &key);

private:
    /** <summary>Asks GitHub for the latest release.</summary> <param name="manual">True for Check now, which also shows a version passed over and announces nothing.</param> */
    void check(bool manual);
    /** <summary>Reads GitHub's answer and settles the state.</summary> <param name="body">The answer.</param> <param name="manual">As check() was given.</param> <param name="offeredState">As notChecked() takes it, for an answer that cannot be read.</param> */
    void checked(const QByteArray &body, bool manual, const QString &offeredState);
    /**
     * <summary>Settles the state after a look that failed.</summary>
     * <param name="why">A sentence saying what went wrong.</param>
     * <param name="offeredState">The state to go back to when a newer version was already on offer before the look, "available" or "failed"; empty when none was, which gives "idle".</param>
     */
    void notChecked(const QString &why, const QString &offeredState);
    /**
     * <summary>Puts the kept copy of the old program back in place of the installed one, in one step.</summary>
     * <param name="previous">The path of draggables.previous.</param>
     * <returns>True when the installed program is now the old one again. False leaves whatever install.sh left.</returns>
     */
    bool putBack(const QString &previous);
    /** <summary>Shows the desktop notification for the newer version, once per version per run.</summary> */
    void announce();
    /**
     * <summary>Fetches one address into memory.</summary>
     * <param name="url">The address.</param>
     * <param name="maxBytes">The most that will be taken; a larger answer fails.</param>
     * <param name="done">Called once with the body and an empty error, or an empty body and a sentence saying what went wrong.</param>
     */
    void fetch(const QUrl &url, qint64 maxBytes, std::function<void(const QByteArray &, const QString &)> done);
    /**
     * <summary>Runs a program without blocking the boxes.</summary>
     * <param name="program">The program, by full path or by name on the PATH.</param>
     * <param name="args">Its arguments.</param>
     * <param name="timeoutMs">How long it may take before it is stopped and counted a failure.</param>
     * <param name="done">Called once with the exit code (-1 when it did not start, crashed or ran out of time) and what it wrote to its output and error together.</param>
     */
    void run(const QString &program, const QStringList &args, int timeoutMs, std::function<void(int, const QByteArray &)> done);
    /** <summary>Downloads the sums and the file this kind of install needs, and checks the sum.</summary> <param name="next">Called with the path of the checked file.</param> */
    void downloadChecked(std::function<void(const QString &)> next);
    /** <summary>Carries on a UserZip install with the checked zip.</summary> <param name="zipPath">Its path.</param> */
    void installZip(const QString &zipPath);
    /** <summary>Unpacks a zip whose listing has passed, proves the new program starts, keeps the old one and runs install.sh.</summary> <param name="zipPath">Its path.</param> */
    void unpackZip(const QString &zipPath);
    /** <summary>Carries on a Package install with the checked .deb.</summary> <param name="debPath">Its path.</param> */
    void installDeb(const QString &debPath);
    /** <summary>Starts the newly installed program, which waits for this one, and quits.</summary> */
    void restart();
    /** <summary>Ends an install that went wrong, with a sentence for the user. The installed program is as it was unless the sentence says otherwise.</summary> <param name="why">What went wrong.</param> */
    void fail(const QString &why);
    /** <summary>Sets the state and the message together, and announces the change.</summary> <param name="state">The new state.</param> <param name="message">The new message.</param> */
    void settle(const QString &state, const QString &message);
    /** <summary>The file name this kind of install downloads, or empty when there is none.</summary> */
    QString wantedFile() const;

    /** <summary>The settings, for the two update keys.</summary> */
    BoxSettings *m_settings;
    /** <summary>The running program's real path.</summary> */
    QString m_programPath;
    /** <summary>The running program's version.</summary> */
    QString m_version;
    /** <summary>How the running program was installed.</summary> */
    Draggables::UpdateRules::InstallKind m_kind;
    /** <summary>Where the latest release is asked for.</summary> */
    QUrl m_feed;
    /** <summary>The address every page and file must sit under.</summary> */
    QString m_trust;
    /** <summary>Makes the requests.</summary> */
    QNetworkAccessManager *m_net;
    /** <summary>Fires the first check after start, and each daily one after.</summary> */
    QTimer m_timer;
    /** <summary>The latest release GitHub reported. Invalid before the first good answer.</summary> */
    Draggables::UpdateRules::Release m_release;
    /** <summary>The state property.</summary> */
    QString m_state = QStringLiteral("idle");
    /** <summary>The message property.</summary> */
    QString m_message;
    /** <summary>The version a notification was last shown for in this run.</summary> */
    QString m_announced;
    /** <summary>The desktop's number for our notification, or 0 for none.</summary> */
    uint m_notification = 0;
    /** <summary>The sum the downloaded file was checked against, handed to the root side script for its own check.</summary> */
    QByteArray m_expectedSum;
    /** <summary>Whether a quit was asked for during an install, and is to happen when it ends.</summary> */
    bool m_quitWhenDone = false;
    /** <summary>Set just before the updater quits on its own account, so its own quit request is let through.</summary> */
    bool m_quitting = false;
    /** <summary>Where downloads are kept while an install runs. Removed with everything in it when the install ends or this object goes.</summary> */
    std::unique_ptr<QTemporaryDir> m_work;
};
