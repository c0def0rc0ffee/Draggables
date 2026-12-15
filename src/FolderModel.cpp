/**
 * <summary>Implementation of FolderModel.</summary>
 * <remarks>
 * QFileSystemWatcher forgets a path once it is removed, so rewatch() runs
 * at the start of every refresh and adds back whatever now exists of the
 * folder and its parent. It runs before the folder is read, not after, so a
 * change that comes while it is being read is reported and read next time. The parent watch is what notices the folder itself being
 * removed or created. MIME types come from QMimeDatabase, matched on the
 * content as well as the name so a file without a suffix still gets a
 * sensible icon; a folder is always "inode/directory" without asking.
 * </remarks>
 */
#include "FolderModel.h"

#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QUrl>

#include <algorithm>

FolderModel::FolderModel(QObject *parent)
    : QAbstractListModel(parent)
{
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &FolderModel::refresh);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { scheduleRefresh(); });
}

void FolderModel::setFolder(const QString &folder)
{
    const QString absolute = folder.isEmpty() ? QString() : QFileInfo(folder).absoluteFilePath();
    if (absolute == m_folder) {
        return;
    }
    m_folder = absolute;
    Q_EMIT folderChanged();
    refresh();
}

void FolderModel::setPaused(bool paused)
{
    if (paused == m_paused) {
        return;
    }
    m_paused = paused;
    Q_EMIT pausedChanged();
    if (!m_paused && m_refreshPending) {
        refresh();
    }
}

void FolderModel::setCoalesceMs(int ms)
{
    ms = std::max(0, ms);
    if (ms == m_coalesceMs) {
        return;
    }
    m_coalesceMs = ms;
    Q_EMIT coalesceMsChanged();
}

int FolderModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

QVariant FolderModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size()) {
        return {};
    }
    const FolderEntry &e = m_entries.at(index.row());
    switch (role) {
    case NameRole:
        return e.name;
    case PathRole:
        return e.path;
    case IsDirRole:
        return e.isDir;
    case MimeTypeRole:
        return e.mimeType;
    case IconNameRole:
        return e.iconName;
    default:
        return {};
    }
}

QHash<int, QByteArray> FolderModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {PathRole, "path"},
        {IsDirRole, "isDir"},
        {MimeTypeRole, "mimeType"},
        {IconNameRole, "iconName"},
    };
}

void FolderModel::refresh()
{
    m_timer.stop();
    if (m_paused) {
        m_refreshPending = true;
        return;
    }
    m_refreshPending = false;
    rewatch();
    const bool nowMissing = m_folder.isEmpty() || !QFileInfo(m_folder).isDir();
    const int oldCount = m_entries.size();

    beginResetModel();
    m_entries = nowMissing ? QList<FolderEntry>() : listFolder(m_folder);
    endResetModel();

    if (nowMissing != m_missing) {
        m_missing = nowMissing;
        Q_EMIT missingChanged();
    }
    if (oldCount != m_entries.size()) {
        Q_EMIT countChanged();
    }
    Q_EMIT refreshed();
}

bool FolderModel::open(int row)
{
    if (row < 0 || row >= m_entries.size()) {
        return false;
    }
    return QDesktopServices::openUrl(QUrl::fromLocalFile(m_entries.at(row).path));
}

QList<FolderEntry> FolderModel::listFolder(const QString &folder)
{
    QList<FolderEntry> entries;
    const QFileInfo folderInfo(folder);
    if (folder.isEmpty() || !folderInfo.isDir()) {
        return entries;
    }

    QMimeDatabase mimeDb;
    QDirIterator it(folderInfo.absoluteFilePath(), QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System);
    while (it.hasNext()) {
        const QFileInfo info(it.next());
        if (info.fileName().startsWith(QLatin1Char('.'))) {
            continue;
        }
        FolderEntry e;
        e.name = info.fileName();
        e.path = info.absoluteFilePath();
        e.isDir = info.isDir();
        if (e.isDir) {
            e.mimeType = QStringLiteral("inode/directory");
            e.iconName = QStringLiteral("inode-directory");
        } else {
            const QMimeType type = mimeDb.mimeTypeForFile(info, QMimeDatabase::MatchDefault);
            e.mimeType = type.name();
            e.iconName = type.iconName();
            if (e.iconName.isEmpty()) {
                e.iconName = type.genericIconName();
            }
            if (e.iconName.isEmpty()) {
                e.iconName = QStringLiteral("unknown");
            }
        }
        entries.append(e);
    }
    std::sort(entries.begin(), entries.end(), entryLessThan);
    return entries;
}

bool FolderModel::entryLessThan(const FolderEntry &a, const FolderEntry &b)
{
    if (a.isDir != b.isDir) {
        return a.isDir;
    }
    const int ci = QString::compare(a.name, b.name, Qt::CaseInsensitive);
    if (ci != 0) {
        return ci < 0;
    }
    return QString::compare(a.name, b.name, Qt::CaseSensitive) < 0;
}

void FolderModel::rewatch()
{
    const QStringList old = m_watcher.directories();
    if (!old.isEmpty()) {
        m_watcher.removePaths(old);
    }
    if (m_folder.isEmpty()) {
        return;
    }
    QStringList paths;
    if (QFileInfo(m_folder).isDir()) {
        paths << m_folder;
    }
    const QString parent = QFileInfo(m_folder).absolutePath();
    if (parent != m_folder && QFileInfo(parent).isDir()) {
        paths << parent;
    }
    if (!paths.isEmpty()) {
        m_watcher.addPaths(paths);
    }
}

void FolderModel::scheduleRefresh()
{
    m_timer.start(m_coalesceMs);
}
