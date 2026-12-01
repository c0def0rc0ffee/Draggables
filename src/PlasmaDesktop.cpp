/**
 * <summary>
 * PlasmaDesktop: the scripts that read, hide and put back Plasma's icons and
 * panels, the state file that remembers what to put back, and the D-Bus runner.
 * </summary>
 * <remarks>
 * The class contract is in PlasmaDesktop.h. The scripts are Plasma's desktop
 * scripting language, run by plasmashell's evaluateScript; the calls they use
 * (desktops, panels, desktopById, panelById, currentConfigGroup, configKeys,
 * readConfig, writeConfig, reloadConfig, hiding) are the ones the probe used
 * and the sources it read (docs/probe-2026-11-30/RESULTS.md), except
 * configKeys, which the source reading found and which was first run live
 * read only on 30/11/2026 while this phase was written, reading both
 * desktops and the panel correctly (JOURNAL.md). Every string put
 * into a script is written as a JSON string literal, which is also a valid
 * script string literal, so no value from Plasma or the state file can break
 * out of its quotes.
 * </remarks>
 */
#include "PlasmaDesktop.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

namespace {

/** <summary>The containment plugin that draws Plasma's desktop icons; only these desktops are filtered.</summary> */
const QString folderType = QStringLiteral("org.kde.plasma.folder");

/**
 * <summary>A string as a script string literal.</summary>
 * <param name="text">Any text, quotes, backslashes and new lines included.</param>
 * <returns>The text as a JSON string literal, quotes included, which the script engine reads back exactly.</returns>
 */
QString literal(const QString &text)
{
    const QByteArray array = QJsonDocument(QJsonArray{text}).toJson(QJsonDocument::Compact);
    // ["..."] : drop the brackets, keep the quoted string. JSON leaves the two
    // Unicode line separators raw, and a script parser that ends a string at
    // them would reject the whole script, so they are escaped as well.
    return QString::fromUtf8(array.mid(1, array.size() - 2))
        .replace(QChar(0x2028), QStringLiteral("\\u2028"))
        .replace(QChar(0x2029), QStringLiteral("\\u2029"));
}

/** <summary>A desktop as the JSON object the state file and the read script use.</summary> */
QJsonObject desktopToJson(const DesktopInfo &d)
{
    return QJsonObject{
        {QStringLiteral("id"), static_cast<qint64>(d.id)},
        {QStringLiteral("screen"), d.screen},
        {QStringLiteral("type"), d.type},
        {QStringLiteral("filterMode"), d.filterMode},
        {QStringLiteral("hasFilterPattern"), d.hasFilterPattern},
        {QStringLiteral("filterPattern"), d.filterPattern},
        {QStringLiteral("positions"), d.positions},
    };
}

/** <summary>A panel as the JSON object the state file and the read script use.</summary> */
QJsonObject panelToJson(const PanelInfo &p)
{
    return QJsonObject{
        {QStringLiteral("id"), static_cast<qint64>(p.id)},
        {QStringLiteral("screen"), p.screen},
        {QStringLiteral("location"), p.location},
        {QStringLiteral("hiding"), p.hiding},
    };
}

/**
 * <summary>Checks that every named field is present with the right JSON type.</summary>
 * <param name="o">The object.</param>
 * <param name="fields">Pairs of field name and the type it must have.</param>
 * <returns>True when all are present and typed as given.</returns>
 */
bool hasFields(const QJsonObject &o, std::initializer_list<std::pair<const char *, QJsonValue::Type>> fields)
{
    for (const auto &[name, type] : fields) {
        const QJsonValue v = o.value(QLatin1String(name));
        if (v.type() != type) {
            return false;
        }
    }
    return true;
}

/** <summary>A desktop from its JSON object; false when a field is missing or of the wrong type.</summary> */
bool desktopFromJson(const QJsonObject &o, DesktopInfo *d)
{
    if (!hasFields(o, {{"id", QJsonValue::Double}, {"screen", QJsonValue::Double}, {"type", QJsonValue::String},
                       {"filterMode", QJsonValue::Double}, {"hasFilterPattern", QJsonValue::Bool},
                       {"filterPattern", QJsonValue::String}, {"positions", QJsonValue::String}})) {
        return false;
    }
    d->id = static_cast<uint>(o.value(QStringLiteral("id")).toInteger());
    d->screen = o.value(QStringLiteral("screen")).toInt();
    d->type = o.value(QStringLiteral("type")).toString();
    d->filterMode = o.value(QStringLiteral("filterMode")).toInt();
    d->hasFilterPattern = o.value(QStringLiteral("hasFilterPattern")).toBool();
    d->filterPattern = o.value(QStringLiteral("filterPattern")).toString();
    d->positions = o.value(QStringLiteral("positions")).toString();
    return true;
}

/** <summary>A panel from its JSON object; false when a field is missing or of the wrong type.</summary> */
bool panelFromJson(const QJsonObject &o, PanelInfo *p)
{
    if (!hasFields(o, {{"id", QJsonValue::Double}, {"screen", QJsonValue::Double},
                       {"location", QJsonValue::String}, {"hiding", QJsonValue::String}})) {
        return false;
    }
    p->id = static_cast<uint>(o.value(QStringLiteral("id")).toInteger());
    p->screen = o.value(QStringLiteral("screen")).toInt();
    p->location = o.value(QStringLiteral("location")).toString();
    p->hiding = o.value(QStringLiteral("hiding")).toString();
    return true;
}

/**
 * <summary>The script lines that write one desktop's saved positions back.</summary>
 * <param name="d">The desktop as saved; nothing is written when its positions are empty.</param>
 * <returns>Script text, or empty.</returns>
 */
QString positionsLines(const DesktopInfo &d)
{
    if (d.positions.isEmpty()) {
        return {};
    }
    return QStringLiteral("d = desktopById(%1); if (d) { d.currentConfigGroup = [\"General\"]; d.writeConfig(\"positions\", %2); d.reloadConfig(); }\n")
        .arg(d.id)
        .arg(literal(d.positions));
}

} // namespace

bool DBusScriptRunner::run(const QString &script, QString *output, QString *error)
{
    QDBusMessage call = QDBusMessage::createMethodCall(QStringLiteral("org.kde.plasmashell"), QStringLiteral("/PlasmaShell"),
                                                       QStringLiteral("org.kde.PlasmaShell"), QStringLiteral("evaluateScript"));
    call << script;
    const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 3000);
    if (reply.type() != QDBusMessage::ReplyMessage) {
        if (error) {
            *error = QStringLiteral("Plasma did not run the script: %1").arg(reply.errorMessage().isEmpty() ? reply.errorName() : reply.errorMessage());
        }
        return false;
    }
    if (output) {
        *output = reply.arguments().value(0).toString();
    }
    return true;
}

PlasmaDesktop::PlasmaDesktop(std::unique_ptr<ScriptRunner> runner, const QString &statePath, const QString &shellRcPath, QObject *parent)
    : QObject(parent)
    , m_runner(std::move(runner))
    , m_statePath(statePath)
    , m_shellRcPath(shellRcPath)
{
    m_verifyTimer.setSingleShot(true);
    connect(&m_verifyTimer, &QTimer::timeout, this, &PlasmaDesktop::verifyPositions);

    QFile file(m_statePath);
    if (file.exists()) {
        HiddenState state;
        if (file.open(QIODevice::ReadOnly) && fromJson(file.readAll(), &state)) {
            m_state = state;
        } else {
            file.close();
            // Kept for a person to look at; the next hide would otherwise write over it.
            const QString aside = m_statePath + QStringLiteral(".broken-") + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
            const bool moved = QFile::rename(m_statePath, aside);
            m_lastError = QStringLiteral("The hidden state file could not be read, so anything hidden before cannot be put back automatically. %1")
                              .arg(moved ? QStringLiteral("It was moved aside to %1.").arg(aside) : QStringLiteral("It is at %1.").arg(m_statePath));
        }
    }
}

QString PlasmaDesktop::defaultStatePath(const QString &settingsPath)
{
    return QFileInfo(settingsPath).absolutePath() + QStringLiteral("/hidden-state.json");
}

QString PlasmaDesktop::defaultShellRcPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/plasmashellrc");
}

QString PlasmaDesktop::readScript()
{
    return QStringLiteral(
        "var ds = desktops();\n"
        "for (var j = 0; j < ds.length; ++j) {\n"
        "    var d = ds[j];\n"
        "    d.currentConfigGroup = [\"General\"];\n"
        "    var keys = d.configKeys;\n"
        "    var hasMode = keys.indexOf(\"filterMode\") >= 0;\n"
        "    var hasPattern = keys.indexOf(\"filterPattern\") >= 0;\n"
        "    print(JSON.stringify({kind: \"desktop\", id: d.id, screen: d.screen, type: String(d.type),\n"
        "        filterMode: hasMode ? Number(d.readConfig(\"filterMode\", 0)) : -1,\n"
        "        hasFilterPattern: hasPattern,\n"
        "        filterPattern: hasPattern ? String(d.readConfig(\"filterPattern\", \"\")) : \"\",\n"
        "        positions: String(d.readConfig(\"positions\", \"\"))}) + \"\\n\");\n"
        "}\n"
        "var ps = panels();\n"
        "for (var i = 0; i < ps.length; ++i) {\n"
        "    var p = ps[i];\n"
        "    print(JSON.stringify({kind: \"panel\", id: p.id, screen: p.screen, location: String(p.location), hiding: String(p.hiding)}) + \"\\n\");\n"
        "}\n");
}

bool PlasmaDesktop::parseState(const QString &output, PlasmaState *state, QString *error)
{
    PlasmaState parsed;
    const QStringList lines = output.split(QLatin1Char('\n'));
    for (const QString &raw : lines) {
        const QString line = raw.trimmed();
        if (line.isEmpty()) {
            continue;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8());
        const QJsonObject o = doc.object();
        const QString kind = o.value(QStringLiteral("kind")).toString();
        bool ok = doc.isObject();
        if (ok && kind == QLatin1String("desktop")) {
            DesktopInfo d;
            ok = desktopFromJson(o, &d);
            if (ok) {
                parsed.desktops.append(d);
            }
        } else if (ok && kind == QLatin1String("panel")) {
            PanelInfo p;
            ok = panelFromJson(o, &p);
            if (ok) {
                parsed.panels.append(p);
            }
        } else {
            ok = false;
        }
        if (!ok) {
            if (error) {
                *error = QStringLiteral("Plasma's answer could not be understood: %1").arg(line.left(80));
            }
            return false;
        }
    }
    if (state) {
        *state = parsed;
    }
    return true;
}

QString PlasmaDesktop::hideScript(const HiddenState &state)
{
    QString s = QStringLiteral("var d;\nvar p;\n");
    for (const DesktopInfo &d : state.desktops) {
        s += QStringLiteral("d = desktopById(%1); if (d) { d.currentConfigGroup = [\"General\"]; d.writeConfig(\"filterPattern\", %2); d.writeConfig(\"filterMode\", 1); d.reloadConfig(); }\n")
                 .arg(d.id)
                 .arg(literal(hidePattern()));
    }
    for (const PanelInfo &p : state.panels) {
        s += QStringLiteral("p = panelById(%1); if (p) { p.hiding = \"autohide\"; }\n").arg(p.id);
    }
    return s;
}

QString PlasmaDesktop::showScript(const HiddenState &state)
{
    QString s = QStringLiteral("var d;\nvar p;\n");
    for (const DesktopInfo &d : state.desktops) {
        s += QStringLiteral("d = desktopById(%1); if (d) { d.currentConfigGroup = [\"General\"]; d.writeConfig(\"filterMode\", %2); d.writeConfig(\"filterPattern\", %3); d.reloadConfig(); }\n")
                 .arg(d.id)
                 .arg(d.filterMode < 0 ? 0 : d.filterMode)
                 .arg(literal(d.hasFilterPattern ? d.filterPattern : QStringLiteral("*")));
        s += positionsLines(d);
    }
    for (const PanelInfo &p : state.panels) {
        s += QStringLiteral("p = panelById(%1); if (p) { p.hiding = %2; }\n").arg(p.id).arg(literal(p.hiding));
    }
    return s;
}

QByteArray PlasmaDesktop::toJson(const HiddenState &state)
{
    QJsonArray desktops;
    for (const DesktopInfo &d : state.desktops) {
        desktops.append(desktopToJson(d));
    }
    QJsonArray panels;
    for (const PanelInfo &p : state.panels) {
        panels.append(panelToJson(p));
    }
    const QJsonObject root{
        {QStringLiteral("active"), state.active},
        {QStringLiteral("desktops"), desktops},
        {QStringLiteral("panels"), panels},
    };
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}

bool PlasmaDesktop::fromJson(const QByteArray &json, HiddenState *state)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        return false;
    }
    const QJsonObject root = doc.object();
    if (!hasFields(root, {{"active", QJsonValue::Bool}, {"desktops", QJsonValue::Array}, {"panels", QJsonValue::Array}})) {
        return false;
    }
    HiddenState read;
    read.active = root.value(QStringLiteral("active")).toBool();
    for (const QJsonValue &v : root.value(QStringLiteral("desktops")).toArray()) {
        DesktopInfo d;
        if (!v.isObject() || !desktopFromJson(v.toObject(), &d)) {
            return false;
        }
        read.desktops.append(d);
    }
    for (const QJsonValue &v : root.value(QStringLiteral("panels")).toArray()) {
        PanelInfo p;
        if (!v.isObject() || !panelFromJson(v.toObject(), &p)) {
            return false;
        }
        read.panels.append(p);
    }
    if (state) {
        *state = read;
    }
    return true;
}

int PlasmaDesktop::shellRcVisibility(const QString &shellRcPath, uint panelId)
{
    QFile file(shellRcPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return -1;
    }
    const QString header = QStringLiteral("[PlasmaViews][Panel %1]").arg(panelId);
    bool inGroup = false;
    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            // Only the exact group; "[PlasmaViews][Panel 3][Defaults]" is a different group.
            inGroup = (line == header);
            continue;
        }
        if (inGroup && line.startsWith(QLatin1String("panelVisibility="))) {
            bool ok = false;
            const int value = line.mid(int(qstrlen("panelVisibility="))).trimmed().toInt(&ok);
            return ok ? value : -1;
        }
    }
    return -1;
}

void PlasmaDesktop::setVerifyDelayMs(int ms)
{
    ms = qMax(0, ms);
    if (ms == m_verifyDelayMs) {
        return;
    }
    m_verifyDelayMs = ms;
    Q_EMIT verifyDelayMsChanged();
}

QVariantList PlasmaDesktop::panels()
{
    PlasmaState state;
    if (!readPlasma(&state)) {
        return {};
    }
    QVariantList list;
    for (const PanelInfo &p : state.panels) {
        list.append(QVariantMap{
            {QStringLiteral("id"), p.id},
            {QStringLiteral("screen"), p.screen},
            {QStringLiteral("location"), p.location},
            {QStringLiteral("hiding"), p.hiding},
        });
    }
    return list;
}

bool PlasmaDesktop::hide(bool icons, const QList<uint> &panelIds)
{
    setLastError(QString());
    setLastReport(QString());
    m_verifyTimer.stop();
    if (m_state.active) {
        QString output;
        QString error;
        if (!m_runner->run(hideScript(m_state), &output, &error)) {
            setLastError(error);
            return false;
        }
        return true;
    }
    if (!icons && panelIds.isEmpty()) {
        return true;
    }
    PlasmaState now;
    if (!readPlasma(&now)) {
        return false;
    }

    HiddenState wanted;
    wanted.active = true;
    if (icons) {
        for (const DesktopInfo &d : now.desktops) {
            if (d.type == folderType) {
                DesktopInfo saved = d;
                // Our own filter, left by a hide whose state file was lost: what
                // was there before it is unknown, so put back Plasma's defaults
                // rather than "hidden".
                if (saved.filterMode == 1 && saved.hasFilterPattern && saved.filterPattern == hidePattern()) {
                    saved.filterMode = -1;
                    saved.hasFilterPattern = false;
                    saved.filterPattern.clear();
                }
                wanted.desktops.append(saved);
            }
        }
    }
    QList<uint> leftAlone;
    QList<uint> seen;
    for (const uint id : panelIds) {
        if (seen.contains(id)) {
            continue;
        }
        seen.append(id);
        auto it = std::find_if(now.panels.cbegin(), now.panels.cend(), [id](const PanelInfo &p) { return p.id == id; });
        if (it == now.panels.cend() || it->hiding == QLatin1String("autohide")) {
            continue;
        }
        // "none" is also how a script reads windows go below, which it cannot set back;
        // Plasma's own file tells the two apart: always visible is 0 there.
        if (it->hiding == QLatin1String("none") && shellRcVisibility(m_shellRcPath, id) > 0) {
            leftAlone.append(id);
            continue;
        }
        wanted.panels.append(*it);
    }

    QString leftAloneNote;
    if (!leftAlone.isEmpty()) {
        QStringList ids;
        for (const uint id : leftAlone) {
            ids.append(QString::number(id));
        }
        leftAloneNote = QStringLiteral("Panel %1 was left as it is: it is set so windows go below it, a mode Draggables cannot put back.")
                            .arg(ids.join(QStringLiteral(", ")));
    }

    if (wanted.desktops.isEmpty() && wanted.panels.isEmpty()) {
        setLastError(leftAloneNote);
        return true;
    }

    const HiddenState before = m_state;
    m_state = wanted;
    if (!writeState()) {
        m_state = before;
        return false;
    }
    Q_EMIT activeChanged();

    QString output;
    QString error;
    if (!m_runner->run(hideScript(m_state), &output, &error)) {
        setLastError(error);
        return false;
    }
    setLastError(leftAloneNote);
    return true;
}

bool PlasmaDesktop::show()
{
    setLastError(QString());
    if (!m_state.active) {
        return true;
    }
    QString output;
    QString error;
    if (!m_runner->run(showScript(m_state), &output, &error)) {
        setLastError(error);
        return false;
    }
    m_restored = m_state;
    m_state.active = false;
    // Plasma is already put back, so a failed write only means the next start
    // puts it back once more, which changes nothing; the error is still shown.
    writeState();
    Q_EMIT activeChanged();
    m_verifyTimer.start(m_verifyDelayMs);
    return true;
}

bool PlasmaDesktop::readPlasma(PlasmaState *state)
{
    QString output;
    QString error;
    if (!m_runner->run(readScript(), &output, &error)) {
        setLastError(error);
        return false;
    }
    if (!parseState(output, state, &error)) {
        setLastError(error);
        return false;
    }
    return true;
}

bool PlasmaDesktop::writeState()
{
    QDir().mkpath(QFileInfo(m_statePath).absolutePath());
    QSaveFile file(m_statePath);
    if (!file.open(QIODevice::WriteOnly) || file.write(toJson(m_state)) < 0 || !file.commit()) {
        setLastError(QStringLiteral("The hidden state file could not be written: %1").arg(m_statePath));
        return false;
    }
    return true;
}

void PlasmaDesktop::verifyPositions()
{
    QList<DesktopInfo> saved;
    for (const DesktopInfo &d : m_restored.desktops) {
        if (!d.positions.isEmpty()) {
            saved.append(d);
        }
    }
    if (saved.isEmpty()) {
        setLastReport(QString());
        Q_EMIT verified();
        return;
    }
    PlasmaState now;
    if (!readPlasma(&now)) {
        setLastReport(QString());
        Q_EMIT verified();
        return;
    }
    QString script = QStringLiteral("var d;\n");
    int moved = 0;
    for (const DesktopInfo &d : saved) {
        auto it = std::find_if(now.desktops.cbegin(), now.desktops.cend(), [&d](const DesktopInfo &n) { return n.id == d.id; });
        if (it != now.desktops.cend() && it->positions != d.positions) {
            ++moved;
            script += positionsLines(d);
        }
    }
    if (moved == 0) {
        setLastReport(QString());
        Q_EMIT verified();
        return;
    }
    QString output;
    QString error;
    const QString where0 = moved == 1 ? QStringLiteral("one desktop") : QStringLiteral("%1 desktops").arg(moved);
    if (!m_runner->run(script, &output, &error)) {
        setLastReport(QString());
        setLastError(QStringLiteral("Plasma moved icons on %1 after showing them, and their saved places could not be put back: %2").arg(where0, error));
        Q_EMIT verified();
        return;
    }
    const QString where = moved == 1 ? QStringLiteral("one desktop") : QStringLiteral("%1 desktops").arg(moved);
    setLastReport(QStringLiteral("Plasma moved icons on %1 after showing them; their saved places were put back.").arg(where));
    Q_EMIT verified();
}

void PlasmaDesktop::setLastError(const QString &error)
{
    if (error == m_lastError) {
        return;
    }
    m_lastError = error;
    Q_EMIT lastErrorChanged();
}

void PlasmaDesktop::setLastReport(const QString &report)
{
    if (report == m_lastReport) {
        return;
    }
    m_lastReport = report;
    Q_EMIT lastReportChanged();
}
