/**
 * <summary>
 * One folder's files as a list model, kept current by a file system
 * watcher. A box body is a view of this: one row per entry, folders first,
 * then files, each sorted by name.
 * </summary>
 * <remarks>
 * Qt Core and Gui only, no Quick, so tests/tst_foldermodel.cpp drives it
 * against a temporary folder with no display. The listing rule is a static
 * function so the tests can check it without a watcher: hidden entries
 * (names starting with a full stop) are left out, "." and ".." never
 * appear, folders come before files, and within each group names are
 * ordered case insensitively, with a case sensitive comparison breaking
 * ties so the order is total. Symbolic links are listed as what they point
 * at; a broken link is listed as a file. A refresh replaces the whole list
 * (model reset) rather than diffing it: a desktop folder holds dozens of
 * entries, not thousands, and a reset is the simplest thing that is right.
 * PLAN.md section 5.4 is the specification.
 * </remarks>
 */
#pragma once

#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QList>
#include <QString>
#include <QTimer>

/**
 * <summary>One entry of a folder as the model shows it.</summary>
 * <remarks>
 * iconName is the icon theme name for the entry's MIME type, as the
 * installed theme spells it (for example "text-plain" or "inode-directory"),
 * so QML can ask the theme for it; it is never a file path. mimeType is the
 * MIME type name, "inode/directory" for a folder.
 * </remarks>
 */
struct FolderEntry
{
    /** <summary>Bare file name, no directory part.</summary> */
    QString name;
    /** <summary>Absolute path of the entry.</summary> */
    QString path;
    bool isDir = false;
    QString mimeType;
    QString iconName;

    bool operator==(const FolderEntry &) const = default;
};

/**
 * <summary>List model of one folder's entries that follows the folder as it changes.</summary>
 * <remarks>
 * Set folder and the model lists it at once. Afterwards a change reported by
 * the watcher starts (or restarts) a timer of coalesceMs, and the list is
 * rebuilt once when the timer fires, so a burst of changes such as a copy
 * of twenty files causes one refresh, not twenty. The watcher covers the
 * folder and its parent, so a folder that is removed flips missing to true
 * and empties the list, and one that is created again at the same path is
 * picked up and listed. While missing is true the model has no rows. An
 * empty folder path is treated as missing. Every rebuild, including the
 * first, emits refreshed after the reset so a caller can count them.
 * </remarks>
 */
class FolderModel : public QAbstractListModel
{
    Q_OBJECT
    /** <summary>Absolute path of the folder shown. Setting it relists at once.</summary> */
    Q_PROPERTY(QString folder READ folder WRITE setFolder NOTIFY folderChanged)
    /** <summary>True when the folder path is empty, does not exist or is not a folder. The model is empty while this is true.</summary> */
    Q_PROPERTY(bool missing READ missing NOTIFY missingChanged)
    /** <summary>Number of entries listed.</summary> */
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    /** <summary>Milliseconds a refresh waits after the last reported change, to coalesce bursts. Default 150. Tests set it low.</summary> */
    Q_PROPERTY(int coalesceMs READ coalesceMs WRITE setCoalesceMs NOTIFY coalesceMsChanged)
    /** <summary>While true, watcher changes are noted but the list is not rebuilt; the rebuild runs when it goes false again. Nothing sets it since 30/11/2026: it was set by a box while one of its files was dragged, until the drag moved into FileOps, where a rebuild of the box can no longer harm it (PLAN.md section 13, phase 16).</summary> */
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)

public:
    /** <summary>Model roles, from Qt::UserRole + 1, mapped by roleNames to the QML names name, path, isDir, mimeType and iconName.</summary> */
    enum Roles {
        NameRole = Qt::UserRole + 1,
        PathRole,
        IsDirRole,
        MimeTypeRole,
        IconNameRole,
    };

    /**
     * <summary>Creates a model with no folder; missing is true and there are no rows until setFolder.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit FolderModel(QObject *parent = nullptr);

    QString folder() const { return m_folder; }
    /**
     * <summary>Points the model at a folder and lists it at once.</summary>
     * <param name="folder">Absolute path. A relative path is made absolute against the current directory; an empty string means no folder.</param>
     * <remarks>Setting the same path again does nothing. The watcher is moved to the new folder and its parent.</remarks>
     */
    void setFolder(const QString &folder);

    bool missing() const { return m_missing; }
    bool paused() const { return m_paused; }
    /**
     * <summary>Holds or releases refreshes.</summary>
     * <param name="paused">True to hold. Releasing runs a refresh at once if any change arrived while held.</param>
     */
    void setPaused(bool paused);
    int coalesceMs() const { return m_coalesceMs; }
    /**
     * <summary>Changes the coalescing delay for later changes.</summary>
     * <param name="ms">Milliseconds, treated as at least 0. Zero refreshes on the next event loop turn, still once per burst within that turn.</param>
     */
    void setCoalesceMs(int ms);

    /** <summary>Number of entries for the root; zero for any child index, as a flat list has none.</summary> */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    /**
     * <summary>One role of one entry.</summary>
     * <returns>The value, or an invalid QVariant for a row outside the list or a role not in Roles.</returns>
     */
    QVariant data(const QModelIndex &index, int role) const override;
    /** <summary>Maps each Roles value to the QML name listed on the enum.</summary> */
    QHash<int, QByteArray> roleNames() const override;

    /** <summary>The entries as listed, in model order, for tests and the report.</summary> */
    const QList<FolderEntry> &entries() const { return m_entries; }

    /**
     * <summary>Rebuilds the list now, without waiting for the watcher.</summary>
     * <remarks>Cancels any pending coalesced refresh. Emits refreshed, and missingChanged if that flipped.</remarks>
     */
    Q_INVOKABLE void refresh();

    /**
     * <summary>Opens one entry with the desktop's default application for its type.</summary>
     * <param name="row">Model row.</param>
     * <returns>False for a row outside the list or when the desktop refused the request; true when it was handed over.</returns>
     * <remarks>A folder opens in the file manager. Nothing is read or changed here; the desktop does the work.</remarks>
     */
    Q_INVOKABLE bool open(int row);

    /**
     * <summary>The listing rule on its own: what the model would show for a folder, in order.</summary>
     * <param name="folder">Absolute path of a folder.</param>
     * <returns>The entries, hidden ones excluded, folders first, each group sorted by name as the class remarks say. Empty for a missing path or one that is not a folder.</returns>
     */
    static QList<FolderEntry> listFolder(const QString &folder);

    /**
     * <summary>The order two entries take in a listing.</summary>
     * <param name="a">First entry.</param>
     * <param name="b">Second entry.</param>
     * <returns>True when a comes before b: a folder before a file, otherwise a case insensitive name comparison, then a case sensitive one.</returns>
     */
    static bool entryLessThan(const FolderEntry &a, const FolderEntry &b);

Q_SIGNALS:
    void folderChanged();
    void missingChanged();
    void countChanged();
    void coalesceMsChanged();
    void pausedChanged();
    /** <summary>The list was rebuilt. Emitted once per rebuild, after the reset, however many changes led to it.</summary> */
    void refreshed();

private:
    /** <summary>Points the watcher at the folder and its parent, dropping whatever it watched before.</summary> */
    void rewatch();
    /** <summary>Starts or restarts the coalescing timer.</summary> */
    void scheduleRefresh();

    QString m_folder;
    bool m_missing = true;
    bool m_paused = false;
    bool m_refreshPending = false;
    int m_coalesceMs = 150;
    QList<FolderEntry> m_entries;
    QFileSystemWatcher m_watcher;
    QTimer m_timer;
};
