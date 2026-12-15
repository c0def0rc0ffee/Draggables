/**
 * <summary>
 * The file operations a box performs on the user's files: move and copy into
 * a folder, move to the wastebasket, open, show in the file manager, and
 * start a drag of one file from a box.
 * Every failure comes back as a message, never silently, and nothing here
 * deletes anything permanently.
 * </summary>
 * <remarks>
 * Qt Core and Gui only, no Quick, so tests/tst_fileops.cpp drives the file
 * system operations against a temporary folder tree. The wastebasket, the
 * two open calls and the platform drag itself (startDrag) are checked by
 * hand (PLAN.md section 7), because they reach the real desktop; the drag's
 * data and the own drag details are tested. Rules, from PLAN.md sections 5.4 and 5.5: a move
 * that the file system refuses (across devices, for example) falls back to
 * copy then remove, and the source is removed only after the whole copy
 * succeeded; a name clash gets a numbered suffix and never overwrites; a
 * remote URL is refused with a message; the wastebasket is the desktop's
 * own. Since 29th November 2026 a drop from outside is a move too (PLAN.md
 * section 11.2), so copyToFolder is reached only through copyInto. The
 * instance methods report through the failed signal so QML can show the
 * message; the static functions return the same Result so tests
 * need no signal spy.
 * </remarks>
 */
#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QImage>
#include <QPointer>
#include <QUrl>
#include <QVariant>

class QDrag;
class QMimeData;

/**
 * <summary>What one operation did.</summary>
 * <remarks>
 * ok is true when the operation completed. path is the resulting path of
 * the file (the new location after a move or copy, the original after an
 * open), or empty when there is none. message is empty on success and a
 * complete sentence for a person on failure, naming the file by its name
 * and never by its full path, so it can be shown or logged anywhere.
 * </remarks>
 */
struct FileOpResult
{
    bool ok = false;
    QString path;
    QString message;

    bool operator==(const FileOpResult &) const = default;
};

/**
 * <summary>File operations with failure reporting, for the boxes.</summary>
 * <remarks>
 * The static functions do the work and are what the tests cover. The
 * Q_INVOKABLE methods wrap them for QML: each emits failed with the message
 * when ok is false and returns ok. dropUrls handles a whole drop in one
 * call so one message covers a mixed drop. Paths are local file paths;
 * URLs arrive only in dropUrls, which converts the local ones and refuses
 * the rest.
 *
 * Drags from a box are started here, not in QML (PLAN.md section 13,
 * phase 16, drag crash of 30/11/2026). The QDrag and its data are children
 * of this object, which lives as long as the program, so a file icon
 * destroyed mid drag cannot take the drag's data with it while Wayland is
 * still reading it. The last finished drag is kept until the next one ends,
 * because the compositor can still ask a finished drag's source for its
 * data; after a drop into this program, though, Qt's Wayland layer deletes
 * the drag itself (found in the drag rework review, 30/11/2026), so the
 * keeping covers drops elsewhere only. A drag whose button is already up
 * when its queued start runs is not started at all. While one of our drags runs, its file and mark are kept here, so a
 * drop on another box reads them from memory: reading them back through
 * Wayland would wait on this same process, which is busy in the drag.
 * </remarks>
 */
class FileOps : public QObject
{
    Q_OBJECT
    /** <summary>True while a drag started by startDrag is under way, from the call until the platform drag ends.</summary> */
    Q_PROPERTY(bool dragging READ dragging NOTIFY draggingChanged)

public:
    /**
     * <summary>Creates the helper.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit FileOps(QObject *parent = nullptr);

    /**
     * <summary>A name for a new entry in a folder that clashes with nothing already there.</summary>
     * <param name="folder">Absolute path of the folder.</param>
     * <param name="name">Wanted name.</param>
     * <returns>
     * name itself if the folder has no entry of that name. Otherwise the
     * first of "stem (2).suffix", "stem (3).suffix" and so on that is free,
     * where the suffix is everything after the last full stop in name and
     * the stem is the rest; a name with no full stop, or one that starts
     * with its only full stop, has no suffix and becomes "name (2)". A
     * clash is tested with the file system's own case rules by asking
     * whether the entry exists, and a dangling symbolic link counts as a
     * clash so it is never written through or replaced.
     * </returns>
     */
    static QString uniqueName(const QString &folder, const QString &name);

    /**
     * <summary>Moves a file or folder into a folder, keeping its name or taking a unique one.</summary>
     * <param name="source">Absolute path of the file or folder to move.</param>
     * <param name="destinationFolder">Absolute path of the folder to move it into.</param>
     * <returns>
     * ok with the new path on success. ok with path equal to source, and
     * nothing done, when source already lies directly in destinationFolder.
     * A failure when source does not exist, destinationFolder is not a
     * folder, destinationFolder is source itself or inside it (compared by
     * canonical path, so a symbolic link back into source is caught; a source
     * that is itself a link is refused only when the destination's path runs
     * through it, wherever it points), or the file
     * system refused and the copy fallback failed too. On a fallback failure
     * the source is left in place and any partial copy is removed.
     * </returns>
     * <remarks>Tries a rename first; when that fails, moveByCopy does the rest. A symbolic link always arrives as a link, across file systems too.</remarks>
     */
    static FileOpResult moveToFolder(const QString &source, const QString &destinationFolder);

    /**
     * <summary>Copies a file or folder into a folder, keeping its name or taking a unique one.</summary>
     * <param name="source">Absolute path of the file or folder to copy.</param>
     * <param name="destinationFolder">Absolute path of the folder to copy it into.</param>
     * <returns>ok with the new path, which is never source. Fails as moveToFolder does, except that a source already in the folder is copied under a unique name.</returns>
     * <remarks>A folder is copied recursively, hidden entries included, and each folder keeps its permissions. Symbolic links are recreated as links with the same target, never followed.</remarks>
     */
    static FileOpResult copyToFolder(const QString &source, const QString &destinationFolder);

    /**
     * <summary>The copy then remove path a move falls back to, on its own so it can be tested without two file systems.</summary>
     * <param name="source">Absolute path of the file or folder.</param>
     * <param name="destination">Absolute path the entry should end up at; its parent must exist and it must not.</param>
     * <returns>ok with destination on success. On any failure during the copy the partial destination is removed, the source is untouched, and the message says what failed.</returns>
     * <remarks>Files and folders keep their permissions; times and other attributes are not carried across.</remarks>
     */
    static FileOpResult moveByCopy(const QString &source, const QString &destination);

    /**
     * <summary>Moves a file or folder to the desktop's wastebasket.</summary>
     * <param name="path">Absolute path.</param>
     * <returns>ok with the path inside the wastebasket, or a failure message. Never removes anything permanently: if the desktop has no wastebasket for this location, that is a failure.</returns>
     */
    static FileOpResult moveToWastebasket(const QString &path);

    /**
     * <summary>Opens a file or folder with the desktop's default application.</summary>
     * <param name="path">Absolute path.</param>
     * <returns>ok with path once the desktop accepted the request, or a failure message.</returns>
     */
    static FileOpResult open(const QString &path);

    /**
     * <summary>Opens the folder that holds the entry in the file manager.</summary>
     * <param name="path">Absolute path of the entry.</param>
     * <returns>ok with the folder's path, or a failure message.</returns>
     * <remarks>Opens the folder rather than selecting the entry; selecting needs a file manager specific interface that is not in milestone 1.</remarks>
     */
    static FileOpResult openContainingFolder(const QString &path);

    /**
     * <summary>Whether a dropped URL is a local file this program will act on.</summary>
     * <param name="url">Any URL.</param>
     * <returns>True only for a file URL with a non empty local path.</returns>
     */
    static bool isLocal(const QUrl &url);

    /**
     * <summary>The file URL for a local path, encoded for a text/uri-list.</summary>
     * <param name="path">Absolute local path.</param>
     * <returns>A fully percent encoded file URL, so a space in the path does not split the list at the receiver (learnt in phase 0).</returns>
     */
    Q_INVOKABLE static QString localFileUrl(const QString &path);

    /**
     * <summary>The local path a file URL names, for QML, which has no QUrl::toLocalFile.</summary>
     * <param name="url">A URL, usually from a folder dialog.</param>
     * <returns>The local path, or an empty string for a URL that is not a local file.</returns>
     */
    Q_INVOKABLE static QString localPath(const QUrl &url);

    /**
     * <summary>The private mark a drag from a box carries, naming this process and the box.</summary>
     * <param name="boxId">The box the file is dragged from.</param>
     * <returns>The process id and the box id joined by a colon, so a drag from another running instance is not mistaken for one of ours.</returns>
     */
    Q_INVOKABLE static QString dragMark(int boxId);

    /**
     * <summary>Whether a drag mark came from this process.</summary>
     * <param name="mark">The mark read from the drop.</param>
     * <returns>True when it starts with this process's id and a colon.</returns>
     */
    Q_INVOKABLE static bool isOwnDragMark(const QString &mark);

    /**
     * <summary>The data a drag of one file from a box carries.</summary>
     * <param name="path">Absolute path of the file.</param>
     * <param name="boxId">The box it is dragged from.</param>
     * <returns>A new QMimeData, owned by the caller, with the file's URL as text/uri-list and dragMark(boxId) as application/x-draggables-box.</returns>
     */
    static QMimeData *dragMimeData(const QString &path, int boxId);

    /**
     * <summary>Starts a platform drag of one file from a box, on the next turn of the event loop.</summary>
     * <param name="path">Absolute path of the file.</param>
     * <param name="boxId">The box it is dragged from.</param>
     * <param name="image">A QImage of the icon to show under the pointer, or an empty value for the platform's default.</param>
     * <remarks>Returns at once; the drag runs from this object's own event, not inside the caller's handler, so the caller may be destroyed while it runs. If the left button is up by then, nothing starts and dragging goes back to false. The icon image may still be missing on a very quick drag, since the icon grabs it a frame after the press; the drag then shows the platform's default. Copy and move are offered with copy proposed, so a file manager receiving the drop copies and never removes the file from the box. Ignored while a drag is already under way.</remarks>
     */
    Q_INVOKABLE void startDrag(const QString &path, int boxId, const QVariant &image);

    /** <summary>Whether a drag started here is under way.</summary> */
    bool dragging() const { return m_dragging; }

    /**
     * <summary>The file of the drag under way, for a drop on another box.</summary>
     * <returns>The file's URL in a one entry list, or an empty list when no drag of ours is under way.</returns>
     */
    Q_INVOKABLE QList<QUrl> ownDragUrls() const;

    /**
     * <summary>The mark of the drag under way, for a drop on another box.</summary>
     * <returns>dragMark of the box the drag came from, or empty when no drag of ours is under way.</returns>
     */
    Q_INVOKABLE QString ownDragMark() const;

    /**
     * <summary>Marks a drag as under way without starting a platform drag, so the tests can check what a drop would read.</summary>
     * <param name="path">The file, as startDrag takes it.</param>
     * <param name="boxId">The box, as startDrag takes it.</param>
     * <remarks>For tests only; the program never calls it. endDragForTest undoes it.</remarks>
     */
    void beginDragForTest(const QString &path, int boxId);
    /** <summary>Ends what beginDragForTest began, as the end of a platform drag would. For tests only; the program never calls it.</summary> */
    void endDragForTest();

    /**
     * <summary>Moves an entry into a folder for QML, reporting through failed.</summary>
     * <param name="source">Absolute path of the entry.</param>
     * <param name="destinationFolder">Absolute path of the folder.</param>
     * <returns>True when moved; false after failed was emitted with the reason.</returns>
     * <see cref="moveToFolder"/>
     */
    Q_INVOKABLE bool moveInto(const QString &source, const QString &destinationFolder);
    /**
     * <summary>Copies an entry into a folder for QML, reporting through failed.</summary>
     * <param name="source">Absolute path of the entry.</param>
     * <param name="destinationFolder">Absolute path of the folder.</param>
     * <returns>True when copied; false after failed was emitted with the reason.</returns>
     * <see cref="copyToFolder"/>
     */
    Q_INVOKABLE bool copyInto(const QString &source, const QString &destinationFolder);
    /**
     * <summary>Moves an entry to the desktop's wastebasket for QML, reporting through failed.</summary>
     * <param name="path">Absolute path of the entry.</param>
     * <returns>True when it is in the wastebasket; false after failed was emitted. The entry is never removed any other way.</returns>
     * <see cref="moveToWastebasket"/>
     */
    Q_INVOKABLE bool wastebasket(const QString &path);
    /**
     * <summary>Opens an entry with the default application for QML, reporting through failed.</summary>
     * <param name="path">Absolute path of the entry.</param>
     * <returns>True once the desktop accepted the request; false after failed was emitted.</returns>
     * <see cref="open"/>
     */
    Q_INVOKABLE bool openPath(const QString &path);
    /**
     * <summary>Opens the entry's folder in the file manager for QML, reporting through failed.</summary>
     * <param name="path">Absolute path of the entry.</param>
     * <returns>True once the desktop accepted the request; false after failed was emitted.</returns>
     * <see cref="openContainingFolder"/>
     */
    Q_INVOKABLE bool showInFolder(const QString &path);

    /**
     * <summary>Handles everything dropped on a box in one go.</summary>
     * <param name="urls">The dropped URLs.</param>
     * <param name="destinationFolder">The box's folder.</param>
     * <param name="move">True to move the local files in, false to copy them.</param>
     * <returns>How many entries were moved or copied.</returns>
     * <remarks>
     * Local URLs are handled one by one with moveToFolder or copyToFolder;
     * each failure is its own failed signal. Remote URLs are counted and
     * refused together with one failed message saying how many were left
     * alone. An empty list does nothing and emits nothing.
     * </remarks>
     */
    Q_INVOKABLE int dropUrls(const QList<QUrl> &urls, const QString &destinationFolder, bool move);

Q_SIGNALS:
    /**
     * <summary>An operation did not complete.</summary>
     * <param name="message">A sentence for a person, as FileOpResult::message.</param>
     */
    void failed(const QString &message);
    /** <summary>dragging changed: a drag was started or has ended.</summary> */
    void draggingChanged();

private:
    /** <summary>Emits failed when the result is not ok and returns ok.</summary> */
    bool report(const FileOpResult &result);
    /** <summary>Runs the platform drag startDrag queued, blocking in the platform's drag loop until it ends.</summary> */
    void execDrag();
    /** <summary>Sets the drag details and dragging, signalling on a change.</summary> */
    void setDrag(bool dragging, const QString &path, int boxId);

    /** <summary>Backs the dragging property.</summary> */
    bool m_dragging = false;
    /** <summary>The file of the drag under way, or empty.</summary> */
    QString m_dragPath;
    /** <summary>The box of the drag under way.</summary> */
    int m_dragBoxId = 0;
    /** <summary>The image startDrag was given, until execDrag uses it.</summary> */
    QImage m_dragImage;
    /** <summary>The last finished drag, kept alive until the next one ends, since the compositor can still ask its source for data; Qt may delete it sooner after a drop into this program, which the QPointer notices.</summary> */
    QPointer<QDrag> m_lastDrag;
};
