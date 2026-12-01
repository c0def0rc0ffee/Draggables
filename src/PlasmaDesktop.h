/**
 * <summary>
 * Hides and shows Plasma's own desktop icons and chosen panels, through
 * Plasma's scripting interface, and remembers what was there so it can be put
 * back exactly, even after a crash.
 * </summary>
 * <remarks>
 * PLAN.md section 13, phase 14, built on the probe in
 * docs/probe-2026-11-30/RESULTS.md. Plasma's icons are hidden by setting each
 * desktop's Folder View filter to show only names matching a pattern no file
 * can have; no file is touched. A panel is "hidden" by switching it to auto
 * hide, since Plasma has no mode that takes a panel off the screen.
 *
 * Every script goes through a ScriptRunner, so the tests replace Plasma with a
 * fake. The scripts are built by static functions the tests can read, and the
 * read script's output is parsed by another, so the whole exchange is covered
 * without a desktop.
 *
 * Order on hide: read the current state, write it to the state file, then
 * change Plasma. If the program dies after that, the state file still says
 * what to put back, and the next start (or a show) does it. Order on show:
 * put back the filter, the panel modes and the saved icon positions in one
 * script, mark the state file inactive, then after verifyDelayMs read the
 * positions once more and, if Plasma has moved any icon since, write the
 * saved positions back again and say so in lastReport (or, if that write
 * fails, say in lastError that they could not be put back). The state file is
 * never deleted: an inactive one is kept and overwritten at the next hide.
 *
 * A state file that cannot be read is renamed aside with ".broken-" and a
 * timestamp added, never overwritten, and lastError says so from the start;
 * the caller must look at lastError after constructing, since no signal
 * has a listener yet.
 *
 * Known limits, accepted (PLAN.md section 13, phase 14 review): two
 * instances hiding the same desktop each keep their own state file, so the
 * second records the first's filter as absent and a user's own Folder View
 * filter can be lost; a drift Plasma makes after a quit is not checked,
 * because the check needs the event loop; and every script blocks the
 * caller for up to three seconds if plasmashell hangs.
 *
 * Qt Core and D-Bus only, no display, so it lives in draggables-core.
 * </remarks>
 */
#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

#include <memory>

/**
 * <summary>Runs one Plasma script and returns what it printed.</summary>
 * <remarks>The real one calls plasmashell over D-Bus; the tests supply their own.</remarks>
 */
class ScriptRunner
{
public:
    virtual ~ScriptRunner() = default;
    /**
     * <summary>Runs a script.</summary>
     * <param name="script">The script text, as Plasma's evaluateScript takes it.</param>
     * <param name="output">Receives everything the script printed, in order. Left alone on failure.</param>
     * <param name="error">Receives a sentence for a person on failure. Left alone on success.</param>
     * <returns>True when Plasma ran the script to the end.</returns>
     */
    virtual bool run(const QString &script, QString *output, QString *error) = 0;
};

/**
 * <summary>Runs scripts in the running plasmashell through its D-Bus evaluateScript method.</summary>
 * <remarks>
 * Synchronous, with a three second limit, on the caller's thread. A script is
 * a few lines and Plasma answers in milliseconds; a missing plasmashell, a
 * refused call or the limit passing all count as failure, with the D-Bus
 * error's message as the sentence.
 * </remarks>
 */
class DBusScriptRunner : public ScriptRunner
{
public:
    bool run(const QString &script, QString *output, QString *error) override;
};

/** <summary>One panel as Plasma reports it.</summary> */
struct PanelInfo
{
    /** <summary>Plasma's containment id; stable across sessions, and what the settings file stores.</summary> */
    uint id = 0;
    /** <summary>Screen number from 0, or -1 when the panel has no screen.</summary> */
    int screen = -1;
    /** <summary>Edge: "top", "bottom", "left", "right", or another of Plasma's location names.</summary> */
    QString location;
    /** <summary>Hiding mode as the script reads it: "none", "autohide" or "dodgewindows". Windows go below also reads as "none".</summary> */
    QString hiding;

    bool operator==(const PanelInfo &) const = default;
};

/** <summary>One desktop's Folder View settings that a hide changes.</summary> */
struct DesktopInfo
{
    /** <summary>Plasma's containment id.</summary> */
    uint id = 0;
    /** <summary>Screen number from 0, or -1.</summary> */
    int screen = -1;
    /** <summary>The containment's plugin; only "org.kde.plasma.folder" has icons to hide.</summary> */
    QString type;
    /** <summary>filterMode as stored, or -1 when the key is absent (Plasma then uses 0, show all).</summary> */
    int filterMode = -1;
    /** <summary>Whether filterPattern is present at all. When false, filterPattern is empty and Plasma uses "*".</summary> */
    bool hasFilterPattern = false;
    /** <summary>filterPattern as stored, when present.</summary> */
    QString filterPattern;
    /** <summary>The saved icon positions, Folder View's own text, unread; empty when absent.</summary> */
    QString positions;

    bool operator==(const DesktopInfo &) const = default;
};

/** <summary>What one read of Plasma found.</summary> */
struct PlasmaState
{
    /** <summary>Every desktop containment, of any type, in the order Plasma listed them.</summary> */
    QList<DesktopInfo> desktops;
    /** <summary>Every panel, in the order Plasma listed them.</summary> */
    QList<PanelInfo> panels;

    bool operator==(const PlasmaState &) const = default;
};

/**
 * <summary>What was in force before a hide, and so what a show puts back.</summary>
 * <remarks>
 * desktops holds only the Folder View desktops whose icons were hidden,
 * with Draggables' own leftover filter recorded as absent (see hide);
 * panels only the panels whose mode was changed, with the mode they had.
 * active is true from the moment the state is written before a hide until a
 * show has put it back.
 * </remarks>
 */
struct HiddenState
{
    bool active = false;
    QList<DesktopInfo> desktops;
    QList<PanelInfo> panels;

    bool operator==(const HiddenState &) const = default;
};

/**
 * <summary>Hides and shows Plasma's icons and chosen panels, keeping a state file so it can always put them back.</summary>
 */
class PlasmaDesktop : public QObject
{
    Q_OBJECT
    /** <summary>True while a hide is in force: the state file says active.</summary> */
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    /** <summary>The last failure as a sentence for a person, or empty. Cleared at the start of each hide or show.</summary> */
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    /** <summary>A sentence about anything put right after a show (icons Plasma moved, written back), or empty.</summary> */
    Q_PROPERTY(QString lastReport READ lastReport NOTIFY lastReportChanged)
    /** <summary>Milliseconds after a show before the positions are checked again. Default 1500; 0 checks on the next event loop turn.</summary> */
    Q_PROPERTY(int verifyDelayMs READ verifyDelayMs WRITE setVerifyDelayMs NOTIFY verifyDelayMsChanged)

public:
    /** <summary>The pattern that hides every icon: it contains a slash, which no file name can.</summary> */
    static QString hidePattern() { return QStringLiteral("draggables/hidden"); }

    /**
     * <summary>Creates the controller. Reads the state file, so active is right from the start; changes nothing in Plasma.</summary>
     * <param name="runner">Runs the scripts. Owned.</param>
     * <param name="statePath">The state file, JSON. Need not exist; missing folders are created on the first write.</param>
     * <param name="shellRcPath">Plasma's shell settings file (plasmashellrc), read only, to tell windows go below from always visible.</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    PlasmaDesktop(std::unique_ptr<ScriptRunner> runner, const QString &statePath, const QString &shellRcPath, QObject *parent = nullptr);

    /** <summary>hidden-state.json beside the settings file in use.</summary> */
    static QString defaultStatePath(const QString &settingsPath);
    /** <summary>plasmashellrc in the user's config location.</summary> */
    static QString defaultShellRcPath();

    /**
     * <summary>The script that reads every desktop and every panel. Reads only.</summary>
     * <returns>Script text whose output parseState understands: one JSON object per line, {"kind":"desktop",...} or {"kind":"panel",...}, with the fields of DesktopInfo and PanelInfo under the same names. A desktop's filterMode is -1 and hasFilterPattern false when the key is absent.</returns>
     */
    static QString readScript();

    /**
     * <summary>Parses the read script's output.</summary>
     * <param name="output">What the read script printed. Blank lines are ignored.</param>
     * <param name="state">Receives the desktops and panels in the order printed.</param>
     * <param name="error">Receives a sentence when a line is not a JSON object of a known kind or lacks a field.</param>
     * <returns>True when every line parsed.</returns>
     */
    static bool parseState(const QString &output, PlasmaState *state, QString *error);

    /**
     * <summary>The script that hides: the filter on each desktop in state.desktops, auto hide on each panel in state.panels.</summary>
     * <param name="state">What is to be hidden; only ids are used.</param>
     * <returns>Script text. Each desktop gets filterPattern hidePattern() and filterMode 1; each panel gets hiding "autohide". Ids are looked up with desktopById and panelById, and a missing one is skipped, not an error.</returns>
     */
    static QString hideScript(const HiddenState &state);

    /**
     * <summary>The script that puts back what state holds.</summary>
     * <param name="state">The state written before the hide.</param>
     * <returns>Script text. Each desktop gets its filterMode back (0 when it was absent), its filterPattern back ("*" when it was absent), and its positions back when they were saved non empty; each panel gets its hiding mode back. Every string is written as a script string literal, so quotes, backslashes and new lines in positions survive. Missing ids are skipped.</returns>
     */
    static QString showScript(const HiddenState &state);

    /** <summary>The state as the JSON the state file holds.</summary> */
    static QByteArray toJson(const HiddenState &state);
    /**
     * <summary>Reads the state file's JSON.</summary>
     * <param name="json">The file's bytes.</param>
     * <param name="state">Receives the state.</param>
     * <returns>False for bytes that are not the JSON toJson writes; state is then left alone.</returns>
     */
    static bool fromJson(const QByteArray &json, HiddenState *state);

    /**
     * <summary>A panel's visibility number from Plasma's shell settings file.</summary>
     * <param name="shellRcPath">Path of plasmashellrc.</param>
     * <param name="panelId">The panel's containment id.</param>
     * <returns>panelVisibility in the group [PlasmaViews][Panel id], or -1 when the file, the group or the key is missing or not a number. Only that group is read; its subgroups such as [Defaults] are not.</returns>
     */
    static int shellRcVisibility(const QString &shellRcPath, uint panelId);

    /** <summary>Whether a hide is in force, as the state file says; read at construction and kept in step.</summary> */
    bool active() const { return m_state.active; }
    /** <summary>The last failure as a sentence, or empty; see the property.</summary> */
    QString lastError() const { return m_lastError; }
    /** <summary>The last report from the check after a show, or empty; see the property.</summary> */
    QString lastReport() const { return m_lastReport; }
    /** <summary>Milliseconds from a show to the position check.</summary> */
    int verifyDelayMs() const { return m_verifyDelayMs; }
    /**
     * <summary>Sets the delay before the position check after a show.</summary>
     * <param name="ms">Milliseconds; a negative value is taken as 0.</param>
     */
    void setVerifyDelayMs(int ms);

    /**
     * <summary>Reads Plasma and returns every panel, for the settings window's list.</summary>
     * <returns>One map per panel with keys id, screen, location and hiding; empty when Plasma could not be read, with lastError set.</returns>
     */
    Q_INVOKABLE QVariantList panels();

    /**
     * <summary>Hides Plasma's icons, the chosen panels, or both.</summary>
     * <param name="icons">Hide the icons on every Folder View desktop. Desktops of any other type are left alone.</param>
     * <param name="panelIds">Panels to hide. An id Plasma does not report is skipped. A panel already on auto hide is left alone and not recorded. A panel that reads "none" while plasmashellrc gives it a visibility above 0 is in a mode a script cannot name (windows go below): it is left alone, not recorded, and named in lastError, and the hide still goes ahead for the rest. A missing entry counts as 0, Plasma's own default, so such a panel is hidden. A desktop that already shows the hide pattern with filterMode 1 is left over from a hide whose state file was lost: it is recorded as if both filter keys were absent, so a show makes its icons visible again.</param>
     * <returns>True when Plasma was read, the state written and the hide script run. Already active (a crash or a failed hide script left the state written): runs the hide script for the recorded state again, which changes nothing if it already applied, reads nothing, and returns whether it ran. Any position check pending from a show is cancelled first, so it cannot fire while hidden. Nothing asked for (no icons and no panels): reads nothing, writes nothing and returns true. Nothing left to hide after the rules above (no Folder View desktop, every panel skipped): writes nothing, sets lastError to the note about any panel left alone, and returns true. lastReport is cleared. A failed read changes nothing and returns false. A failed state write changes nothing in Plasma and returns false. A failed hide script returns false with the state left active, so a show still tries to put back.</returns>
     */
    Q_INVOKABLE bool hide(bool icons, const QList<uint> &panelIds);

    /**
     * <summary>Puts back everything the last hide changed.</summary>
     * <returns>True when nothing was active or the show script ran; the state is then written inactive and the position check scheduled. False when the script failed: the state stays active, lastError is set, and a later show tries again.</returns>
     */
    Q_INVOKABLE bool show();

Q_SIGNALS:
    /** <summary>active changed: a hide wrote the state, or a show put it back.</summary> */
    void activeChanged();
    /** <summary>lastError changed, including to empty at the start of each hide or show.</summary> */
    void lastErrorChanged();
    /** <summary>lastReport changed.</summary> */
    void lastReportChanged();
    /** <summary>verifyDelayMs changed.</summary> */
    void verifyDelayMsChanged();
    /** <summary>The check after a show has run. lastReport is current: set when icons were written back, empty otherwise, including when Plasma could not be read again, in which case lastError says so.</summary> */
    void verified();

private:
    /** <summary>Reads Plasma through the runner into state; sets lastError on failure.</summary> */
    bool readPlasma(PlasmaState *state);
    /** <summary>Writes m_state to the state file; sets lastError on failure.</summary> */
    bool writeState();
    /** <summary>After a show: compares the desktops' positions with those saved and writes the saved ones back if Plasma moved any.</summary> */
    void verifyPositions();
    /** <summary>Sets lastError, signalling only on a change.</summary> */
    void setLastError(const QString &error);
    /** <summary>Sets lastReport, signalling only on a change.</summary> */
    void setLastReport(const QString &report);

    std::unique_ptr<ScriptRunner> m_runner;
    QString m_statePath;
    QString m_shellRcPath;
    HiddenState m_state;
    /** <summary>The state the last show put back, kept for the check that follows it.</summary> */
    HiddenState m_restored;
    QString m_lastError;
    QString m_lastReport;
    int m_verifyDelayMs = 1500;
    QTimer m_verifyTimer;
};
