/**
 * <summary>
 * Unit tests for PlasmaDesktop: parsing the read script's output, the hide
 * and show scripts, the state file's JSON, the shell settings reader, and the
 * hide and show sequences driven through a fake ScriptRunner.
 * </summary>
 * <remarks>
 * Written from the specification in src/PlasmaDesktop.h and PLAN.md section 13
 * alone, apart from the tests whose remarks say they were added or changed by
 * the implementer after review. Plasma is replaced by FakeRunner, which records every script, answers
 * the read script with canned output and can be told to fail on a given call.
 * Every file lives inside a QTemporaryDir; DBusScriptRunner is never created
 * and the user's own home folder is never touched.
 * </remarks>
 */

#include "PlasmaDesktop.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

namespace {

/** <summary>A positions text holding a quote, a backslash, a comma and a new line.</summary> */
const QString kNastyPositions = QStringLiteral("p\"q\\r,s\nt");

/**
 * <summary>A ScriptRunner that stands in for Plasma.</summary>
 * <remarks>
 * Records every script. The read script (compared against
 * PlasmaDesktop::readScript()) is answered with readOutput. Any call whose
 * one based number is in failCalls fails. When a hide script arrives (one
 * containing PlasmaDesktop::hidePattern()) the state file is inspected at that
 * moment and the result kept, to prove the state is written first.
 * </remarks>
 */
class FakeRunner : public ScriptRunner
{
public:
    /** <summary>Output returned for the read script.</summary> */
    QString readOutput;
    /** <summary>Every script received, in order, including failed ones.</summary> */
    QStringList scripts;
    /** <summary>One based call numbers that must fail.</summary> */
    QSet<int> failCalls;
    /** <summary>The state file to inspect when a hide script arrives.</summary> */
    QString statePath;
    /** <summary>Whether the state file existed when a hide script arrived.</summary> */
    bool stateExistedAtHide = false;
    /** <summary>Whether the state file said active when a hide script arrived.</summary> */
    bool stateActiveAtHide = false;
    /** <summary>How many hide scripts arrived.</summary> */
    int hideCount = 0;

    /**
     * <summary>Records the script and answers it.</summary>
     * <param name="script">The script text.</param>
     * <param name="output">Receives the canned output for the read script.</param>
     * <param name="error">Receives a sentence on a forced failure.</param>
     * <returns>False when this call number is in failCalls.</returns>
     */
    bool run(const QString &script, QString *output, QString *error) override
    {
        scripts << script;
        if (script.contains(PlasmaDesktop::hidePattern())) {
            ++hideCount;
            QFile file(statePath);
            stateExistedAtHide = file.exists();
            HiddenState seen;
            if (file.open(QIODevice::ReadOnly) && PlasmaDesktop::fromJson(file.readAll(), &seen)) {
                stateActiveAtHide = seen.active;
            }
        }
        if (failCalls.contains(int(scripts.size()))) {
            if (error) {
                *error = QStringLiteral("Fake failure.");
            }
            return false;
        }
        if (output) {
            *output = (script == PlasmaDesktop::readScript()) ? readOutput : QString();
        }
        return true;
    }

    /**
     * <summary>Counts the scripts that are not the read script.</summary>
     * <returns>The number of changing scripts received.</returns>
     */
    int changingScripts() const
    {
        int n = 0;
        for (const QString &s : scripts) {
            if (s != PlasmaDesktop::readScript()) {
                ++n;
            }
        }
        return n;
    }
};

/**
 * <summary>Builds one desktop line of the read script's output.</summary>
 * <param name="id">Containment id.</param>
 * <param name="screen">Screen number.</param>
 * <param name="type">Plugin name.</param>
 * <param name="filterMode">filterMode, or -1 when absent.</param>
 * <param name="hasPattern">Whether a filter pattern is present.</param>
 * <param name="pattern">The pattern.</param>
 * <param name="positions">The saved positions text.</param>
 * <returns>One compact JSON line without a newline.</returns>
 */
QString desktopLine(uint id, int screen, const QString &type, int filterMode, bool hasPattern,
                    const QString &pattern, const QString &positions)
{
    QJsonObject o;
    o[QStringLiteral("kind")] = QStringLiteral("desktop");
    o[QStringLiteral("id")] = int(id);
    o[QStringLiteral("screen")] = screen;
    o[QStringLiteral("type")] = type;
    o[QStringLiteral("filterMode")] = filterMode;
    o[QStringLiteral("hasFilterPattern")] = hasPattern;
    o[QStringLiteral("filterPattern")] = pattern;
    o[QStringLiteral("positions")] = positions;
    return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
}

/**
 * <summary>Builds one panel line of the read script's output.</summary>
 * <param name="id">Containment id.</param>
 * <param name="screen">Screen number.</param>
 * <param name="location">Edge name.</param>
 * <param name="hiding">Hiding mode name.</param>
 * <returns>One compact JSON line without a newline.</returns>
 */
QString panelLine(uint id, int screen, const QString &location, const QString &hiding)
{
    QJsonObject o;
    o[QStringLiteral("kind")] = QStringLiteral("panel");
    o[QStringLiteral("id")] = int(id);
    o[QStringLiteral("screen")] = screen;
    o[QStringLiteral("location")] = location;
    o[QStringLiteral("hiding")] = hiding;
    return QString::fromUtf8(QJsonDocument(o).toJson(QJsonDocument::Compact));
}

/**
 * <summary>The canned Plasma used by most tests.</summary>
 * <param name="positions1">Positions saved on desktop 1.</param>
 * <param name="positions2">Positions saved on desktop 2.</param>
 * <returns>Desktop 1 (all keys absent), desktop 2 (mode 2, pattern "*.txt"), desktop 5 (not a Folder View); panel 3 (none, bottom), panel 7 (dodgewindows, left), panel 9 (autohide, top).</returns>
 */
QString plasmaOutput(const QString &positions1 = QString(), const QString &positions2 = kNastyPositions)
{
    const QString folder = QStringLiteral("org.kde.plasma.folder");
    return desktopLine(1, 0, folder, -1, false, QString(), positions1) + QLatin1Char('\n')
        + desktopLine(2, 1, folder, 2, true, QStringLiteral("*.txt"), positions2) + QLatin1Char('\n')
        + desktopLine(5, 2, QStringLiteral("org.kde.plasma.other"), -1, false, QString(), QString()) + QLatin1Char('\n')
        + panelLine(3, 0, QStringLiteral("bottom"), QStringLiteral("none")) + QLatin1Char('\n')
        + panelLine(7, 0, QStringLiteral("left"), QStringLiteral("dodgewindows")) + QLatin1Char('\n')
        + panelLine(9, 1, QStringLiteral("top"), QStringLiteral("autohide")) + QLatin1Char('\n');
}

/**
 * <summary>Writes a whole text file, creating its folder.</summary>
 * <param name="path">Absolute path.</param>
 * <param name="text">The bytes to write.</param>
 */
void writeText(const QString &path, const QByteArray &text)
{
    QFile file(path);
    QVERIFY2(file.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(file.errorString()));
    file.write(text);
    file.close();
}

/**
 * <summary>Reads a whole file.</summary>
 * <param name="path">Absolute path.</param>
 * <returns>The bytes, empty when unreadable.</returns>
 */
QByteArray readBytes(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

/**
 * <summary>Reads the state file back through fromJson.</summary>
 * <param name="path">The state file.</param>
 * <param name="state">Receives the state.</param>
 * <returns>True when the file exists and parses.</returns>
 */
bool loadState(const QString &path, HiddenState *state)
{
    return PlasmaDesktop::fromJson(readBytes(path), state);
}

/**
 * <summary>Collects every double quoted literal in a script, decoded as a JSON string.</summary>
 * <param name="script">The script text.</param>
 * <returns>The decoded strings, in order. A literal that is not valid JSON is skipped.</returns>
 */
QStringList doubleQuotedLiterals(const QString &script)
{
    QStringList found;
    int i = 0;
    while (i < script.size()) {
        if (script.at(i) != QLatin1Char('"')) {
            ++i;
            continue;
        }
        int j = i + 1;
        while (j < script.size() && script.at(j) != QLatin1Char('"')) {
            j += (script.at(j) == QLatin1Char('\\')) ? 2 : 1;
        }
        if (j >= script.size()) {
            break;
        }
        const QByteArray doc = "[" + script.mid(i, j - i + 1).toUtf8() + "]";
        const QJsonDocument parsed = QJsonDocument::fromJson(doc);
        if (parsed.isArray() && parsed.array().size() == 1 && parsed.array().at(0).isString()) {
            found << parsed.array().at(0).toString();
        }
        i = j + 1;
    }
    return found;
}

/**
 * <summary>Whether a regular expression matches anywhere in a script.</summary>
 * <param name="script">The script.</param>
 * <param name="pattern">The expression.</param>
 * <returns>True on a match.</returns>
 */
bool matches(const QString &script, const QString &pattern)
{
    return QRegularExpression(pattern).match(script).hasMatch();
}

/**
 * <summary>Everything one test needs: a temporary folder, a fake Plasma and the controller.</summary>
 */
struct Rig
{
    QTemporaryDir dir;
    QString statePath;
    QString shellRcPath;
    FakeRunner *fake = nullptr;
    std::unique_ptr<PlasmaDesktop> desk;

    /**
     * <summary>Builds the rig.</summary>
     * <param name="readOutput">What the fake answers the read script with.</param>
     */
    explicit Rig(const QString &readOutput = plasmaOutput())
    {
        statePath = dir.filePath(QStringLiteral("sub/hidden-state.json"));
        shellRcPath = dir.filePath(QStringLiteral("plasmashellrc"));
        writeText(shellRcPath, "[PlasmaViews][Panel 3]\npanelVisibility=0\n");
        auto runner = std::make_unique<FakeRunner>();
        fake = runner.get();
        fake->readOutput = readOutput;
        fake->statePath = statePath;
        desk = std::make_unique<PlasmaDesktop>(std::move(runner), statePath, shellRcPath);
        desk->setVerifyDelayMs(0);
    }
};

/**
 * <summary>Finds a panel in a list by id.</summary>
 * <param name="panels">The list.</param>
 * <param name="id">The id.</param>
 * <returns>Index, or -1.</returns>
 */
int panelIndex(const QList<PanelInfo> &panels, uint id)
{
    for (int i = 0; i < panels.size(); ++i) {
        if (panels.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

/**
 * <summary>Finds a desktop in a list by id.</summary>
 * <param name="desktops">The list.</param>
 * <param name="id">The id.</param>
 * <returns>Index, or -1.</returns>
 */
int desktopIndex(const QList<DesktopInfo> &desktops, uint id)
{
    for (int i = 0; i < desktops.size(); ++i) {
        if (desktops.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

/**
 * <summary>A fixed state used by the JSON and script tests.</summary>
 * <returns>An active state with a desktop with absent keys, a desktop with saved values and awkward positions, and two panels.</returns>
 */
HiddenState sampleState()
{
    HiddenState s;
    s.active = true;
    DesktopInfo a;
    a.id = 1;
    a.screen = 0;
    a.type = QStringLiteral("org.kde.plasma.folder");
    s.desktops << a;
    DesktopInfo b;
    b.id = 2;
    b.screen = 1;
    b.type = QStringLiteral("org.kde.plasma.folder");
    b.filterMode = 2;
    b.hasFilterPattern = true;
    b.filterPattern = QStringLiteral("*.txt");
    b.positions = kNastyPositions;
    s.desktops << b;
    s.panels << PanelInfo{3, 0, QStringLiteral("bottom"), QStringLiteral("none")};
    s.panels << PanelInfo{7, 1, QStringLiteral("left"), QStringLiteral("dodgewindows")};
    return s;
}

} // namespace

/**
 * <summary>Test class for PlasmaDesktop.</summary>
 * <remarks>Each slot checks one stated rule from the header.</remarks>
 */
class TstPlasmaDesktop : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>parseState reads desktops and panels in the order printed, with the absent filter keys as -1 and false.</summary> */
    void parseStateGoodOutput()
    {
        PlasmaState state;
        QString error;
        QVERIFY2(PlasmaDesktop::parseState(plasmaOutput(), &state, &error), qPrintable(error));
        QCOMPARE(state.desktops.size(), 3);
        QCOMPARE(state.panels.size(), 3);
        QCOMPARE(state.desktops.at(0).id, 1u);
        QCOMPARE(state.desktops.at(0).filterMode, -1);
        QCOMPARE(state.desktops.at(0).hasFilterPattern, false);
        QCOMPARE(state.desktops.at(0).filterPattern, QString());
        QCOMPARE(state.desktops.at(1).filterMode, 2);
        QCOMPARE(state.desktops.at(1).hasFilterPattern, true);
        QCOMPARE(state.desktops.at(1).filterPattern, QStringLiteral("*.txt"));
        QCOMPARE(state.desktops.at(1).positions, kNastyPositions);
        QCOMPARE(state.desktops.at(1).screen, 1);
        QCOMPARE(state.desktops.at(2).type, QStringLiteral("org.kde.plasma.other"));
        QCOMPARE(state.panels.at(0), (PanelInfo{3, 0, QStringLiteral("bottom"), QStringLiteral("none")}));
        QCOMPARE(state.panels.at(1).hiding, QStringLiteral("dodgewindows"));
        QCOMPARE(state.panels.at(2).hiding, QStringLiteral("autohide"));
    }

    /** <summary>parseState ignores blank lines, including ones with only spaces.</summary> */
    void parseStateIgnoresBlankLines()
    {
        const QString out = QStringLiteral("\n\n") + panelLine(3, 0, QStringLiteral("top"), QStringLiteral("none"))
            + QStringLiteral("\n   \n\n");
        PlasmaState state;
        QString error;
        QVERIFY2(PlasmaDesktop::parseState(out, &state, &error), qPrintable(error));
        QCOMPARE(state.panels.size(), 1);
        QCOMPARE(state.desktops.size(), 0);
    }

    /** <summary>parseState with empty output succeeds with nothing in it.</summary> */
    void parseStateEmptyOutput()
    {
        PlasmaState state;
        QString error;
        QVERIFY(PlasmaDesktop::parseState(QString(), &state, &error));
        QVERIFY(state.desktops.isEmpty());
        QVERIFY(state.panels.isEmpty());
    }

    /** <summary>parseState rejects a line that is not JSON, an unknown kind, a non object and a missing field, each with an error sentence.</summary> */
    void parseStateRejectsBadLines_data()
    {
        QTest::addColumn<QString>("output");
        QTest::newRow("not json") << QStringLiteral("this is not json\n");
        QTest::newRow("unknown kind") << QStringLiteral("{\"kind\":\"mystery\",\"id\":1}\n");
        QTest::newRow("not an object") << QStringLiteral("[1,2,3]\n");
        QTest::newRow("panel missing hiding")
            << QStringLiteral("{\"kind\":\"panel\",\"id\":3,\"screen\":0,\"location\":\"top\"}\n");
        QTest::newRow("good line then bad line")
            << panelLine(3, 0, QStringLiteral("top"), QStringLiteral("none")) + QStringLiteral("\nbroken\n");
    }
    /** <summary>Each bad output from the data rows fails to parse with an error sentence.</summary> */
    void parseStateRejectsBadLines()
    {
        QFETCH(QString, output);
        PlasmaState state;
        QString error;
        QVERIFY(!PlasmaDesktop::parseState(output, &state, &error));
        QVERIFY(!error.isEmpty());
    }

    /** <summary>toJson then fromJson gives back an equal state, including positions with a quote, backslash, comma and new line.</summary> */
    void jsonRoundTrip()
    {
        const HiddenState in = sampleState();
        HiddenState out;
        QVERIFY(PlasmaDesktop::fromJson(PlasmaDesktop::toJson(in), &out));
        QCOMPARE(out, in);
        QCOMPARE(out.desktops.at(1).positions, kNastyPositions);
    }

    /** <summary>An inactive empty state also survives the round trip, keeping active false.</summary> */
    void jsonRoundTripInactive()
    {
        HiddenState in;
        in.active = false;
        HiddenState out;
        out.active = true;
        QVERIFY(PlasmaDesktop::fromJson(PlasmaDesktop::toJson(in), &out));
        QCOMPARE(out.active, false);
        QCOMPARE(out, in);
    }

    /** <summary>fromJson rejects bytes that are not the state JSON and leaves the output state alone.</summary> */
    void fromJsonRejectsGarbage_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::newRow("empty") << QByteArray();
        QTest::newRow("text") << QByteArray("not json at all");
        QTest::newRow("array") << QByteArray("[1,2,3]");
        QTest::newRow("truncated") << PlasmaDesktop::toJson(sampleState()).left(20);
    }
    /** <summary>Each garbage input from the data rows is rejected and the output state left alone.</summary> */
    void fromJsonRejectsGarbage()
    {
        QFETCH(QByteArray, bytes);
        const HiddenState before = sampleState();
        HiddenState state = before;
        QVERIFY(!PlasmaDesktop::fromJson(bytes, &state));
        QCOMPARE(state, before);
    }

    /** <summary>hideScript holds the hide pattern, filterMode 1, autohide, and desktopById and panelById for the given ids only.</summary> */
    void hideScriptContents()
    {
        HiddenState s;
        s.active = true;
        DesktopInfo d;
        d.id = 4;
        d.type = QStringLiteral("org.kde.plasma.folder");
        s.desktops << d;
        s.panels << PanelInfo{8, 0, QStringLiteral("top"), QStringLiteral("none")};
        const QString script = PlasmaDesktop::hideScript(s);
        QVERIFY(script.contains(PlasmaDesktop::hidePattern()));
        QVERIFY(script.contains(QStringLiteral("autohide")));
        QVERIFY(matches(script, QStringLiteral("filterMode\\W+1\\b")));
        QVERIFY(matches(script, QStringLiteral("desktopById\\(\\s*4\\s*\\)")));
        QVERIFY(matches(script, QStringLiteral("panelById\\(\\s*8\\s*\\)")));
        QVERIFY(!matches(script, QStringLiteral("desktopById\\(\\s*8\\s*\\)")));
        QVERIFY(!matches(script, QStringLiteral("panelById\\(\\s*4\\s*\\)")));
    }

    /** <summary>hideScript for desktops only names no panel and no autohide, and for panels only has no filter pattern.</summary> */
    void hideScriptPartsAreIndependent()
    {
        HiddenState desktopsOnly;
        DesktopInfo d;
        d.id = 4;
        desktopsOnly.desktops << d;
        const QString a = PlasmaDesktop::hideScript(desktopsOnly);
        QVERIFY(!a.contains(QStringLiteral("autohide")));
        QVERIFY(!a.contains(QStringLiteral("panelById")));

        HiddenState panelsOnly;
        panelsOnly.panels << PanelInfo{8, 0, QStringLiteral("top"), QStringLiteral("none")};
        const QString b = PlasmaDesktop::hideScript(panelsOnly);
        QVERIFY(!b.contains(PlasmaDesktop::hidePattern()));
        QVERIFY(!b.contains(QStringLiteral("desktopById")));
    }

    /** <summary>showScript puts back filterMode 0 and pattern "*" for absent keys.</summary> */
    void showScriptAbsentKeysRestoreDefaults()
    {
        HiddenState s;
        DesktopInfo d;
        d.id = 1;
        s.desktops << d;
        const QString script = PlasmaDesktop::showScript(s);
        QVERIFY(matches(script, QStringLiteral("desktopById\\(\\s*1\\s*\\)")));
        QVERIFY(matches(script, QStringLiteral("filterMode\\W+0\\b")));
        QVERIFY(doubleQuotedLiterals(script).contains(QStringLiteral("*")));
        QVERIFY(!script.contains(PlasmaDesktop::hidePattern()));
    }

    /** <summary>showScript puts back the exact saved filter values, and each panel's saved mode.</summary> */
    void showScriptRestoresSavedValues()
    {
        const QString script = PlasmaDesktop::showScript(sampleState());
        QVERIFY(matches(script, QStringLiteral("filterMode\\W+2\\b")));
        QVERIFY(doubleQuotedLiterals(script).contains(QStringLiteral("*.txt")));
        QVERIFY(matches(script, QStringLiteral("panelById\\(\\s*3\\s*\\)")));
        QVERIFY(matches(script, QStringLiteral("panelById\\(\\s*7\\s*\\)")));
        QVERIFY(doubleQuotedLiterals(script).contains(QStringLiteral("dodgewindows")));
        QVERIFY(doubleQuotedLiterals(script).contains(QStringLiteral("none")));
    }

    /** <summary>showScript writes positions only when the saved positions are non empty.</summary> */
    void showScriptPositionsOnlyWhenNonEmpty()
    {
        HiddenState empty;
        DesktopInfo d;
        d.id = 1;
        empty.desktops << d;
        QVERIFY(!PlasmaDesktop::showScript(empty).contains(QStringLiteral("positions"), Qt::CaseInsensitive));

        HiddenState full = empty;
        full.desktops[0].positions = QStringLiteral("some;text");
        const QString script = PlasmaDesktop::showScript(full);
        QVERIFY(script.contains(QStringLiteral("positions"), Qt::CaseInsensitive));
        QVERIFY(doubleQuotedLiterals(script).contains(QStringLiteral("some;text")));
    }

    /** <summary>A positions text with a quote, backslash, comma and new line survives in the show script as a literal that decodes to the same text.</summary> */
    void showScriptPositionsLiteralDecodes()
    {
        const QString script = PlasmaDesktop::showScript(sampleState());
        QVERIFY2(doubleQuotedLiterals(script).contains(kNastyPositions),
                 "no double quoted literal in the show script decodes to the saved positions");
    }

    /** <summary>shellRcVisibility reads panelVisibility from [PlasmaViews][Panel N].</summary> */
    void shellRcVisibilityReadsGroup()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("rc"));
        writeText(path, "[PlasmaViews][Panel 3]\npanelVisibility=1\n");
        QCOMPARE(PlasmaDesktop::shellRcVisibility(path, 3), 1);
    }

    /** <summary>shellRcVisibility ignores the Defaults subgroup's own panelVisibility.</summary> */
    void shellRcVisibilityIgnoresDefaultsSubgroup()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("rc"));
        writeText(path,
                  "[PlasmaViews][Panel 3]\npanelVisibility=1\n\n"
                  "[PlasmaViews][Panel 3][Defaults]\npanelVisibility=2\n\n"
                  "[PlasmaViews][Panel 4][Defaults]\npanelVisibility=2\n");
        QCOMPARE(PlasmaDesktop::shellRcVisibility(path, 3), 1);
        QCOMPARE(PlasmaDesktop::shellRcVisibility(path, 4), -1);
    }

    /** <summary>shellRcVisibility gives -1 for a missing file, group, key or a value that is not a number.</summary> */
    void shellRcVisibilityMinusOneWhenMissing()
    {
        QTemporaryDir dir;
        QCOMPARE(PlasmaDesktop::shellRcVisibility(dir.filePath(QStringLiteral("nothing")), 3), -1);
        const QString path = dir.filePath(QStringLiteral("rc"));
        writeText(path,
                  "[PlasmaViews][Panel 3]\npanelVisibility=1\n\n"
                  "[PlasmaViews][Panel 5]\nlength=100\n\n"
                  "[PlasmaViews][Panel 6]\npanelVisibility=abc\n");
        QCOMPARE(PlasmaDesktop::shellRcVisibility(path, 9), -1);
        QCOMPARE(PlasmaDesktop::shellRcVisibility(path, 5), -1);
        QCOMPARE(PlasmaDesktop::shellRcVisibility(path, 6), -1);
    }

    /** <summary>Hiding icons only records the Folder View desktops, no panels, runs a hide script, and leaves the other desktop type alone.</summary> */
    void hideIconsOnly()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {}));
        QVERIFY(rig.desk->active());
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        QVERIFY(st.active);
        QCOMPARE(st.desktops.size(), 2);
        QVERIFY(desktopIndex(st.desktops, 1) >= 0);
        QVERIFY(desktopIndex(st.desktops, 2) >= 0);
        QCOMPARE(desktopIndex(st.desktops, 5), -1);
        QVERIFY(st.panels.isEmpty());
        QCOMPARE(rig.fake->hideCount, 1);
        const QString last = rig.fake->scripts.last();
        QVERIFY(!matches(last, QStringLiteral("desktopById\\(\\s*5\\s*\\)")));
        QVERIFY(!last.contains(QStringLiteral("autohide")));
    }

    /** <summary>The state recorded keeps each desktop's original values, so a show can put them back.</summary> */
    void hideRecordsOriginalValues()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {}));
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        const DesktopInfo &b = st.desktops.at(desktopIndex(st.desktops, 2));
        QCOMPARE(b.filterMode, 2);
        QCOMPARE(b.filterPattern, QStringLiteral("*.txt"));
        QCOMPARE(b.positions, kNastyPositions);
        const DesktopInfo &a = st.desktops.at(desktopIndex(st.desktops, 1));
        QCOMPARE(a.filterMode, -1);
        QCOMPARE(a.hasFilterPattern, false);
    }

    /** <summary>Hiding panels only records the chosen panels with their original modes and does not set a filter.</summary> */
    void hidePanelsOnly()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(false, {3, 7}));
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        QVERIFY(st.desktops.isEmpty());
        QCOMPARE(st.panels.size(), 2);
        QCOMPARE(st.panels.at(panelIndex(st.panels, 3)).hiding, QStringLiteral("none"));
        QCOMPARE(st.panels.at(panelIndex(st.panels, 7)).hiding, QStringLiteral("dodgewindows"));
        const QString last = rig.fake->scripts.last();
        QVERIFY(last.contains(QStringLiteral("autohide")));
        QVERIFY(!last.contains(PlasmaDesktop::hidePattern()) || !matches(last, QStringLiteral("desktopById")));
    }

    /** <summary>Hiding icons and panels together records both and runs one hide script.</summary> */
    void hideIconsAndPanels()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {3}));
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        QCOMPARE(st.desktops.size(), 2);
        QCOMPARE(st.panels.size(), 1);
        QCOMPARE(st.panels.at(0).id, 3u);
        QCOMPARE(rig.fake->hideCount, 1);
        const QString last = rig.fake->scripts.last();
        QVERIFY(last.contains(PlasmaDesktop::hidePattern()));
        QVERIFY(matches(last, QStringLiteral("panelById\\(\\s*3\\s*\\)")));
    }

    /** <summary>The hide script run is the one hideScript builds from the recorded state.</summary> */
    void hideRunsHideScriptOfRecordedState()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {3}));
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        QCOMPARE(rig.fake->scripts.last(), PlasmaDesktop::hideScript(st));
    }

    /** <summary>The state file already exists and says active at the moment the hide script reaches Plasma.</summary> */
    void hideWritesStateBeforeChangingPlasma()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {3}));
        QCOMPARE(rig.fake->hideCount, 1);
        QVERIFY(rig.fake->stateExistedAtHide);
        QVERIFY(rig.fake->stateActiveAtHide);
    }

    /** <summary>A panel already on auto hide is not recorded and no script touches it.</summary> */
    void hideLeavesAutohidePanelAlone()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {9}));
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        QCOMPARE(panelIndex(st.panels, 9), -1);
        QVERIFY(!matches(rig.fake->scripts.last(), QStringLiteral("panelById\\(\\s*9\\s*\\)")));
    }

    /** <summary>A panel id Plasma does not report is skipped without failing the hide.</summary> */
    void hideSkipsUnknownPanel()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {42, 3}));
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        QCOMPARE(panelIndex(st.panels, 42), -1);
        QVERIFY(panelIndex(st.panels, 3) >= 0);
        QVERIFY(!matches(rig.fake->scripts.last(), QStringLiteral("panelById\\(\\s*42\\s*\\)")));
    }

    /** <summary>A panel reading none whose shell settings visibility is 3 is left alone, not recorded, named in lastError, while the rest still hides.</summary> */
    void hideLeavesWindowsGoBelowPanelAlone()
    {
        Rig rig;
        writeText(rig.shellRcPath, "[PlasmaViews][Panel 3]\npanelVisibility=3\n");
        QVERIFY(rig.desk->hide(true, {3, 7}));
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        QCOMPARE(panelIndex(st.panels, 3), -1);
        QVERIFY(panelIndex(st.panels, 7) >= 0);
        QCOMPARE(st.desktops.size(), 2);
        QVERIFY(rig.desk->lastError().contains(QStringLiteral("3")));
        QVERIFY(!matches(rig.fake->scripts.last(), QStringLiteral("panelById\\(\\s*3\\s*\\)")));
        QVERIFY(rig.desk->active());
    }

    /** <summary>A panel reading none with shell settings visibility 0 is hidden and recorded as none.</summary> */
    void hideHidesAlwaysVisiblePanel()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(false, {3}));
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        QCOMPARE(st.panels.size(), 1);
        QCOMPARE(st.panels.at(0).hiding, QStringLiteral("none"));
    }

    /**
     * <summary>Hiding when already active reads nothing and runs the recorded hide again, unchanged by the new arguments, and returns true.</summary>
     * <remarks>Changed by the implementer on 30/11/2026 after the devil's advocate review: the spec first said an active hide does nothing, which left Plasma visible after a crash between the state write and the hide script. The test writer's original asserted no script ran.</remarks>
     */
    void hideWhenActiveReappliesRecordedHide()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {}));
        const QString first = rig.fake->scripts.last();
        const int calls = int(rig.fake->scripts.size());
        QVERIFY(rig.desk->hide(true, {3}));
        QCOMPARE(int(rig.fake->scripts.size()), calls + 1);
        QCOMPARE(rig.fake->scripts.last(), first);
        QVERIFY(rig.desk->active());
    }

    /**
     * <summary>A positions text holding the two Unicode line separators still makes a show script whose literal decodes back exactly, with the separators escaped rather than raw.</summary>
     * <remarks>Added by the implementer on 30/11/2026 after the devil's advocate found a raw separator broke the whole script in a script engine.</remarks>
     */
    void showScriptEscapesLineSeparators()
    {
        HiddenState state;
        state.active = true;
        DesktopInfo d;
        d.id = 1;
        d.type = QStringLiteral("org.kde.plasma.folder");
        d.positions = QStringLiteral("a") + QChar(0x2028) + QStringLiteral("b") + QChar(0x2029) + QStringLiteral("c");
        state.desktops.append(d);
        const QString script = PlasmaDesktop::showScript(state);
        QVERIFY(!script.contains(QChar(0x2028)));
        QVERIFY(!script.contains(QChar(0x2029)));
        QVERIFY(script.contains(QStringLiteral("\\u2028")));
        QVERIFY(script.contains(QStringLiteral("\\u2029")));
    }

    /**
     * <summary>A state file that is not valid JSON is moved aside, not left to be written over, and lastError says so from construction.</summary>
     * <remarks>Added by the implementer on 30/11/2026 after the devil's advocate review.</remarks>
     */
    void corruptStateFileMovedAside()
    {
        QTemporaryDir dir;
        const QString statePath = dir.filePath(QStringLiteral("hidden-state.json"));
        writeText(statePath, "{broken");
        PlasmaDesktop desk(std::make_unique<FakeRunner>(), statePath, dir.filePath(QStringLiteral("plasmashellrc")));
        QVERIFY(!desk.active());
        QVERIFY(!desk.lastError().isEmpty());
        QVERIFY(!QFileInfo::exists(statePath));
        const QStringList aside = QDir(dir.path()).entryList({QStringLiteral("hidden-state.json.broken-*")});
        QCOMPARE(aside.size(), 1);
    }

    /** <summary>Hiding with nothing asked for writes no state file, stays inactive and returns true.</summary> */
    void hideNothingAskedWritesNothing()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(false, {}));
        QVERIFY(!QFileInfo::exists(rig.statePath));
        QVERIFY(!rig.desk->active());
        QCOMPARE(rig.fake->changingScripts(), 0);
    }

    /** <summary>A failed read changes nothing in Plasma, writes no state and returns false with an error.</summary> */
    void hideFailedReadChangesNothing()
    {
        Rig rig;
        rig.fake->failCalls.insert(1);
        QVERIFY(!rig.desk->hide(true, {3}));
        QVERIFY(!rig.desk->active());
        QVERIFY(!QFileInfo::exists(rig.statePath));
        QCOMPARE(rig.fake->changingScripts(), 0);
        QVERIFY(!rig.desk->lastError().isEmpty());
    }

    /** <summary>A failed hide script returns false, leaves the state active and sets an error, so a show can still put back.</summary> */
    void hideFailedScriptLeavesStateActive()
    {
        Rig rig;
        rig.fake->failCalls.insert(2);
        QVERIFY(!rig.desk->hide(true, {3}));
        QVERIFY(rig.desk->active());
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        QVERIFY(st.active);
        QVERIFY(!rig.desk->lastError().isEmpty());
    }

    /** <summary>A new controller on an existing active state file reports active true from the start.</summary> */
    void newInstanceReadsActiveStateFile()
    {
        QTemporaryDir dir;
        const QString statePath = dir.filePath(QStringLiteral("hidden-state.json"));
        writeText(statePath, PlasmaDesktop::toJson(sampleState()));
        PlasmaDesktop desk(std::make_unique<FakeRunner>(), statePath, dir.filePath(QStringLiteral("rc")));
        QVERIFY(desk.active());
    }

    /** <summary>A new controller after a real hide, on the same state file, is active.</summary> */
    void newInstanceAfterHideIsActive()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {}));
        PlasmaDesktop second(std::make_unique<FakeRunner>(), rig.statePath, rig.shellRcPath);
        QVERIFY(second.active());
    }

    /** <summary>A new controller with no state file is inactive and changes nothing in Plasma.</summary> */
    void newInstanceWithoutFileIsInactive()
    {
        Rig rig;
        QVERIFY(!rig.desk->active());
        QVERIFY(rig.fake->scripts.isEmpty());
    }

    /** <summary>Showing with nothing active returns true and runs no script.</summary> */
    void showWhenInactiveRunsNothing()
    {
        Rig rig;
        QVERIFY(rig.desk->show());
        QVERIFY(rig.fake->scripts.isEmpty());
        QVERIFY(!rig.desk->active());
    }

    /** <summary>Showing runs the show script for the recorded state, writes the state inactive and keeps the file.</summary> */
    void showPutsBackAndKeepsFile()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {3, 7}));
        HiddenState saved;
        QVERIFY(loadState(rig.statePath, &saved));
        QSignalSpy verified(rig.desk.get(), &PlasmaDesktop::verified);
        QVERIFY(rig.desk->show());
        QCOMPARE(rig.fake->scripts.last(), PlasmaDesktop::showScript(saved));
        QVERIFY(!rig.desk->active());
        QVERIFY(QFileInfo::exists(rig.statePath));
        HiddenState after;
        QVERIFY(loadState(rig.statePath, &after));
        QVERIFY(!after.active);
        QVERIFY(verified.wait(5000));
    }

    /** <summary>A failed show script returns false, keeps the state active and sets an error, and a later show tries again.</summary> */
    void showFailureKeepsStateActive()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {}));
        rig.fake->failCalls.insert(int(rig.fake->scripts.size()) + 1);
        QVERIFY(!rig.desk->show());
        QVERIFY(rig.desk->active());
        QVERIFY(!rig.desk->lastError().isEmpty());
        HiddenState st;
        QVERIFY(loadState(rig.statePath, &st));
        QVERIFY(st.active);

        QSignalSpy verified(rig.desk.get(), &PlasmaDesktop::verified);
        QVERIFY(rig.desk->show());
        QVERIFY(!rig.desk->active());
        QVERIFY(verified.wait(5000));
    }

    /** <summary>A show after a restart puts back a hide left active in the state file.</summary> */
    void showAfterRestartPutsBack()
    {
        Rig rig;
        QVERIFY(rig.desk->hide(true, {}));
        auto runner = std::make_unique<FakeRunner>();
        FakeRunner *fake = runner.get();
        fake->readOutput = plasmaOutput();
        PlasmaDesktop second(std::move(runner), rig.statePath, rig.shellRcPath);
        second.setVerifyDelayMs(0);
        QSignalSpy verified(&second, &PlasmaDesktop::verified);
        QVERIFY(second.active());
        QVERIFY(second.show());
        QVERIFY(!second.active());
        QCOMPARE(fake->changingScripts(), 1);
        QVERIFY(verified.wait(5000));
    }

    /** <summary>When the check after a show reads the saved positions, nothing is written back and lastReport stays empty.</summary> */
    void verifyUnchangedPositionsWritesNothing()
    {
        Rig rig(plasmaOutput(QStringLiteral("one"), kNastyPositions));
        QVERIFY(rig.desk->hide(true, {}));
        QSignalSpy verified(rig.desk.get(), &PlasmaDesktop::verified);
        QVERIFY(rig.desk->show());
        const int afterShow = int(rig.fake->scripts.size());
        QVERIFY(verified.wait(5000));
        QCOMPARE(int(rig.fake->scripts.size()), afterShow + 1);
        QCOMPARE(rig.fake->scripts.last(), PlasmaDesktop::readScript());
        QVERIFY(rig.desk->lastReport().isEmpty());
    }

    /** <summary>When the check reads different positions, a script writing the saved ones back is run and lastReport says so.</summary> */
    void verifyChangedPositionsWritesBack()
    {
        Rig rig(plasmaOutput(QStringLiteral("one"), kNastyPositions));
        QVERIFY(rig.desk->hide(true, {}));
        rig.fake->readOutput = plasmaOutput(QStringLiteral("one"), QStringLiteral("moved"));
        QSignalSpy verified(rig.desk.get(), &PlasmaDesktop::verified);
        QVERIFY(rig.desk->show());
        const int afterShow = int(rig.fake->scripts.size());
        QVERIFY(verified.wait(5000));
        QCOMPARE(int(rig.fake->scripts.size()), afterShow + 2);
        const QString last = rig.fake->scripts.last();
        QVERIFY(last != PlasmaDesktop::readScript());
        QVERIFY(matches(last, QStringLiteral("desktopById\\(\\s*2\\s*\\)")));
        QVERIFY(doubleQuotedLiterals(last).contains(kNastyPositions));
        QVERIFY(!rig.desk->lastReport().isEmpty());
    }

    /** <summary>panels returns one map per panel with id, screen, location and hiding, and is empty with an error when Plasma cannot be read.</summary> */
    void panelsListsPlasmaPanels()
    {
        Rig rig;
        const QVariantList list = rig.desk->panels();
        QCOMPARE(list.size(), 3);
        const QVariantMap first = list.at(0).toMap();
        QCOMPARE(first.value(QStringLiteral("id")).toUInt(), 3u);
        QCOMPARE(first.value(QStringLiteral("screen")).toInt(), 0);
        QCOMPARE(first.value(QStringLiteral("location")).toString(), QStringLiteral("bottom"));
        QCOMPARE(first.value(QStringLiteral("hiding")).toString(), QStringLiteral("none"));

        Rig failing;
        failing.fake->failCalls.insert(1);
        QVERIFY(failing.desk->panels().isEmpty());
        QVERIFY(!failing.desk->lastError().isEmpty());
    }

    /**
     * <summary>
     * A desktop already showing Draggables' own hide filter, left by a hide whose
     * state file was lost, is recorded as having no filter, so a show makes its
     * icons visible rather than putting "hidden" back. A missing plasmashellrc
     * entry for a panel reading "none" counts as always visible, so it is hidden.
     * </summary>
     * <remarks>Added by the implementer after the spec only tests, for the two header corrections made on 30/11/2026.</remarks>
     */
    void hideTreatsLeftoverFilterAsAbsent()
    {
        const QString folder = QStringLiteral("org.kde.plasma.folder");
        const QString output = desktopLine(1, 0, folder, 1, true, PlasmaDesktop::hidePattern(), QString()) + QLatin1Char('\n')
            + panelLine(4, 0, QStringLiteral("top"), QStringLiteral("none")) + QLatin1Char('\n');
        Rig rig(output);
        QVERIFY(rig.desk->hide(true, {4}));
        HiddenState state;
        QFile file(rig.statePath);
        QVERIFY(file.open(QIODevice::ReadOnly));
        QVERIFY(PlasmaDesktop::fromJson(file.readAll(), &state));
        QCOMPARE(state.desktops.size(), 1);
        QCOMPARE(state.desktops.first().filterMode, -1);
        QVERIFY(!state.desktops.first().hasFilterPattern);
        QCOMPARE(state.panels.size(), 1);
        QCOMPARE(state.panels.first().id, 4u);
        const QString show = PlasmaDesktop::showScript(state);
        QVERIFY(show.contains(QStringLiteral("\"*\"")));
        QVERIFY(!show.contains(PlasmaDesktop::hidePattern()));
    }
};

QTEST_GUILESS_MAIN(TstPlasmaDesktop)
#include "tst_plasmadesktop.moc"
