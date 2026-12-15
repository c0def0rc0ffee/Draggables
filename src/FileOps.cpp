/**
 * <summary>Implementation of FileOps.</summary>
 * <remarks>
 * QFile::rename already falls back to copy and remove for a single file
 * across devices, but not for a folder, so moveToFolder tries QDir::rename
 * (which renames either kind within one file system) and then moveByCopy
 * for whatever that refused. A symbolic link is the exception: QFile::rename
 * would replace a link with a copy of the file it points at when the move
 * crosses devices, so a link goes through renameLink. The recursive copy walks with QDirIterator
 * including hidden entries and system files, because a folder the user
 * drags is expected to arrive whole. Messages name entries by file name
 * only, so a message can be shown in a log or a screenshot without leaking
 * where the user keeps things.
 * </remarks>
 */
#include "FileOps.h"

#include <QCoreApplication>
#include <QDrag>
#include <QGuiApplication>
#include <QMimeData>
#include <QPixmap>
#include <QTimer>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

#include <cstdio>
#include <fcntl.h>

namespace
{
/** <summary>A failed result carrying only its message.</summary> */
FileOpResult failure(const QString &message)
{
    FileOpResult r;
    r.ok = false;
    r.message = message;
    return r;
}

/** <summary>A successful result carrying the resulting path.</summary> */
FileOpResult success(const QString &path)
{
    FileOpResult r;
    r.ok = true;
    r.path = path;
    return r;
}

/**
 * <summary>Whether candidate lies inside folder, or is folder itself.</summary>
 * <param name="folder">Absolute path of the folder.</param>
 * <param name="candidate">Absolute path to test.</param>
 * <returns>True when candidate, after cleanPath, equals folder or starts with folder and a slash.</returns>
 * <remarks>Textual only: symbolic links are not resolved, so a link into the folder from elsewhere is not caught. The callers pass paths from the same folder tree, where that is enough.</remarks>
 */
bool isSameOrInside(const QString &folder, const QString &candidate)
{
    // Canonical paths where they exist, so a symbolic link that points back
    // into the folder is caught; cleanPath for anything that does not exist.
    const auto canonical = [](const QString &path) {
        const QString c = QFileInfo(path).canonicalFilePath();
        return c.isEmpty() ? QDir::cleanPath(path) : c;
    };
    const QString a = canonical(folder);
    const QString b = canonical(candidate);
    return b == a || b.startsWith(a + QLatin1Char('/'));
}

/**
 * <summary>Whether putting an entry in a folder would put it inside itself.</summary>
 * <param name="info">The entry.</param>
 * <param name="destinationFolder">Path of the folder it is to go in.</param>
 * <returns>For a real folder, isSameOrInside. For a link, true only when the destination's own path runs through the link. False for a file.</returns>
 * <remarks>A link is moved and copied as a link, never followed, so where it points does not matter: a link to the home folder may go in any folder under it.</remarks>
 */
bool goesIntoItself(const QFileInfo &info, const QString &destinationFolder)
{
    if (info.isSymLink()) {
        const QString link = info.absoluteFilePath();
        const QString folder = QDir::cleanPath(QFileInfo(destinationFolder).absoluteFilePath());
        return folder == link || folder.startsWith(link + QLatin1Char('/'));
    }
    return info.isDir() && isSameOrInside(info.absoluteFilePath(), destinationFolder);
}

/**
 * <summary>Renames a symbolic link within one file system, and does nothing else.</summary>
 * <param name="link">Absolute path of the link.</param>
 * <param name="target">Absolute path it should have.</param>
 * <returns>True when renamed. False when refused, across devices for example, with nothing changed.</returns>
 * <remarks>RENAME_NOREPLACE, so an entry that has appeared at target is never written over. A file system without it refuses, and the caller's fallback recreates the link.</remarks>
 */
bool renameLink(const QString &link, const QString &target)
{
    return ::renameat2(AT_FDCWD, QFile::encodeName(link).constData(), AT_FDCWD, QFile::encodeName(target).constData(), RENAME_NOREPLACE) == 0;
}

/**
 * <summary>Whether anything, a dangling symbolic link included, sits at a path.</summary>
 * <param name="path">Absolute path.</param>
 * <returns>True when exists() or isSymLink() is true; exists() alone follows links and reports a dangling one as free.</returns>
 */
bool occupied(const QString &path)
{
    const QFileInfo info(path);
    return info.exists() || info.isSymLink();
}

/**
 * <summary>Copies a file or a whole folder tree to a path that does not exist yet.</summary>
 * <param name="source">Absolute path of the file or folder to copy.</param>
 * <param name="destination">Absolute path to create; its parent must exist.</param>
 * <param name="made">Set to true once a folder has been created, and never to false. After a failure, only then is there anything of ours at destination to remove: a file or link that fails leaves nothing, and a folder that could not be created is someone else's, put there since the caller looked.</param>
 * <returns>Empty on success, otherwise the message for the first failure.</returns>
 * <remarks>Recurses into folders, hidden entries included, and stops at the first failure, leaving whatever was copied so far for the caller to remove. Every folder is made open to the owner alone, so nothing in it can be read by others while the copy runs and a failed copy can always be removed; copyFolderPermissions gives them their own permissions once the whole copy has succeeded. A symbolic link is recreated as a link with the same target text, never followed, so a link to a large folder does not become a copy of it and a loop cannot form.</remarks>
 */
QString copyTree(const QString &source, const QString &destination, bool *made)
{
    const QFileInfo info(source);
    if (info.isSymLink()) {
        if (!QFile::link(info.readSymLink(), destination)) {
            return QStringLiteral("Could not recreate the link \"%1\".").arg(info.fileName());
        }
        return {};
    }
    if (!info.isDir()) {
        if (!QFile::copy(source, destination)) {
            return QStringLiteral("Could not copy \"%1\".").arg(info.fileName());
        }
        return {};
    }
    if (!QDir().mkdir(destination, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner)) {
        return QStringLiteral("Could not create the folder \"%1\".").arg(info.fileName());
    }
    *made = true;
    QDirIterator it(source, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
    while (it.hasNext()) {
        const QFileInfo entry(it.next());
        const QString message = copyTree(entry.absoluteFilePath(), destination + QLatin1Char('/') + entry.fileName(), made);
        if (!message.isEmpty()) {
            return message;
        }
    }
    return {};
}

/**
 * <summary>Gives every folder of a finished copy the permissions of the folder it was copied from.</summary>
 * <param name="source">Absolute path of the entry that was copied; anything but a real folder needs nothing.</param>
 * <param name="destination">Absolute path of its copy.</param>
 * <remarks>Deepest folders first, since a folder that may not be entered would shut out the ones inside it. Files already have theirs from QFile::copy, and links have none. A file system that keeps no permissions refuses the change; that is not a failure, as it is not for a file.</remarks>
 */
void copyFolderPermissions(const QString &source, const QString &destination)
{
    const QFileInfo info(source);
    if (info.isSymLink() || !info.isDir()) {
        return;
    }
    QDirIterator it(source, QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden | QDir::NoSymLinks);
    while (it.hasNext()) {
        const QFileInfo entry(it.next());
        copyFolderPermissions(entry.absoluteFilePath(), destination + QLatin1Char('/') + entry.fileName());
    }
    QFile::setPermissions(destination, info.permissions());
}

/**
 * <summary>Removes a file or folder tree that this program created moments ago, or the source of a move whose copy succeeded.</summary>
 * <param name="path">Absolute path of the file or folder.</param>
 * <returns>True when it is gone.</returns>
 * <remarks>Used only to undo a partial copy or to finish a move; never on anything else. A symbolic link to a folder is removed as the link, not followed.</remarks>
 */
bool removeTree(const QString &path)
{
    const QFileInfo info(path);
    if (info.isDir() && !info.isSymLink()) {
        return QDir(path).removeRecursively();
    }
    return QFile::remove(path);
}
} // namespace

FileOps::FileOps(QObject *parent)
    : QObject(parent)
{
}

QString FileOps::uniqueName(const QString &folder, const QString &name)
{
    const QDir dir(folder);
    if (!occupied(dir.filePath(name))) {
        return name;
    }
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    QString stem = name;
    QString suffix;
    if (dot > 0) {
        stem = name.left(dot);
        suffix = name.mid(dot);
    }
    for (int n = 2;; ++n) {
        const QString candidate = QStringLiteral("%1 (%2)%3").arg(stem).arg(n).arg(suffix);
        if (!occupied(dir.filePath(candidate))) {
            return candidate;
        }
    }
}

FileOpResult FileOps::moveToFolder(const QString &source, const QString &destinationFolder)
{
    // cleanPath strips a trailing slash, which would otherwise leave fileName empty.
    const QFileInfo info(QDir::cleanPath(source));
    if (!info.exists() && !info.isSymLink()) {
        return failure(QStringLiteral("\"%1\" no longer exists.").arg(info.fileName()));
    }
    if (!QFileInfo(destinationFolder).isDir()) {
        return failure(QStringLiteral("The destination folder for \"%1\" is missing.").arg(info.fileName()));
    }
    if (goesIntoItself(info, destinationFolder)) {
        return failure(QStringLiteral("\"%1\" cannot be moved into itself.").arg(info.fileName()));
    }
    const QString destDir = QFileInfo(destinationFolder).absoluteFilePath();
    // Canonical on both sides, so a link to the folder the entry is already
    // in counts as the same folder and nothing is duplicated.
    if (QFileInfo(info.absolutePath()).canonicalFilePath() == QFileInfo(destDir).canonicalFilePath()) {
        return success(info.absoluteFilePath());
    }
    const QString target = destDir + QLatin1Char('/') + uniqueName(destDir, info.fileName());
    if (info.isSymLink() ? renameLink(info.absoluteFilePath(), target) : QDir().rename(info.absoluteFilePath(), target)) {
        return success(target);
    }
    const FileOpResult fallback = moveByCopy(info.absoluteFilePath(), target);
    if (!fallback.ok) {
        return failure(QStringLiteral("\"%1\" could not be moved there. %2").arg(info.fileName(), fallback.message));
    }
    return fallback;
}

FileOpResult FileOps::copyToFolder(const QString &source, const QString &destinationFolder)
{
    const QFileInfo info(QDir::cleanPath(source));
    if (!info.exists() && !info.isSymLink()) {
        return failure(QStringLiteral("\"%1\" no longer exists.").arg(info.fileName()));
    }
    if (!QFileInfo(destinationFolder).isDir()) {
        return failure(QStringLiteral("The destination folder for \"%1\" is missing.").arg(info.fileName()));
    }
    if (goesIntoItself(info, destinationFolder)) {
        return failure(QStringLiteral("\"%1\" cannot be copied into itself.").arg(info.fileName()));
    }
    const QString destDir = QFileInfo(destinationFolder).absoluteFilePath();
    const QString target = destDir + QLatin1Char('/') + uniqueName(destDir, info.fileName());
    bool made = false;
    const QString message = copyTree(info.absoluteFilePath(), target, &made);
    if (!message.isEmpty()) {
        if (made) {
            removeTree(target);
        }
        return failure(message);
    }
    copyFolderPermissions(info.absoluteFilePath(), target);
    return success(target);
}

FileOpResult FileOps::moveByCopy(const QString &source, const QString &destination)
{
    const QFileInfo info(source);
    if (!info.exists() && !info.isSymLink()) {
        return failure(QStringLiteral("\"%1\" no longer exists.").arg(info.fileName()));
    }
    const QFileInfo dest(destination);
    if (occupied(destination)) {
        return failure(QStringLiteral("Something named \"%1\" is already there.").arg(dest.fileName()));
    }
    if (!QFileInfo(dest.absolutePath()).isDir()) {
        return failure(QStringLiteral("The destination folder for \"%1\" is missing.").arg(info.fileName()));
    }
    bool made = false;
    const QString message = copyTree(info.absoluteFilePath(), destination, &made);
    if (!message.isEmpty()) {
        if (made) {
            removeTree(destination);
        }
        return failure(message);
    }
    copyFolderPermissions(info.absoluteFilePath(), destination);
    if (!removeTree(info.absoluteFilePath())) {
        return failure(QStringLiteral("\"%1\" was copied in full, but some of the original could not be removed and is still there.").arg(info.fileName()));
    }
    return success(destination);
}

FileOpResult FileOps::moveToWastebasket(const QString &path)
{
    QFile file(path);
    // occupied rather than exists, so a broken link that a box lists can
    // still be sent to the wastebasket.
    if (!occupied(path)) {
        return failure(QStringLiteral("\"%1\" no longer exists.").arg(QFileInfo(path).fileName()));
    }
    if (!file.moveToTrash()) {
        return failure(QStringLiteral("\"%1\" could not be moved to the wastebasket.").arg(QFileInfo(path).fileName()));
    }
    // After moveToTrash, fileName is the path inside the wastebasket.
    return success(file.fileName());
}

FileOpResult FileOps::open(const QString &path)
{
    const QFileInfo info(path);
    if (path.isEmpty() || !info.exists()) {
        return failure(QStringLiteral("\"%1\" no longer exists.").arg(info.fileName()));
    }
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(info.absoluteFilePath()))) {
        return failure(QStringLiteral("No application opened \"%1\".").arg(info.fileName()));
    }
    return success(info.absoluteFilePath());
}

FileOpResult FileOps::openContainingFolder(const QString &path)
{
    const QFileInfo info(path);
    if (path.isEmpty() || !info.exists()) {
        return failure(QStringLiteral("\"%1\" no longer exists.").arg(info.fileName()));
    }
    const QString folder = info.absolutePath();
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(folder))) {
        return failure(QStringLiteral("The file manager did not open the folder of \"%1\".").arg(info.fileName()));
    }
    return success(folder);
}

QString FileOps::localFileUrl(const QString &path)
{
    return QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
}

QString FileOps::localPath(const QUrl &url)
{
    return isLocal(url) ? url.toLocalFile() : QString();
}

QString FileOps::dragMark(int boxId)
{
    return QStringLiteral("%1:%2").arg(QCoreApplication::applicationPid()).arg(boxId);
}

bool FileOps::isOwnDragMark(const QString &mark)
{
    return mark.startsWith(QStringLiteral("%1:").arg(QCoreApplication::applicationPid()));
}

QMimeData *FileOps::dragMimeData(const QString &path, int boxId)
{
    auto *data = new QMimeData;
    data->setUrls({QUrl::fromLocalFile(path)});
    data->setData(QStringLiteral("application/x-draggables-box"), dragMark(boxId).toUtf8());
    return data;
}

void FileOps::startDrag(const QString &path, int boxId, const QVariant &image)
{
    if (m_dragging || path.isEmpty()) {
        return;
    }
    m_dragImage = image.value<QImage>();
    setDrag(true, path, boxId);
    QTimer::singleShot(0, this, &FileOps::execDrag);
}

void FileOps::execDrag()
{
    // The button may already be up by the time this queued call runs (a quick
    // flick); a drag started then can fail without the platform ever ending
    // it, which would leave dragging stuck and every later drag ignored.
    if (!(QGuiApplication::mouseButtons() & Qt::LeftButton)) {
        m_dragImage = QImage();
        setDrag(false, QString(), 0);
        return;
    }
    auto *drag = new QDrag(this);
    drag->setMimeData(dragMimeData(m_dragPath, m_dragBoxId));
    if (!m_dragImage.isNull()) {
        drag->setPixmap(QPixmap::fromImage(m_dragImage));
        drag->setHotSpot(QPoint(m_dragImage.width() / 2, m_dragImage.height() / 2));
    }
    m_dragImage = QImage();
    drag->exec(Qt::CopyAction | Qt::MoveAction, Qt::CopyAction);
    // Keep this drag until the next one ends; the one before goes now.
    if (m_lastDrag) {
        m_lastDrag->deleteLater();
    }
    m_lastDrag = drag;
    setDrag(false, QString(), 0);
}

QList<QUrl> FileOps::ownDragUrls() const
{
    return m_dragging ? QList<QUrl>{QUrl::fromLocalFile(m_dragPath)} : QList<QUrl>{};
}

QString FileOps::ownDragMark() const
{
    return m_dragging ? dragMark(m_dragBoxId) : QString();
}

void FileOps::beginDragForTest(const QString &path, int boxId)
{
    setDrag(true, path, boxId);
}

void FileOps::endDragForTest()
{
    setDrag(false, QString(), 0);
}

void FileOps::setDrag(bool dragging, const QString &path, int boxId)
{
    m_dragPath = path;
    m_dragBoxId = boxId;
    if (dragging != m_dragging) {
        m_dragging = dragging;
        Q_EMIT draggingChanged();
    }
}

bool FileOps::isLocal(const QUrl &url)
{
    return url.isValid() && url.isLocalFile() && !url.toLocalFile().isEmpty();
}

bool FileOps::moveInto(const QString &source, const QString &destinationFolder)
{
    return report(moveToFolder(source, destinationFolder));
}

bool FileOps::copyInto(const QString &source, const QString &destinationFolder)
{
    return report(copyToFolder(source, destinationFolder));
}

bool FileOps::wastebasket(const QString &path)
{
    return report(moveToWastebasket(path));
}

bool FileOps::openPath(const QString &path)
{
    return report(open(path));
}

bool FileOps::showInFolder(const QString &path)
{
    return report(openContainingFolder(path));
}

int FileOps::dropUrls(const QList<QUrl> &urls, const QString &destinationFolder, bool move)
{
    int done = 0;
    int remote = 0;
    for (const QUrl &url : urls) {
        if (!isLocal(url)) {
            ++remote;
            continue;
        }
        const QString path = url.toLocalFile();
        if (report(move ? moveToFolder(path, destinationFolder) : copyToFolder(path, destinationFolder))) {
            ++done;
        }
    }
    if (remote > 0) {
        Q_EMIT failed(remote == 1 ? QStringLiteral("1 item was not a local file and was left alone.")
                                  : QStringLiteral("%1 items were not local files and were left alone.").arg(remote));
    }
    return done;
}

bool FileOps::report(const FileOpResult &result)
{
    if (!result.ok) {
        Q_EMIT failed(result.message);
    }
    return result.ok;
}
