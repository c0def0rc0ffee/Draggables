/**
 * <summary>The rules behind the updater: see UpdateRules.h.</summary>
 */
#include "UpdateRules.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace Draggables {
namespace UpdateRules {

namespace {

/** <summary>The largest number one part of a version may hold.</summary> */
constexpr int kLargestPart = 99999;

/**
 * <summary>Reads one part of a version: digits only, at least one.</summary>
 * <param name="text">The part.</param>
 * <returns>The number, or -1 when it is not digits only or is above kLargestPart.</returns>
 */
int readPart(const QString &text)
{
    if (text.isEmpty() || text.size() > 9) {
        return -1;
    }
    for (const QChar c : text) {
        if (c < QLatin1Char('0') || c > QLatin1Char('9')) {
            return -1;
        }
    }
    const int value = text.toInt();
    return value <= kLargestPart ? value : -1;
}

/**
 * <summary>Whether a file name offered by a release is plain: no folders in it and not hidden.</summary>
 * <param name="name">The name.</param>
 * <returns>True for a name with no slash, no backslash and no leading dot.</returns>
 */
bool plainName(const QString &name)
{
    return !name.isEmpty() && !name.contains(QLatin1Char('/')) && !name.contains(QLatin1Char('\\')) && !name.startsWith(QLatin1Char('.'));
}

} // namespace

QString Version::toString() const
{
    if (!isValid()) {
        return QString();
    }
    return QStringLiteral("%1.%2.%3").arg(major).arg(minor).arg(build);
}

Version parseVersion(const QString &text)
{
    QString t = text.trimmed();
    if (t.startsWith(QLatin1Char('v')) || t.startsWith(QLatin1Char('V'))) {
        t.remove(0, 1);
    }
    const QStringList parts = t.split(QLatin1Char('.'));
    if (parts.size() != 3) {
        return {};
    }
    Version v;
    v.major = readPart(parts.at(0));
    v.minor = readPart(parts.at(1));
    v.build = readPart(parts.at(2));
    if (!v.isValid()) {
        return {};
    }
    return v;
}

int compare(const Version &a, const Version &b)
{
    if (a.major != b.major) {
        return a.major < b.major ? -1 : 1;
    }
    if (a.minor != b.minor) {
        return a.minor < b.minor ? -1 : 1;
    }
    if (a.build != b.build) {
        return a.build < b.build ? -1 : 1;
    }
    return 0;
}

bool shouldOffer(const QString &current, const QString &latest, const QString &skipped)
{
    const Version now = parseVersion(current);
    const Version next = parseVersion(latest);
    if (!now.isValid() || !next.isValid() || compare(next, now) <= 0) {
        return false;
    }
    const Version passed = parseVersion(skipped);
    return !(passed.isValid() && compare(next, passed) == 0);
}

InstallKind installKind(const QString &programPath, const QString &dataHome)
{
    const QString program = QDir::cleanPath(programPath);
    if (program == QStringLiteral("/usr/bin/draggables")) {
        return InstallKind::Package;
    }
    if (dataHome.isEmpty() || !QDir::isAbsolutePath(dataHome)) {
        return InstallKind::Other;
    }
    if (program == QDir::cleanPath(dataHome + QStringLiteral("/draggables/bin/draggables"))) {
        return InstallKind::UserZip;
    }
    return InstallKind::Other;
}

QString debArch(const QString &cpuArch)
{
    if (cpuArch == QStringLiteral("x86_64")) {
        return QStringLiteral("amd64");
    }
    if (cpuArch == QStringLiteral("arm64")) {
        return QStringLiteral("arm64");
    }
    return QString();
}

QString zipName(const Version &version)
{
    return QStringLiteral("draggables-v%1.zip").arg(version.toString());
}

QString debName(const Version &version, const QString &arch)
{
    if (arch.isEmpty()) {
        return QString();
    }
    return QStringLiteral("draggables_%1_%2.deb").arg(version.toString(), arch);
}

bool isUnder(const QUrl &url, const QString &prefix)
{
    if (!url.isValid() || !url.userInfo().isEmpty() || url.hasQuery() || url.hasFragment()) {
        return false;
    }
    const QString text = url.toString(QUrl::FullyEncoded);
    const QString start = prefix + QLatin1Char('/');
    if (!text.startsWith(start) || text.size() == start.size()) {
        return false;
    }
    // A ".." part could climb out from under the prefix once the server
    // tidies the path, so any such part is refused, encoded or not.
    const QStringList parts = url.path(QUrl::FullyDecoded).split(QLatin1Char('/'));
    return !parts.contains(QStringLiteral(".."));
}

Release parseRelease(const QByteArray &json, const QString &prefix)
{
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isObject()) {
        return {};
    }
    const QJsonObject o = doc.object();
    if (o.value(QStringLiteral("draft")).toBool(false) || o.value(QStringLiteral("prerelease")).toBool(false)) {
        return {};
    }
    Release r;
    r.version = parseVersion(o.value(QStringLiteral("tag_name")).toString());
    const QUrl page(o.value(QStringLiteral("html_url")).toString(), QUrl::StrictMode);
    if (!r.version.isValid() || !isUnder(page, prefix + QStringLiteral("/releases"))) {
        return {};
    }
    r.page = page;
    const QString downloads = prefix + QStringLiteral("/releases/download");
    const QJsonArray assets = o.value(QStringLiteral("assets")).toArray();
    for (const QJsonValue &a : assets) {
        const QJsonObject asset = a.toObject();
        const QString name = asset.value(QStringLiteral("name")).toString();
        const QUrl url(asset.value(QStringLiteral("browser_download_url")).toString(), QUrl::StrictMode);
        if (plainName(name) && isUnder(url, downloads)) {
            r.files.insert(name, url);
        }
    }
    return r;
}

QMap<QString, QByteArray> parseSums(const QByteArray &text)
{
    static const QRegularExpression line(QStringLiteral("^([0-9A-Fa-f]{64}) [ *](.+)$"));
    QMap<QString, QByteArray> sums;
    const QList<QByteArray> lines = text.split('\n');
    for (QByteArray raw : lines) {
        if (raw.endsWith('\r')) {
            raw.chop(1);
        }
        const QRegularExpressionMatch m = line.match(QString::fromUtf8(raw));
        if (m.hasMatch()) {
            sums.insert(m.captured(2), m.captured(1).toLower().toLatin1());
        }
    }
    return sums;
}

bool zipEntriesSafe(const QStringList &entries)
{
    if (entries.isEmpty()) {
        return false;
    }
    bool hasScript = false;
    bool hasProgram = false;
    for (const QString &e : entries) {
        if (e.isEmpty() || e.startsWith(QLatin1Char('/')) || e.contains(QLatin1Char('\\'))) {
            return false;
        }
        if (e.split(QLatin1Char('/')).contains(QStringLiteral(".."))) {
            return false;
        }
        hasScript = hasScript || e == QStringLiteral("install.sh");
        hasProgram = hasProgram || e == QStringLiteral("bin/draggables");
    }
    return hasScript && hasProgram;
}

bool zipListingSafe(const QString &listing, qint64 maxUnpacked)
{
    static const QRegularExpression totals(QStringLiteral("^\\d+ files?, (\\d+) bytes uncompressed"));
    bool sawTotals = false;
    const QStringList lines = listing.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (QString line : lines) {
        if (line.endsWith(QLatin1Char('\r'))) {
            line.chop(1);
        }
        if (line.startsWith(QStringLiteral("Archive:")) || line.startsWith(QStringLiteral("Zip file size:"))) {
            continue;
        }
        const QRegularExpressionMatch m = totals.match(line);
        if (m.hasMatch()) {
            bool ok = false;
            const qint64 bytes = m.captured(1).toLongLong(&ok);
            if (!ok || bytes > maxUnpacked) {
                return false;
            }
            sawTotals = true;
            continue;
        }
        if (!line.startsWith(QLatin1Char('-')) && !line.startsWith(QLatin1Char('d'))) {
            return false;
        }
    }
    return sawTotals;
}

bool redirectAllowed(const QUrl &to, const QString &trust)
{
    if (!to.isValid() || !to.userInfo().isEmpty()) {
        return false;
    }
    static const QStringList githubHosts = {QStringLiteral("github.com"), QStringLiteral("api.github.com"),
                                            QStringLiteral("objects.githubusercontent.com"),
                                            QStringLiteral("release-assets.githubusercontent.com")};
    if (to.scheme() == QStringLiteral("https") && githubHosts.contains(to.host())) {
        return true;
    }
    const QUrl t(trust);
    return t.isValid() && !t.host().isEmpty() && to.scheme() == t.scheme() && to.host() == t.host() && to.port(-1) == t.port(-1);
}

} // namespace UpdateRules
} // namespace Draggables
