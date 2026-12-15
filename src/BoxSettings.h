/**
 * <summary>
 * The settings file: the list of boxes and the general options, read at
 * start, written on every change, and watched so an edit made by hand takes
 * effect while the program runs.
 * </summary>
 * <remarks>
 * Qt Core only, so tests/tst_boxsettings.cpp drives it against a temporary
 * file. The file is INI text through QSettings, at
 * ~/.config/draggables/draggablesrc unless DRAGGABLES_SETTINGS_FILE names
 * another, which is how tests and the demo keep away from the user's own.
 * The static load and save functions are pure file work and are what the
 * tests cover; the instance ties a file to a BoxListModel, saving after each
 * model change and reloading after each change on disk. A malformed file is
 * reported and the program starts with no boxes rather than guessing
 * (PLAN.md 5.6); it is never overwritten, and when a change in the program
 * does need writing, the malformed file is first renamed to the same name
 * with ".broken-" and a timestamp added, so the hand edit is kept. A save
 * rewrites the whole file: comments and keys the program does not know are
 * not kept, and iconSize edited by hand takes effect at the next start. A
 * value with a comma in it is read back as one string, since QSettings
 * would otherwise split it into a list; the program writes such values in
 * double quotes, which read back exactly, while a bare hand typed one loses
 * any space after the comma.

 *
 * File layout:
 *
 *   [General]
 *   iconSize=48
 *   hidden=false
 *   startWithSession=true
 *   bodyColour=#14171f      the global look (phase 8); each key optional, the
 *   bodyOpacity=0.55        program's own default used when absent
 *   titleColour=#292e38
 *   titleOpacity=0.85
 *   fontFamily=             empty means the system font; in a box, (system) means it
 *                           and empty follows General
 *   fontSize=10             points, 6 to 72
 *   fontBold=true
 *   borderColour=#ffffff    milestone 6 (PLAN.md section 15.6): the border, drawn
 *   borderOpacity=0.18      round the whole box inside its edge; width 0 to 8
 *   borderWidth=1           whole pixels, 0 for none
 *   titleHeight=32          the title bar, 24 to 96 whole pixels
 *   hideDesktopIcons=false  phase 14: hiding also hides Plasma's own desktop icons
 *   hidePanels=3 7          phase 14: Plasma panel ids hidden with the rest, separated
 *                           by spaces; empty or absent means none
 *   checkForUpdates=true    milestone 7 (PLAN.md section 17.6): look on GitHub once a
 *                           day for a new version; true when absent
 *   skippedUpdate=1.6.1     milestone 7: a version passed over with "Not this
 *                           version"; absent when there is none
 *
 *   [Box1]            one group per box, numbered from 1 in draw order,
 *   folder=/abs/path  back to front; the number is not the box id
 *   title=Work
 *   x=120
 *   y=120
 *   width=420
 *   height=300
 *   rolled=false
 *   titleAtBottom=false   optional, false when absent (PLAN.md section 11, phase 7, milestone 2)
 *   bodyColour=#304050    any of the eleven look keys, each optional; one that is
 *   ...                   present overrides the General value for this box alone
 *
 * A look key with a value of the wrong kind is an error for the whole file,
 * as any other key: a colour must be "#rrggbb" (six hex digits, case does
 * not matter), an opacity a number from 0 to 1, fontSize a whole number
 * from 6 to 72, fontBold true or false, fontFamily any text, borderWidth a whole
 * number from 0 to 8, titleHeight a whole number from 24 to 96. hideDesktopIcons
 * must be true or false; hidePanels must be whole numbers from 1 up separated
 * by single or repeated spaces, and is written back with single spaces in the
 * order given, duplicates kept as written (PLAN.md section 13, phase 14). Empty text for
 * a colour or a family means unset (follow the defaults; the system font). A
 * fontFamily of "(system)" in a box is the system font by choice, which a
 * default of another font does not change.
 * checkForUpdates must be true or false. skippedUpdate is the one key that is
 * never an error: a value that does not read as a version (UpdateRules::parseVersion)
 * is treated as absent, and the key is written only while a version is held,
 * as "major.minor.build" with no leading "v".
 * </remarks>
 */
#pragma once

#include "BoxList.h"

#include <QFileSystemWatcher>
#include <QList>
#include <QObject>
#include <QString>
#include <QTimer>
#include <QVariantList>

class BoxListModel;

/**
 * <summary>Everything a settings file holds, as read or as about to be written.</summary>
 * <remarks>
 * boxes are in draw order with rectangles as stored, not clamped; the list
 * that receives them clamps. Box ids in here are meaningless and are
 * reassigned on load. error is empty when the file was read cleanly;
 * otherwise it is a sentence for a person, boxes is empty and the general
 * options hold their defaults.
 * </remarks>
 */
struct SettingsData
{
    QList<Box> boxes;
    int iconSize = 48;
    bool hidden = false;
    bool startWithSession = true;
    /** <summary>Whether hiding also hides Plasma's own desktop icons. False when absent.</summary> */
    bool hideDesktopIcons = false;
    /** <summary>Plasma panel ids hidden with the rest, in the file's order. Empty when absent.</summary> */
    QList<uint> hidePanels;
    /** <summary>Whether the program looks on GitHub once a day for a new version. True when absent.</summary> */
    bool checkForUpdates = true;
    /** <summary>The version passed over with "Not this version", as "major.minor.build", or empty for none.</summary> */
    QString skippedUpdate;
    /** <summary>The General section's look, fully set: a key absent from the file takes Appearance::systemDefaults.</summary> */
    Appearance defaults = Appearance::systemDefaults();
    QString error;

    bool operator==(const SettingsData &) const = default;
};

/**
 * <summary>Reads, writes and watches one settings file for one box model.</summary>
 * <remarks>
 * Attach once. From then on every change the model reports is written to
 * the file after a short pause (saveDelayMs) so a drag does not write on
 * every pointer move, and a change to the file from outside is read back
 * after coalesceMs and applied to the model as a whole: all boxes replaced,
 * options updated, unless the file says exactly what the model already
 * holds, in which case nothing is touched. The instance's own writes are
 * told apart from the user's by content: the bytes last written are kept
 * and a file that still holds them is not a change, until the file is next
 * read back, so a hand edit that is undone is applied too. If the file goes
 * missing it is written again on the next change. The watcher covers the
 * file's folder as well as the file, because editors replace a file rather
 * than write into it. Destroying the instance writes any pending save.
 * </remarks>
 */
class BoxSettings : public QObject
{
    Q_OBJECT
    /** <summary>Absolute path of the file in use.</summary> */
    Q_PROPERTY(QString path READ path CONSTANT)
    /** <summary>Whether every box is hidden (the toggle command). Saved on change.</summary> */
    Q_PROPERTY(bool hidden READ hidden WRITE setHidden NOTIFY hiddenChanged)
    /** <summary>Whether the program starts with the session. Saved on change.</summary> */
    Q_PROPERTY(bool startWithSession READ startWithSession WRITE setStartWithSession NOTIFY startWithSessionChanged)
    /** <summary>Whether hiding also hides Plasma's desktop icons. Saved on change.</summary> */
    Q_PROPERTY(bool hideDesktopIcons READ hideDesktopIcons WRITE setHideDesktopIcons NOTIFY hideDesktopIconsChanged)
    /** <summary>Plasma panel ids hidden with the rest, as numbers in a list for QML. Saved on change.</summary> */
    Q_PROPERTY(QVariantList hidePanels READ hidePanelsVariant WRITE setHidePanelsVariant NOTIFY hidePanelsChanged)
    /** <summary>Whether the program looks on GitHub once a day for a new version. Saved on change.</summary> */
    Q_PROPERTY(bool checkForUpdates READ checkForUpdates WRITE setCheckForUpdates NOTIFY checkForUpdatesChanged)
    /** <summary>The version passed over with "Not this version", as "major.minor.build", or empty for none. Saved on change.</summary> */
    Q_PROPERTY(QString skippedUpdate READ skippedUpdate WRITE setSkippedUpdate NOTIFY skippedUpdateChanged)
    /** <summary>Icon size from the file. Read only in milestone 1: changing it needs a hand edit.</summary> */
    Q_PROPERTY(int iconSize READ iconSize NOTIFY iconSizeChanged)
    /** <summary>The last error reading or writing the file, or empty. Shown by the UI.</summary> */
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    /** <summary>Milliseconds to wait after a change on disk before reloading. Default 200.</summary> */
    Q_PROPERTY(int coalesceMs READ coalesceMs WRITE setCoalesceMs NOTIFY coalesceMsChanged)
    /** <summary>Milliseconds a model change waits before the file is written, so a drag writes once. Default 200; 0 writes on the next event loop turn.</summary> */
    Q_PROPERTY(int saveDelayMs READ saveDelayMs WRITE setSaveDelayMs NOTIFY saveDelayMsChanged)

public:
    /**
     * <summary>Creates the settings for one file without reading it; attach does that.</summary>
     * <param name="path">Absolute path of the file. Need not exist yet.</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit BoxSettings(const QString &path, QObject *parent = nullptr);
    /** <summary>Writes a pending save before going, so the last drag is never lost at quit.</summary> */
    ~BoxSettings() override;

    /**
     * <summary>The file the program should use.</summary>
     * <returns>The value of DRAGGABLES_SETTINGS_FILE if set and not empty, otherwise draggablesrc under the draggables folder of the user's config location.</returns>
     */
    static QString defaultPath();

    /**
     * <summary>Reads a settings file.</summary>
     * <param name="path">Absolute path.</param>
     * <returns>
     * The data, with error empty on a clean read. A file that does not exist
     * reads as the defaults with no boxes and no error. A file QSettings
     * cannot parse, or any box group missing folder or title, or with x, y,
     * width, height, rolled or titleAtBottom that do not parse as a whole number or a bool,
     * or a General value of the wrong kind, gives error set, no boxes and
     * default options. Groups are read in numeric order of their suffix;
     * gaps in the numbering are fine. An iconSize outside 16 to 256 is an
     * error. Keys not listed are ignored.
     * </returns>
     */
    static SettingsData load(const QString &path);

    /**
     * <summary>Writes a settings file, replacing what was there.</summary>
     * <param name="path">Absolute path. Missing folders on the way are created.</param>
     * <param name="data">What to write; its error field is ignored.</param>
     * <param name="error">Receives a sentence on failure, or is left alone.</param>
     * <returns>True when the file was written and flushed.</returns>
     * <remarks>Writes Box1 to BoxN for data.boxes in order, so a file that held more boxes before has the extra groups removed.</remarks>
     */
    static bool save(const QString &path, const SettingsData &data, QString *error = nullptr);

    /**
     * <summary>A folder for a new box, under Draggables in the user's home, named after the title.</summary>
     * <param name="title">The box title. Slashes become spaces; an empty or blank title becomes "Box".</param>
     * <returns>The absolute path of a folder that now exists, with a numbered suffix if the name was taken; empty if it could not be created.</returns>
     */
    static QString newBoxFolder(const QString &title);

    /**
     * <summary>A folder for a new box under a chosen base folder, by the same naming rule as newBoxFolder.</summary>
     * <param name="base">Absolute path of the folder to create it in; created if missing.</param>
     * <param name="title">The box title, treated as in newBoxFolder.</param>
     * <returns>The new folder's absolute path, or empty if it could not be created.</returns>
     */
    static QString newBoxFolderUnder(const QString &base, const QString &title);

    /** <summary>Where this instance makes folders for new boxes: Draggables in the home folder unless main.cpp points the demo elsewhere.</summary> */
    Q_PROPERTY(QString boxFolderBase READ boxFolderBase WRITE setBoxFolderBase NOTIFY boxFolderBaseChanged)
    QString boxFolderBase() const { return m_boxFolderBase; }
    void setBoxFolderBase(const QString &base);

    /**
     * <summary>Makes a folder for a new box under boxFolderBase, for QML.</summary>
     * <param name="title">The box title.</param>
     * <returns>As newBoxFolderUnder.</returns>
     */
    Q_INVOKABLE QString createBoxFolder(const QString &title) const;

    QString path() const { return m_path; }
    bool hidden() const { return m_hidden; }
    void setHidden(bool hidden);
    bool startWithSession() const { return m_startWithSession; }
    void setStartWithSession(bool on);
    /** <summary>Whether hiding also hides Plasma's desktop icons.</summary> */
    bool hideDesktopIcons() const { return m_hideDesktopIcons; }
    /** <summary>Sets hideDesktopIcons and saves at once, as setHidden does; no change, no signal and no save.</summary> */
    void setHideDesktopIcons(bool on);
    /** <summary>The panel ids hidden with the rest, in the order they were added.</summary> */
    QList<uint> hidePanels() const { return m_hidePanels; }
    /** <summary>Sets hidePanels exactly as given, duplicates and order kept, and saves at once; no change, no signal and no save.</summary> */
    void setHidePanels(const QList<uint> &ids);
    /** <summary>hidePanels as a list of numbers for QML.</summary> */
    QVariantList hidePanelsVariant() const;
    /** <summary>Sets hidePanels from QML; entries that are not whole numbers from 1 up are dropped.</summary> */
    void setHidePanelsVariant(const QVariantList &ids);
    /**
     * <summary>Ticks or unticks one panel, for the settings window.</summary>
     * <param name="id">The panel id.</param>
     * <param name="on">True adds it at the end if absent; false removes every occurrence.</param>
     */
    Q_INVOKABLE void setPanelHidden(uint id, bool on);
    /** <summary>Whether the program looks on GitHub once a day for a new version.</summary> */
    bool checkForUpdates() const { return m_checkForUpdates; }
    /** <summary>Sets checkForUpdates and saves at once, as setHidden does; no change, no signal and no save.</summary> */
    void setCheckForUpdates(bool on);
    /** <summary>The version passed over, as "major.minor.build", or empty for none.</summary> */
    QString skippedUpdate() const { return m_skippedUpdate; }
    /**
     * <summary>Sets the version passed over and saves at once; no change, no signal and no save.</summary>
     * <param name="version">A version, with or without a leading "v". Empty text, or text that does not read as a version, clears it.</param>
     */
    void setSkippedUpdate(const QString &version);
    int iconSize() const { return m_iconSize; }
    QString lastError() const { return m_lastError; }
    int coalesceMs() const { return m_coalesceMs; }
    void setCoalesceMs(int ms);
    int saveDelayMs() const { return m_saveDelayMs; }
    void setSaveDelayMs(int ms);

    /**
     * <summary>Loads the file into the model and starts following both.</summary>
     * <param name="model">The model to fill and then keep in step. Not owned.</param>
     * <returns>True on a clean read. False when the file was malformed: lastError is set, the model is left empty, and the file is left as it is until the next change in the program.</returns>
     * <remarks>Call once. The model's existing boxes are replaced by the file's.</remarks>
     */
    bool attach(BoxListModel *model);

    /**
     * <summary>Reads the file again now and applies it to the model.</summary>
     * <returns>True on a clean read, as attach.</returns>
     */
    Q_INVOKABLE bool reload();

    /**
     * <summary>Writes the model and options to the file now, cancelling any pending delayed save.</summary>
     * <returns>True when written. On failure lastError is set.</returns>
     * <remarks>If the last read of the file failed, the file is renamed aside first so the hand edit survives.</remarks>
     */
    Q_INVOKABLE bool save();

Q_SIGNALS:
    void hiddenChanged();
    void startWithSessionChanged();
    /** <summary>hideDesktopIcons changed, from the program or a hand edit of the file.</summary> */
    void hideDesktopIconsChanged();
    /** <summary>hidePanels changed, from the program or a hand edit of the file.</summary> */
    void hidePanelsChanged();
    /** <summary>checkForUpdates changed, from the program or a hand edit of the file.</summary> */
    void checkForUpdatesChanged();
    /** <summary>skippedUpdate changed, from the program or a hand edit of the file.</summary> */
    void skippedUpdateChanged();
    void iconSizeChanged();
    void lastErrorChanged();
    void coalesceMsChanged();
    void saveDelayMsChanged();
    void boxFolderBaseChanged();
    /** <summary>The file was read and applied, by attach or after a change on disk.</summary> */
    void reloaded();
    /** <summary>The file was written.</summary> */
    void saved();

private:
    /** <summary>Applies loaded data to the model and the options, without saving.</summary> */
    void apply(const SettingsData &data);
    /** <summary>Points the watcher at the file and its folder.</summary> */
    void rewatch();
    /** <summary>Starts the reload timer, unless the file still holds exactly what this instance last wrote.</summary> */
    void onDiskChanged();
    /** <summary>Starts or restarts the delayed save after a model change.</summary> */
    void scheduleSave();
    /** <summary>Whether the file's contents equal the model and options as they stand, ignoring box ids.</summary> */
    bool sameAsCurrent(const SettingsData &data) const;
    void setLastError(const QString &error);

    QString m_path;
    BoxListModel *m_model = nullptr;
    bool m_hidden = false;
    bool m_startWithSession = true;
    bool m_hideDesktopIcons = false;
    QList<uint> m_hidePanels;
    /** <summary>The checkForUpdates property.</summary> */
    bool m_checkForUpdates = true;
    /** <summary>The skippedUpdate property.</summary> */
    QString m_skippedUpdate;
    int m_iconSize = 48;
    QString m_lastError;
    QString m_boxFolderBase;
    int m_coalesceMs = 200;
    int m_saveDelayMs = 200;
    /** <summary>True while a loaded file is being pushed into the model, so the model's change signals do not write it straight back.</summary> */
    bool m_applying = false;
    /** <summary>True when the last read failed, so the next save renames the malformed file aside before writing.</summary> */
    bool m_loadFailed = false;
    /** <summary>The bytes of the file as this instance last wrote them, to recognise its own writes. Empty once the file has been read back, until the next save.</summary> */
    QByteArray m_lastWritten;
    QFileSystemWatcher m_watcher;
    QTimer m_reloadTimer;
    QTimer m_saveTimer;
};
