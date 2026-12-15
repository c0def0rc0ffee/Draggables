/**
 * <summary>Implementation of BoxSettings.</summary>
 * <remarks>
 * Loading is strict on purpose: a value that does not parse makes the whole
 * file an error, because a half applied file would move or lose boxes
 * without the user knowing which. Saving goes through QSettings with the
 * groups cleared first, so removed boxes do not linger as stale groups.
 * Telling our own writes from the user's edits: the watcher fires for both,
 * so the bytes written are kept and a changed file that still equals them
 * is ours. That holds however late the event arrives and never swallows a
 * real edit, which a timer would. The bytes are forgotten as soon as the file
 * is read back, so an edit undone to exactly what was last written still
 * counts as a change.
 * </remarks>
 */
#include "BoxSettings.h"
#include "UpdateRules.h"
#include <cmath>
#include <limits>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>

namespace
{
/**
 * <summary>A value as one string, whatever QSettings made of it.</summary>
 * <remarks>A value with a comma is read by QSettings as a string list; joining it back with commas gives the text the user typed.</remarks>
 */
QString str(const QVariant &v)
{
    if (v.typeId() == QMetaType::QStringList) {
        return v.toStringList().join(QLatin1Char(','));
    }
    return v.toString();
}

/** <summary>Reads a whole number, failing on anything else, an empty value included.</summary> */
bool readInt(const QSettings &s, const QString &key, int &out)
{
    const QVariant v = s.value(key);
    if (!v.isValid()) {
        return false;
    }
    bool ok = false;
    const int n = str(v).trimmed().toInt(&ok);
    if (ok) {
        out = n;
    }
    return ok;
}

/** <summary>Reads true or false (case insensitive), failing on anything else.</summary> */
bool readBool(const QSettings &s, const QString &key, bool &out)
{
    const QVariant v = s.value(key);
    if (!v.isValid()) {
        return false;
    }
    const QString t = str(v).trimmed().toLower();
    if (t == QStringLiteral("true") || t == QStringLiteral("1")) {
        out = true;
        return true;
    }
    if (t == QStringLiteral("false") || t == QStringLiteral("0")) {
        out = false;
        return true;
    }
    return false;
}

/**
 * <summary>Reads the eleven optional look keys of the current group into an Appearance.</summary>
 * <param name="s">Settings positioned in the group.</param>
 * <param name="out">Receives the fields present; absent keys leave the field unset.</param>
 * <param name="error">Receives a sentence for the first value of the wrong kind.</param>
 * <returns>False on the first bad value.</returns>
 * <remarks>Empty text for a colour or the family is unset, not an error, so a hand edit can blank a value to fall back.</remarks>
 */
bool readLook(const QSettings &s, Appearance &out, QString &error)
{
    static const QRegularExpression colour(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    const auto readColour = [&](const QString &key, QString &field) {
        if (!s.contains(key)) {
            return true;
        }
        const QString t = str(s.value(key)).trimmed();
        if (t.isEmpty()) {
            return true;
        }
        if (!colour.match(t).hasMatch()) {
            error = QStringLiteral("The settings file has a %1 that is not a colour of the form #rrggbb.").arg(key);
            return false;
        }
        field = t;
        return true;
    };
    const auto readOpacity = [&](const QString &key, double &field) {
        if (!s.contains(key)) {
            return true;
        }
        bool ok = false;
        const double v = str(s.value(key)).trimmed().toDouble(&ok);
        if (!ok || v < 0 || v > 1) {
            error = QStringLiteral("The settings file has a %1 that is not a number from 0 to 1.").arg(key);
            return false;
        }
        field = v;
        return true;
    };
    // A whole number within a range; anything else is an error naming the range.
    const auto readWhole = [&](const QString &key, int low, int high, int &field) {
        if (!s.contains(key)) {
            return true;
        }
        int v = 0;
        if (!readInt(s, key, v) || v < low || v > high) {
            error = QStringLiteral("The settings file has a %1 that is not a whole number from %2 to %3.").arg(key).arg(low).arg(high);
            return false;
        }
        field = v;
        return true;
    };
    if (!readColour(QStringLiteral("bodyColour"), out.bodyColour) || !readColour(QStringLiteral("titleColour"), out.titleColour)
        || !readOpacity(QStringLiteral("bodyOpacity"), out.bodyOpacity) || !readOpacity(QStringLiteral("titleOpacity"), out.titleOpacity)
        || !readColour(QStringLiteral("borderColour"), out.borderColour) || !readOpacity(QStringLiteral("borderOpacity"), out.borderOpacity)
        || !readWhole(QStringLiteral("borderWidth"), 0, 8, out.borderWidth) || !readWhole(QStringLiteral("titleHeight"), 24, 96, out.titleHeight)) {
        return false;
    }
    if (s.contains(QStringLiteral("fontFamily"))) {
        out.fontFamily = str(s.value(QStringLiteral("fontFamily"))).trimmed();
    }
    if (s.contains(QStringLiteral("fontSize"))) {
        int size = 0;
        if (!readInt(s, QStringLiteral("fontSize"), size) || size < 6 || size > 72) {
            error = QStringLiteral("The settings file has a fontSize that is not a whole number from 6 to 72.");
            return false;
        }
        out.fontSize = size;
    }
    if (s.contains(QStringLiteral("fontBold"))) {
        bool bold = false;
        if (!readBool(s, QStringLiteral("fontBold"), bold)) {
            error = QStringLiteral("The settings file has a fontBold value that is not true or false.");
            return false;
        }
        out.fontBold = bold ? 1 : 0;
    }
    return true;
}

/**
 * <summary>Writes the set fields of a look into the current group, removing the keys of unset ones.</summary>
 * <param name="s">Settings positioned in the group.</param>
 * <param name="look">The look to write.</param>
 */
void writeLook(QSettings &s, const Appearance &look)
{
    const auto put = [&s](const QString &key, const QVariant &value, bool set) {
        if (set) {
            s.setValue(key, value);
        } else {
            s.remove(key);
        }
    };
    put(QStringLiteral("bodyColour"), look.bodyColour, !look.bodyColour.isEmpty());
    put(QStringLiteral("bodyOpacity"), look.bodyOpacity, look.bodyOpacity >= 0);
    put(QStringLiteral("titleColour"), look.titleColour, !look.titleColour.isEmpty());
    put(QStringLiteral("titleOpacity"), look.titleOpacity, look.titleOpacity >= 0);
    put(QStringLiteral("fontFamily"), look.fontFamily, !look.fontFamily.isEmpty());
    put(QStringLiteral("fontSize"), look.fontSize, look.fontSize > 0);
    put(QStringLiteral("fontBold"), look.fontBold == 1, look.fontBold >= 0);
    put(QStringLiteral("borderColour"), look.borderColour, !look.borderColour.isEmpty());
    put(QStringLiteral("borderOpacity"), look.borderOpacity, look.borderOpacity >= 0);
    put(QStringLiteral("borderWidth"), look.borderWidth, look.borderWidth >= 0);
    put(QStringLiteral("titleHeight"), look.titleHeight, look.titleHeight > 0);
}

/** <summary>Default data carrying only an error message.</summary> */
SettingsData errorData(const QString &message)
{
    SettingsData d;
    d.error = message;
    return d;
}
} // namespace

BoxSettings::BoxSettings(const QString &path, QObject *parent)
    : QObject(parent)
    , m_path(QFileInfo(path).absoluteFilePath())
{
    m_reloadTimer.setSingleShot(true);
    connect(&m_reloadTimer, &QTimer::timeout, this, [this] { reload(); });
    m_saveTimer.setSingleShot(true);
    connect(&m_saveTimer, &QTimer::timeout, this, [this] { save(); });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, [this] { onDiskChanged(); });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this] { onDiskChanged(); });
}

BoxSettings::~BoxSettings()
{
    if (m_saveTimer.isActive()) {
        save();
    }
}

QString BoxSettings::defaultPath()
{
    const QByteArray env = qgetenv("DRAGGABLES_SETTINGS_FILE");
    if (!env.trimmed().isEmpty()) {
        return QString::fromLocal8Bit(env);
    }
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/draggables/draggablesrc");
}

SettingsData BoxSettings::load(const QString &path)
{
    SettingsData data;
    if (!QFileInfo::exists(path)) {
        return data;
    }
    QSettings s(path, QSettings::IniFormat);
    if (s.status() != QSettings::NoError) {
        return errorData(QStringLiteral("The settings file could not be read as settings."));
    }

    // QSettings keeps the keys of the INI [General] section at the root, not
    // in a group called General, so they are read without beginGroup.
    if (s.contains(QStringLiteral("iconSize"))) {
        if (!readInt(s, QStringLiteral("iconSize"), data.iconSize) || data.iconSize < 16 || data.iconSize > 256) {
            return errorData(QStringLiteral("The settings file has an iconSize that is not a whole number from 16 to 256."));
        }
    }
    if (s.contains(QStringLiteral("hidden")) && !readBool(s, QStringLiteral("hidden"), data.hidden)) {
        return errorData(QStringLiteral("The settings file has a hidden value that is not true or false."));
    }
    if (s.contains(QStringLiteral("startWithSession")) && !readBool(s, QStringLiteral("startWithSession"), data.startWithSession)) {
        return errorData(QStringLiteral("The settings file has a startWithSession value that is not true or false."));
    }
    if (s.contains(QStringLiteral("hideDesktopIcons")) && !readBool(s, QStringLiteral("hideDesktopIcons"), data.hideDesktopIcons)) {
        return errorData(QStringLiteral("The settings file has a hideDesktopIcons value that is not true or false."));
    }
    if (s.contains(QStringLiteral("checkForUpdates")) && !readBool(s, QStringLiteral("checkForUpdates"), data.checkForUpdates)) {
        return errorData(QStringLiteral("The settings file has a checkForUpdates value that is not true or false."));
    }
    // Never an error: a value that is not a version reads as none (PLAN.md
    // section 17.6), since the program wrote it and a person rarely will.
    data.skippedUpdate = Draggables::UpdateRules::parseVersion(str(s.value(QStringLiteral("skippedUpdate")))).toString();
    if (s.contains(QStringLiteral("hidePanels"))) {
        // Whole numbers from 1 up, separated by spaces: digits only, so a sign,
        // a comma or a letter is an error rather than a guess.
        static const QRegularExpression digits(QStringLiteral("^[0-9]+$"));
        const QStringList parts = str(s.value(QStringLiteral("hidePanels"))).split(QLatin1Char(' '), Qt::SkipEmptyParts);
        for (const QString &part : parts) {
            bool ok = digits.match(part).hasMatch();
            const uint id = ok ? part.toUInt(&ok) : 0;
            if (!ok || id == 0) {
                return errorData(QStringLiteral("The settings file has a hidePanels value that is not panel numbers separated by spaces."));
            }
            data.hidePanels.append(id);
        }
    }
    {
        Appearance general;
        QString lookError;
        if (!readLook(s, general, lookError)) {
            return errorData(lookError);
        }
        data.defaults = general.resolved(Appearance::systemDefaults());
    }

    // Box groups, in numeric order of their suffix.
    QList<QPair<int, QString>> groups;
    static const QRegularExpression boxGroup(QStringLiteral("^Box(\\d+)$"));
    for (const QString &g : s.childGroups()) {
        const QRegularExpressionMatch m = boxGroup.match(g);
        if (m.hasMatch()) {
            groups.append({m.captured(1).toInt(), g});
        }
    }
    std::sort(groups.begin(), groups.end(), [](const auto &a, const auto &b) { return a.first < b.first; });

    for (const auto &[number, group] : groups) {
        s.beginGroup(group);
        Box box;
        box.folder = str(s.value(QStringLiteral("folder")));
        box.title = str(s.value(QStringLiteral("title")));
        int x = 0, y = 0, w = 0, h = 0;
        bool rolled = false;
        bool titleAtBottom = false;
        QString lookError;
        if (!readLook(s, box.look, lookError)) {
            s.endGroup();
            return errorData(lookError);
        }
        const bool ok = !box.folder.isEmpty() && s.contains(QStringLiteral("title"))
            && readInt(s, QStringLiteral("x"), x) && readInt(s, QStringLiteral("y"), y)
            && readInt(s, QStringLiteral("width"), w) && readInt(s, QStringLiteral("height"), h)
            && (!s.contains(QStringLiteral("rolled")) || readBool(s, QStringLiteral("rolled"), rolled))
            && (!s.contains(QStringLiteral("titleAtBottom")) || readBool(s, QStringLiteral("titleAtBottom"), titleAtBottom));
        s.endGroup();
        if (!ok) {
            return errorData(QStringLiteral("The settings file's group [%1] is incomplete or has a value of the wrong kind.").arg(group));
        }
        box.rect = QRect(x, y, w, h);
        box.rolled = rolled;
        box.titleAtBottom = titleAtBottom;
        data.boxes.append(box);
    }
    return data;
}

bool BoxSettings::save(const QString &path, const SettingsData &data, QString *error)
{
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath())) {
        if (error) {
            *error = QStringLiteral("The folder for the settings file could not be created.");
        }
        return false;
    }
    {
        QSettings s(path, QSettings::IniFormat);
        s.clear();
        // Root keys land in the [General] section of the file.
        s.setValue(QStringLiteral("iconSize"), data.iconSize);
        s.setValue(QStringLiteral("hidden"), data.hidden);
        s.setValue(QStringLiteral("startWithSession"), data.startWithSession);
        s.setValue(QStringLiteral("hideDesktopIcons"), data.hideDesktopIcons);
        s.setValue(QStringLiteral("checkForUpdates"), data.checkForUpdates);
        // Written only while a version is held, and only as a version.
        const QString skipped = Draggables::UpdateRules::parseVersion(data.skippedUpdate).toString();
        if (!skipped.isEmpty()) {
            s.setValue(QStringLiteral("skippedUpdate"), skipped);
        }
        {
            QStringList ids;
            for (const uint id : data.hidePanels) {
                ids.append(QString::number(id));
            }
            s.setValue(QStringLiteral("hidePanels"), ids.join(QLatin1Char(' ')));
        }
        writeLook(s, data.defaults);
        int n = 1;
        for (const Box &box : data.boxes) {
            s.beginGroup(QStringLiteral("Box%1").arg(n++));
            s.setValue(QStringLiteral("folder"), box.folder);
            s.setValue(QStringLiteral("title"), box.title);
            s.setValue(QStringLiteral("x"), box.rect.x());
            s.setValue(QStringLiteral("y"), box.rect.y());
            s.setValue(QStringLiteral("width"), box.rect.width());
            s.setValue(QStringLiteral("height"), box.rect.height());
            s.setValue(QStringLiteral("rolled"), box.rolled);
            s.setValue(QStringLiteral("titleAtBottom"), box.titleAtBottom);
            writeLook(s, box.look);
            s.endGroup();
        }
        s.sync();
        if (s.status() != QSettings::NoError) {
            if (error) {
                *error = QStringLiteral("The settings file could not be written.");
            }
            return false;
        }
    }
    return QFileInfo::exists(path);
}

QString BoxSettings::newBoxFolder(const QString &title)
{
    return newBoxFolderUnder(QDir::homePath() + QStringLiteral("/Draggables"), title);
}

QString BoxSettings::newBoxFolderUnder(const QString &base, const QString &title)
{
    QString name = title.trimmed();
    name.replace(QLatin1Char('/'), QLatin1Char(' '));
    name = name.trimmed();
    if (name.isEmpty()) {
        name = QStringLiteral("Box");
    }
    if (!QDir().mkpath(base)) {
        return {};
    }
    QString candidate = name;
    for (int n = 2; QFileInfo::exists(base + QLatin1Char('/') + candidate) || QFileInfo(base + QLatin1Char('/') + candidate).isSymLink(); ++n) {
        candidate = QStringLiteral("%1 (%2)").arg(name).arg(n);
    }
    const QString path = base + QLatin1Char('/') + candidate;
    return QDir().mkpath(path) ? path : QString();
}

void BoxSettings::setBoxFolderBase(const QString &base)
{
    if (base == m_boxFolderBase) {
        return;
    }
    m_boxFolderBase = base;
    Q_EMIT boxFolderBaseChanged();
}

QString BoxSettings::createBoxFolder(const QString &title) const
{
    return newBoxFolderUnder(m_boxFolderBase.isEmpty() ? QDir::homePath() + QStringLiteral("/Draggables") : m_boxFolderBase, title);
}

void BoxSettings::setHidden(bool hidden)
{
    if (hidden == m_hidden) {
        return;
    }
    m_hidden = hidden;
    Q_EMIT hiddenChanged();
    save();
}

void BoxSettings::setStartWithSession(bool on)
{
    if (on == m_startWithSession) {
        return;
    }
    m_startWithSession = on;
    Q_EMIT startWithSessionChanged();
    save();
}

void BoxSettings::setHideDesktopIcons(bool on)
{
    if (on == m_hideDesktopIcons) {
        return;
    }
    m_hideDesktopIcons = on;
    Q_EMIT hideDesktopIconsChanged();
    save();
}

void BoxSettings::setCheckForUpdates(bool on)
{
    if (on == m_checkForUpdates) {
        return;
    }
    m_checkForUpdates = on;
    Q_EMIT checkForUpdatesChanged();
    save();
}

void BoxSettings::setSkippedUpdate(const QString &version)
{
    const QString tidy = Draggables::UpdateRules::parseVersion(version).toString();
    if (tidy == m_skippedUpdate) {
        return;
    }
    m_skippedUpdate = tidy;
    Q_EMIT skippedUpdateChanged();
    save();
}

void BoxSettings::setHidePanels(const QList<uint> &ids)
{
    if (ids == m_hidePanels) {
        return;
    }
    m_hidePanels = ids;
    Q_EMIT hidePanelsChanged();
    save();
}

QVariantList BoxSettings::hidePanelsVariant() const
{
    QVariantList list;
    for (const uint id : m_hidePanels) {
        list.append(id);
    }
    return list;
}

void BoxSettings::setHidePanelsVariant(const QVariantList &ids)
{
    QList<uint> list;
    for (const QVariant &v : ids) {
        // A whole number from 1 up, whether QML hands over an int, a double or text.
        bool ok = false;
        const double d = v.toDouble(&ok);
        if (ok && d >= 1 && d == std::floor(d) && d <= double(std::numeric_limits<uint>::max())) {
            list.append(static_cast<uint>(d));
        }
    }
    setHidePanels(list);
}

void BoxSettings::setPanelHidden(uint id, bool on)
{
    QList<uint> list = m_hidePanels;
    if (on) {
        if (!list.contains(id)) {
            list.append(id);
        }
    } else {
        list.removeAll(id);
    }
    setHidePanels(list);
}

void BoxSettings::setCoalesceMs(int ms)
{
    ms = std::max(0, ms);
    if (ms == m_coalesceMs) {
        return;
    }
    m_coalesceMs = ms;
    Q_EMIT coalesceMsChanged();
}

void BoxSettings::setSaveDelayMs(int ms)
{
    ms = std::max(0, ms);
    if (ms == m_saveDelayMs) {
        return;
    }
    m_saveDelayMs = ms;
    Q_EMIT saveDelayMsChanged();
}

bool BoxSettings::attach(BoxListModel *model)
{
    m_model = model;
    const auto saveUnlessApplying = [this] {
        if (!m_applying) {
            scheduleSave();
        }
    };
    connect(m_model, &BoxListModel::rectsChanged, this, saveUnlessApplying);
    connect(m_model, &BoxListModel::titlesChanged, this, saveUnlessApplying);
    connect(m_model, &BoxListModel::foldersChanged, this, saveUnlessApplying);
    connect(m_model, &BoxListModel::orderChanged, this, saveUnlessApplying);
    connect(m_model, &BoxListModel::looksChanged, this, saveUnlessApplying);
    // Always applied and signalled on attach, even for an empty or missing
    // file, so the caller sees one reloaded; the shortcut for an unchanged
    // file belongs to later reloads only.
    const SettingsData data = load(m_path);
    apply(data);
    rewatch();
    Q_EMIT reloaded();
    return data.error.isEmpty();
}

bool BoxSettings::reload()
{
    // From here the model follows what is read, not what was last written. If
    // the bytes were kept, undoing a hand edit would look like our own write
    // and be ignored, and the next save would write over the undone file.
    m_lastWritten.clear();
    const SettingsData data = load(m_path);
    if (data.error.isEmpty() && sameAsCurrent(data)) {
        // A file that says what the model already holds: nothing to redo,
        // so no reset, no flicker and no interrupted drag.
        m_loadFailed = false;
        setLastError(QString());
        rewatch();
        return true;
    }
    apply(data);
    rewatch();
    Q_EMIT reloaded();
    return data.error.isEmpty();
}

bool BoxSettings::sameAsCurrent(const SettingsData &data) const
{
    if (!m_model || data.hidden != m_hidden || data.startWithSession != m_startWithSession || data.iconSize != m_iconSize
        || data.hideDesktopIcons != m_hideDesktopIcons || data.hidePanels != m_hidePanels || data.checkForUpdates != m_checkForUpdates
        || data.skippedUpdate != m_skippedUpdate || data.defaults != m_model->defaultsLook()) {
        return false;
    }
    const QList<Box> &have = m_model->list().boxes();
    if (have.size() != data.boxes.size()) {
        return false;
    }
    for (int i = 0; i < have.size(); ++i) {
        const Box &a = have.at(i);
        const Box &b = data.boxes.at(i);
        if (a.folder != b.folder || a.title != b.title || a.rect != b.rect || a.rolled != b.rolled || a.titleAtBottom != b.titleAtBottom
            || a.look != b.look) {
            return false;
        }
    }
    return true;
}

void BoxSettings::scheduleSave()
{
    m_saveTimer.start(m_saveDelayMs);
}

bool BoxSettings::save()
{
    if (!m_model) {
        return false;
    }
    SettingsData data;
    data.boxes = m_model->list().boxes();
    data.defaults = m_model->defaultsLook();
    data.iconSize = m_iconSize;
    data.hidden = m_hidden;
    data.startWithSession = m_startWithSession;
    data.hideDesktopIcons = m_hideDesktopIcons;
    data.hidePanels = m_hidePanels;
    data.checkForUpdates = m_checkForUpdates;
    data.skippedUpdate = m_skippedUpdate;
    m_saveTimer.stop();
    if (m_loadFailed && QFileInfo::exists(m_path)) {
        // Keep the hand edit that could not be read: rename it aside rather
        // than write over it.
        const QString aside = m_path + QStringLiteral(".broken-") + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
        if (!QFile::rename(m_path, aside)) {
            setLastError(QStringLiteral("The settings file could not be read and could not be moved aside, so it was not written."));
            return false;
        }
    }
    m_loadFailed = false;
    QString error;
    const bool ok = save(m_path, data, &error);
    if (ok) {
        QFile written(m_path);
        m_lastWritten = written.open(QIODevice::ReadOnly) ? written.readAll() : QByteArray();
    }
    rewatch();
    if (!ok) {
        setLastError(error);
        return false;
    }
    setLastError(QString());
    Q_EMIT saved();
    return true;
}

void BoxSettings::apply(const SettingsData &data)
{
    if (m_model) {
        // The model's change signals fire during the replace; the flag keeps
        // them from writing back the file that has just been read.
        m_applying = true;
        // Defaults first: they carry the default title bar height, which the
        // boxes are clamped against as they are put in (milestone 6).
        m_model->setDefaults(data.defaults.toMap());
        m_model->replaceAll(data.boxes);
        m_applying = false;
    }
    if (data.hidden != m_hidden) {
        m_hidden = data.hidden;
        Q_EMIT hiddenChanged();
    }
    if (data.startWithSession != m_startWithSession) {
        m_startWithSession = data.startWithSession;
        Q_EMIT startWithSessionChanged();
    }
    if (data.iconSize != m_iconSize) {
        m_iconSize = data.iconSize;
        Q_EMIT iconSizeChanged();
    }
    if (data.hideDesktopIcons != m_hideDesktopIcons) {
        m_hideDesktopIcons = data.hideDesktopIcons;
        Q_EMIT hideDesktopIconsChanged();
    }
    if (data.checkForUpdates != m_checkForUpdates) {
        m_checkForUpdates = data.checkForUpdates;
        Q_EMIT checkForUpdatesChanged();
    }
    if (data.skippedUpdate != m_skippedUpdate) {
        m_skippedUpdate = data.skippedUpdate;
        Q_EMIT skippedUpdateChanged();
    }
    if (data.hidePanels != m_hidePanels) {
        m_hidePanels = data.hidePanels;
        Q_EMIT hidePanelsChanged();
    }
    m_loadFailed = !data.error.isEmpty();
    setLastError(data.error);
}

void BoxSettings::rewatch()
{
    const QStringList files = m_watcher.files();
    const QStringList dirs = m_watcher.directories();
    if (!files.isEmpty()) {
        m_watcher.removePaths(files);
    }
    if (!dirs.isEmpty()) {
        m_watcher.removePaths(dirs);
    }
    QStringList paths;
    if (QFileInfo::exists(m_path)) {
        paths << m_path;
    }
    const QString dir = QFileInfo(m_path).absolutePath();
    if (QFileInfo(dir).isDir()) {
        paths << dir;
    }
    if (!paths.isEmpty()) {
        m_watcher.addPaths(paths);
    }
}

void BoxSettings::onDiskChanged()
{
    QFile file(m_path);
    if (!m_lastWritten.isEmpty() && file.open(QIODevice::ReadOnly) && file.readAll() == m_lastWritten) {
        // Our own write, or a copy of it: keep watching the new inode and
        // leave the model alone.
        rewatch();
        return;
    }
    m_reloadTimer.start(m_coalesceMs);
}

void BoxSettings::setLastError(const QString &error)
{
    if (error == m_lastError) {
        return;
    }
    m_lastError = error;
    Q_EMIT lastErrorChanged();
}
