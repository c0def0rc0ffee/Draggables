/**
 * <summary>
 * Unit tests for the four look fields of milestone 6, borderColour,
 * borderOpacity, borderWidth and titleHeight: on Appearance, and as keys of
 * the settings file through BoxSettings::load and BoxSettings::save.
 * </summary>
 * <remarks>
 * Written from PLAN.md section 15.6 by a spec only test writer, without
 * reading the implementation. Every file lives in a QTemporaryDir, so the
 * user's own settings are never touched. A wrong or missing value on a
 * look key makes the whole file an error, so each bad value is tried in
 * [General] and in a box group.
 * </remarks>
 */

#include "BoxList.h"
#include "BoxSettings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

namespace {

/**
 * <summary>Writes a whole text file, replacing any content.</summary>
 * <param name="path">Absolute path.</param>
 * <param name="text">The text to write.</param>
 */
void writeText(const QString &path, const QString &text)
{
    QFile file(path);
    QVERIFY2(file.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(file.errorString()));
    file.write(text.toUtf8());
    file.close();
}

/**
 * <summary>Builds a settings file with one valid box.</summary>
 * <param name="general">Extra lines for [General], each ending in a new line.</param>
 * <param name="box">Extra lines for [Box1], each ending in a new line.</param>
 * <returns>The file text.</returns>
 */
QString fileText(const QString &general, const QString &box)
{
    return QStringLiteral("[General]\niconSize=48\nhidden=false\nstartWithSession=true\n") + general
        + QStringLiteral("\n[Box1]\nfolder=/box/one\ntitle=Work\nx=10\ny=10\nwidth=300\nheight=200\nrolled=false\n") + box;
}

/**
 * <summary>A box with the given look, for saving.</summary>
 * <param name="look">The box's own look.</param>
 * <returns>The box.</returns>
 */
Box boxWith(const Appearance &look)
{
    Box box;
    box.id = 1;
    box.folder = QStringLiteral("/box/one");
    box.title = QStringLiteral("Work");
    box.rect = QRect(10, 10, 300, 200);
    box.look = look;
    return box;
}

/**
 * <summary>An Appearance with every field the four new ones unset.</summary>
 * <returns>A default constructed look.</returns>
 */
Appearance blank()
{
    return Appearance();
}

} // namespace

/**
 * <summary>Test class for the four look fields and their file keys.</summary>
 * <remarks>Each slot checks one stated rule of PLAN.md section 15.6.</remarks>
 */
class TstBorders : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    int m_counter = 0;

    /**
     * <summary>A new file name inside the temporary folder.</summary>
     * <returns>An absolute path that does not exist yet.</returns>
     */
    QString freshPath()
    {
        return m_dir.filePath(QStringLiteral("rc%1").arg(++m_counter));
    }

    /**
     * <summary>Writes text to a fresh file and loads it.</summary>
     * <param name="text">The file text.</param>
     * <returns>What load returned.</returns>
     */
    SettingsData loadText(const QString &text)
    {
        const QString path = freshPath();
        writeText(path, text);
        return BoxSettings::load(path);
    }

private Q_SLOTS:
    /** <summary>The temporary folder must exist for the file tests to mean anything.</summary> */
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
    }

    // Appearance: unset defaults and isEmpty

    /** <summary>A new Appearance has the four new fields unset: empty colour, opacity and width below 0, height 0.</summary> */
    void newAppearanceIsUnset()
    {
        const Appearance a;
        QVERIFY(a.borderColour.isEmpty());
        QVERIFY(a.borderOpacity < 0);
        QVERIFY(a.borderWidth < 0);
        QVERIFY(a.titleHeight <= 0);
        QVERIFY(a.isEmpty());
    }

    /** <summary>Setting only borderColour makes the look not empty.</summary> */
    void isEmptyFalseForBorderColour()
    {
        Appearance a;
        a.borderColour = QStringLiteral("#112233");
        QVERIFY(!a.isEmpty());
    }

    /** <summary>Setting only borderOpacity, even to 0, makes the look not empty.</summary> */
    void isEmptyFalseForBorderOpacity()
    {
        Appearance a;
        a.borderOpacity = 0.0;
        QVERIFY(!a.isEmpty());
    }

    /** <summary>Setting only borderWidth, even to 0, makes the look not empty.</summary> */
    void isEmptyFalseForBorderWidth()
    {
        Appearance a;
        a.borderWidth = 0;
        QVERIFY(!a.isEmpty());
    }

    /** <summary>Setting only titleHeight makes the look not empty.</summary> */
    void isEmptyFalseForTitleHeight()
    {
        Appearance a;
        a.titleHeight = 24;
        QVERIFY(!a.isEmpty());
    }

    // Appearance: systemDefaults

    /** <summary>systemDefaults carries the shipped border and title height: white, 0.18, 1 pixel, 32 pixels.</summary> */
    void systemDefaultsValues()
    {
        const Appearance d = Appearance::systemDefaults();
        QCOMPARE(d.borderColour.toLower(), QStringLiteral("#ffffff"));
        QCOMPARE(d.borderOpacity, 0.18);
        QCOMPARE(d.borderWidth, 1);
        QCOMPARE(d.titleHeight, 32);
    }

    // Appearance: resolved

    /** <summary>An unset look resolves to the fallback for all four fields.</summary> */
    void resolvedUnsetTakesFallback()
    {
        Appearance fallback = Appearance::systemDefaults();
        fallback.borderColour = QStringLiteral("#010203");
        fallback.borderOpacity = 0.5;
        fallback.borderWidth = 4;
        fallback.titleHeight = 60;
        const Appearance r = blank().resolved(fallback);
        QCOMPARE(r.borderColour, QStringLiteral("#010203"));
        QCOMPARE(r.borderOpacity, 0.5);
        QCOMPARE(r.borderWidth, 4);
        QCOMPARE(r.titleHeight, 60);
    }

    /** <summary>A set look keeps its own four fields over the fallback.</summary> */
    void resolvedSetKeepsOwn()
    {
        Appearance own;
        own.borderColour = QStringLiteral("#aabbcc");
        own.borderOpacity = 0.9;
        own.borderWidth = 8;
        own.titleHeight = 96;
        const Appearance r = own.resolved(Appearance::systemDefaults());
        QCOMPARE(r.borderColour, QStringLiteral("#aabbcc"));
        QCOMPARE(r.borderOpacity, 0.9);
        QCOMPARE(r.borderWidth, 8);
        QCOMPARE(r.titleHeight, 96);
    }

    /** <summary>A borderOpacity of 0 and a borderWidth of 0 are set values and are not replaced by the fallback.</summary> */
    void resolvedZeroIsSet()
    {
        Appearance own;
        own.borderOpacity = 0.0;
        own.borderWidth = 0;
        const Appearance r = own.resolved(Appearance::systemDefaults());
        QCOMPARE(r.borderOpacity, 0.0);
        QCOMPARE(r.borderWidth, 0);
    }

    /** <summary>Each of the four fields resolves independently of the others.</summary> */
    void resolvedFieldsIndependent()
    {
        Appearance own;
        own.borderWidth = 3;
        const Appearance sys = Appearance::systemDefaults();
        const Appearance r = own.resolved(sys);
        QCOMPARE(r.borderWidth, 3);
        QCOMPARE(r.borderColour, sys.borderColour);
        QCOMPARE(r.borderOpacity, sys.borderOpacity);
        QCOMPARE(r.titleHeight, sys.titleHeight);
    }

    // Appearance: toMap

    /** <summary>toMap of a set look has the four keys named after the fields, with the values.</summary> */
    void toMapHasFourKeys()
    {
        Appearance a;
        a.borderColour = QStringLiteral("#123456");
        a.borderOpacity = 0.25;
        a.borderWidth = 5;
        a.titleHeight = 70;
        const QVariantMap m = a.toMap();
        QVERIFY(m.contains(QStringLiteral("borderColour")));
        QVERIFY(m.contains(QStringLiteral("borderOpacity")));
        QVERIFY(m.contains(QStringLiteral("borderWidth")));
        QVERIFY(m.contains(QStringLiteral("titleHeight")));
        QCOMPARE(m.value(QStringLiteral("borderColour")).toString(), QStringLiteral("#123456"));
        QCOMPARE(m.value(QStringLiteral("borderOpacity")).toDouble(), 0.25);
        QCOMPARE(m.value(QStringLiteral("borderWidth")).toInt(), 5);
        QCOMPARE(m.value(QStringLiteral("titleHeight")).toInt(), 70);
    }

    /** <summary>toMap then fromMap returns the same look for a fully set look.</summary> */
    void mapRoundTrip()
    {
        const Appearance a = Appearance::systemDefaults();
        QCOMPARE(Appearance::fromMap(a.toMap()), a);
    }

    /** <summary>toMap then fromMap keeps an unset look unset, so an empty look stays empty.</summary> */
    void mapRoundTripUnset()
    {
        const Appearance back = Appearance::fromMap(blank().toMap());
        QVERIFY(back.isEmpty());
        QCOMPARE(back, blank());
    }

    // Appearance: fromMap, missing keys and edges

    /** <summary>fromMap of an empty map leaves all four fields unset.</summary> */
    void fromMapMissingKeysUnset()
    {
        const Appearance a = Appearance::fromMap(QVariantMap());
        QVERIFY(a.borderColour.isEmpty());
        QVERIFY(a.borderOpacity < 0);
        QVERIFY(a.borderWidth < 0);
        QVERIFY(a.titleHeight <= 0);
    }

    /** <summary>fromMap accepts a borderColour of the form "#rrggbb".</summary> */
    void fromMapColourValid()
    {
        const Appearance a = Appearance::fromMap({{QStringLiteral("borderColour"), QStringLiteral("#0a1B2c")}});
        QCOMPARE(a.borderColour.toLower(), QStringLiteral("#0a1b2c"));
    }

    /** <summary>fromMap leaves borderColour unset for text that is not "#rrggbb".</summary> */
    void fromMapColourInvalid_data()
    {
        QTest::addColumn<QString>("text");
        QTest::newRow("name") << QStringLiteral("red");
        QTest::newRow("short") << QStringLiteral("#fff");
        QTest::newRow("no hash") << QStringLiteral("ffffff");
        QTest::newRow("not hex") << QStringLiteral("#12345g");
        QTest::newRow("too long") << QStringLiteral("#1234567");
        QTest::newRow("alpha") << QStringLiteral("#11223344");
        QTest::newRow("empty") << QString();
    }
    /** <summary>fromMap leaves borderColour unset for each malformed colour in the data table.</summary> */
    void fromMapColourInvalid()
    {
        QFETCH(QString, text);
        const Appearance a = Appearance::fromMap({{QStringLiteral("borderColour"), text}});
        QVERIFY(a.borderColour.isEmpty());
    }

    /** <summary>fromMap leaves borderColour unset for a value that is not text.</summary> */
    void fromMapColourWrongKind()
    {
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderColour"), 5}}).borderColour.isEmpty());
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderColour"), true}}).borderColour.isEmpty());
    }

    /** <summary>fromMap accepts borderOpacity at both ends, 0 and 1, and inside the range.</summary> */
    void fromMapOpacityEdges()
    {
        QCOMPARE(Appearance::fromMap({{QStringLiteral("borderOpacity"), 0.0}}).borderOpacity, 0.0);
        QCOMPARE(Appearance::fromMap({{QStringLiteral("borderOpacity"), 1.0}}).borderOpacity, 1.0);
        QCOMPARE(Appearance::fromMap({{QStringLiteral("borderOpacity"), 0.5}}).borderOpacity, 0.5);
    }

    /** <summary>fromMap leaves borderOpacity unset just outside 0 to 1.</summary> */
    void fromMapOpacityOutOfRange()
    {
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderOpacity"), -0.01}}).borderOpacity < 0);
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderOpacity"), 1.01}}).borderOpacity < 0);
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderOpacity"), 50.0}}).borderOpacity < 0);
    }

    /** <summary>fromMap leaves borderOpacity unset for a value of the wrong kind.</summary> */
    void fromMapOpacityWrongKind()
    {
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderOpacity"), QStringLiteral("abc")}}).borderOpacity < 0);
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderOpacity"), QVariant()}}).borderOpacity < 0);
    }

    /** <summary>fromMap accepts borderWidth from 0 to 8 inclusive.</summary> */
    void fromMapWidthEdges()
    {
        for (int w = 0; w <= 8; ++w)
            QCOMPARE(Appearance::fromMap({{QStringLiteral("borderWidth"), w}}).borderWidth, w);
    }

    /** <summary>fromMap leaves borderWidth unset for -1 and 9, just outside 0 to 8.</summary> */
    void fromMapWidthOutOfRange()
    {
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderWidth"), -1}}).borderWidth < 0);
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderWidth"), 9}}).borderWidth < 0);
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderWidth"), 1000}}).borderWidth < 0);
    }

    /** <summary>fromMap leaves borderWidth unset for a fraction or the wrong kind.</summary> */
    void fromMapWidthNotWhole()
    {
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderWidth"), 1.5}}).borderWidth < 0);
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderWidth"), QStringLiteral("abc")}}).borderWidth < 0);
        QVERIFY(Appearance::fromMap({{QStringLiteral("borderWidth"), QVariant()}}).borderWidth < 0);
    }

    /** <summary>fromMap accepts titleHeight at 24, 32 and 96, the edges and the standard.</summary> */
    void fromMapTitleHeightEdges()
    {
        QCOMPARE(Appearance::fromMap({{QStringLiteral("titleHeight"), 24}}).titleHeight, 24);
        QCOMPARE(Appearance::fromMap({{QStringLiteral("titleHeight"), 32}}).titleHeight, 32);
        QCOMPARE(Appearance::fromMap({{QStringLiteral("titleHeight"), 96}}).titleHeight, 96);
    }

    /** <summary>fromMap leaves titleHeight unset for 23, 97, 0 and negative values.</summary> */
    void fromMapTitleHeightOutOfRange()
    {
        for (const int h : {23, 97, 0, -5, 5000})
            QVERIFY2(Appearance::fromMap({{QStringLiteral("titleHeight"), h}}).titleHeight <= 0, qPrintable(QString::number(h)));
    }

    /** <summary>fromMap leaves titleHeight unset for a fraction or the wrong kind.</summary> */
    void fromMapTitleHeightNotWhole()
    {
        QVERIFY(Appearance::fromMap({{QStringLiteral("titleHeight"), 40.5}}).titleHeight <= 0);
        QVERIFY(Appearance::fromMap({{QStringLiteral("titleHeight"), QStringLiteral("abc")}}).titleHeight <= 0);
        QVERIFY(Appearance::fromMap({{QStringLiteral("titleHeight"), QVariant()}}).titleHeight <= 0);
    }

    /** <summary>One bad new field does not unset a good one beside it.</summary> */
    void fromMapFieldsIndependent()
    {
        QVariantMap m;
        m.insert(QStringLiteral("borderWidth"), 99);
        m.insert(QStringLiteral("titleHeight"), 50);
        const Appearance a = Appearance::fromMap(m);
        QVERIFY(a.borderWidth < 0);
        QCOMPARE(a.titleHeight, 50);
    }

    // Settings file: General

    /** <summary>A file with none of the four keys loads with General defaults equal to systemDefaults and every box look unset.</summary> */
    void fileAbsentKeys()
    {
        const SettingsData d = loadText(fileText(QString(), QString()));
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        const Appearance sys = Appearance::systemDefaults();
        QCOMPARE(d.defaults.borderColour.toLower(), sys.borderColour.toLower());
        QCOMPARE(d.defaults.borderOpacity, sys.borderOpacity);
        QCOMPARE(d.defaults.borderWidth, sys.borderWidth);
        QCOMPARE(d.defaults.titleHeight, sys.titleHeight);
        QCOMPARE(d.boxes.size(), 1);
        QVERIFY(d.boxes.first().look.borderColour.isEmpty());
        QVERIFY(d.boxes.first().look.borderOpacity < 0);
        QVERIFY(d.boxes.first().look.borderWidth < 0);
        QVERIFY(d.boxes.first().look.titleHeight <= 0);
    }

    /** <summary>The four General keys are read into the defaults.</summary> */
    void fileGeneralValues()
    {
        const SettingsData d = loadText(fileText(
            QStringLiteral("borderColour=#102030\nborderOpacity=0.4\nborderWidth=6\ntitleHeight=48\n"), QString()));
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        QCOMPARE(d.defaults.borderColour.toLower(), QStringLiteral("#102030"));
        QCOMPARE(d.defaults.borderOpacity, 0.4);
        QCOMPARE(d.defaults.borderWidth, 6);
        QCOMPARE(d.defaults.titleHeight, 48);
        QVERIFY(d.boxes.first().look.borderWidth < 0);
    }

    /** <summary>Each General key may be present alone, the rest taking the system defaults.</summary> */
    void fileGeneralOneKeyAlone()
    {
        const SettingsData d = loadText(fileText(QStringLiteral("titleHeight=80\n"), QString()));
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        QCOMPARE(d.defaults.titleHeight, 80);
        QCOMPARE(d.defaults.borderWidth, Appearance::systemDefaults().borderWidth);
    }

    /** <summary>A General colour is read in either letter case.</summary> */
    void fileColourCaseInsensitive()
    {
        const SettingsData d = loadText(fileText(QStringLiteral("borderColour=#AABBCC\n"), QString()));
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        QCOMPARE(d.defaults.borderColour.toLower(), QStringLiteral("#aabbcc"));
    }

    /** <summary>An empty borderColour means unset, so General takes the system default and a box follows the defaults.</summary> */
    void fileEmptyColourIsUnset()
    {
        const SettingsData g = loadText(fileText(QStringLiteral("borderColour=\n"), QString()));
        QVERIFY2(g.error.isEmpty(), qPrintable(g.error));
        QCOMPARE(g.defaults.borderColour.toLower(), Appearance::systemDefaults().borderColour.toLower());
        const SettingsData b = loadText(fileText(QString(), QStringLiteral("borderColour=\n")));
        QVERIFY2(b.error.isEmpty(), qPrintable(b.error));
        QVERIFY(b.boxes.first().look.borderColour.isEmpty());
    }

    /** <summary>The edges of every range are accepted in General: opacity 0 and 1, width 0 and 8, height 24 and 96.</summary> */
    void fileGeneralEdgesAccepted()
    {
        SettingsData lo = loadText(fileText(QStringLiteral("borderOpacity=0\nborderWidth=0\ntitleHeight=24\n"), QString()));
        QVERIFY2(lo.error.isEmpty(), qPrintable(lo.error));
        QCOMPARE(lo.defaults.borderOpacity, 0.0);
        QCOMPARE(lo.defaults.borderWidth, 0);
        QCOMPARE(lo.defaults.titleHeight, 24);
        SettingsData hi = loadText(fileText(QStringLiteral("borderOpacity=1\nborderWidth=8\ntitleHeight=96\n"), QString()));
        QVERIFY2(hi.error.isEmpty(), qPrintable(hi.error));
        QCOMPARE(hi.defaults.borderOpacity, 1.0);
        QCOMPARE(hi.defaults.borderWidth, 8);
        QCOMPARE(hi.defaults.titleHeight, 96);
    }

    // Settings file: bad values

    /** <summary>A bad value for any of the four keys in [General] makes the whole file an error with no boxes.</summary> */
    void fileBadGeneralValue_data()
    {
        QTest::addColumn<QString>("line");
        QTest::newRow("colour name") << QStringLiteral("borderColour=red");
        QTest::newRow("colour short") << QStringLiteral("borderColour=#fff");
        QTest::newRow("colour no hash") << QStringLiteral("borderColour=ffffff");
        QTest::newRow("colour not hex") << QStringLiteral("borderColour=#12345g");
        QTest::newRow("colour long") << QStringLiteral("borderColour=#1234567");
        QTest::newRow("opacity high") << QStringLiteral("borderOpacity=1.01");
        QTest::newRow("opacity low") << QStringLiteral("borderOpacity=-0.01");
        QTest::newRow("opacity text") << QStringLiteral("borderOpacity=abc");
        QTest::newRow("width high") << QStringLiteral("borderWidth=9");
        QTest::newRow("width low") << QStringLiteral("borderWidth=-1");
        QTest::newRow("width fraction") << QStringLiteral("borderWidth=1.5");
        QTest::newRow("width text") << QStringLiteral("borderWidth=abc");
        QTest::newRow("height low") << QStringLiteral("titleHeight=23");
        QTest::newRow("height high") << QStringLiteral("titleHeight=97");
        QTest::newRow("height zero") << QStringLiteral("titleHeight=0");
        QTest::newRow("height fraction") << QStringLiteral("titleHeight=40.5");
        QTest::newRow("height text") << QStringLiteral("titleHeight=abc");
    }
    /** <summary>A bad value for any of the four keys in General makes the whole file an error, as the data table lists.</summary> */
    void fileBadGeneralValue()
    {
        QFETCH(QString, line);
        const SettingsData d = loadText(fileText(line + QLatin1Char('\n'), QString()));
        QVERIFY(!d.error.isEmpty());
        QVERIFY(d.boxes.isEmpty());
    }

    /** <summary>A bad value for any of the four keys in a box group makes the whole file an error with no boxes.</summary> */
    void fileBadBoxValue_data()
    {
        fileBadGeneralValue_data();
    }
    /** <summary>A bad value for any of the four keys in a box group makes the whole file an error, as the data table lists.</summary> */
    void fileBadBoxValue()
    {
        QFETCH(QString, line);
        const SettingsData d = loadText(fileText(QString(), line + QLatin1Char('\n')));
        QVERIFY(!d.error.isEmpty());
        QVERIFY(d.boxes.isEmpty());
    }

    /** <summary>An error file leaves the General defaults at the system defaults, as for every other bad file.</summary> */
    void fileErrorKeepsDefaults()
    {
        const SettingsData d = loadText(fileText(QStringLiteral("titleHeight=50\nborderWidth=99\n"), QString()));
        QVERIFY(!d.error.isEmpty());
        QCOMPARE(d.defaults.titleHeight, Appearance::systemDefaults().titleHeight);
    }

    // Settings file: per box

    /** <summary>The four keys in a box group are read into that box's look alone.</summary> */
    void fileBoxValues()
    {
        const SettingsData d = loadText(fileText(QString(),
            QStringLiteral("borderColour=#445566\nborderOpacity=0.75\nborderWidth=2\ntitleHeight=60\n")));
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        const Appearance &look = d.boxes.first().look;
        QCOMPARE(look.borderColour.toLower(), QStringLiteral("#445566"));
        QCOMPARE(look.borderOpacity, 0.75);
        QCOMPARE(look.borderWidth, 2);
        QCOMPARE(look.titleHeight, 60);
        QCOMPARE(d.defaults.titleHeight, Appearance::systemDefaults().titleHeight);
    }

    /** <summary>A box value overrides General for that box and leaves the General value in the defaults.</summary> */
    void fileBoxOverridesGeneral()
    {
        const SettingsData d = loadText(fileText(QStringLiteral("borderWidth=4\n"), QStringLiteral("borderWidth=0\n")));
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        QCOMPARE(d.defaults.borderWidth, 4);
        QCOMPARE(d.boxes.first().look.borderWidth, 0);
    }

    /** <summary>Box values set on one box do not leak to the next box.</summary> */
    void fileBoxValuesDoNotLeak()
    {
        const QString text = fileText(QString(), QStringLiteral("titleHeight=70\n"))
            + QStringLiteral("\n[Box2]\nfolder=/box/two\ntitle=Play\nx=20\ny=20\nwidth=300\nheight=200\nrolled=false\n");
        const SettingsData d = loadText(text);
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        QCOMPARE(d.boxes.size(), 2);
        QCOMPARE(d.boxes.at(0).look.titleHeight, 70);
        QVERIFY(d.boxes.at(1).look.titleHeight <= 0);
    }

    /** <summary>The box edges of every range are accepted in a box group.</summary> */
    void fileBoxEdgesAccepted()
    {
        const SettingsData d = loadText(fileText(QString(),
            QStringLiteral("borderOpacity=1\nborderWidth=8\ntitleHeight=96\n")));
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        QCOMPARE(d.boxes.first().look.borderOpacity, 1.0);
        QCOMPARE(d.boxes.first().look.borderWidth, 8);
        QCOMPARE(d.boxes.first().look.titleHeight, 96);
        const SettingsData z = loadText(fileText(QString(),
            QStringLiteral("borderOpacity=0\nborderWidth=0\ntitleHeight=24\n")));
        QVERIFY2(z.error.isEmpty(), qPrintable(z.error));
        QCOMPARE(z.boxes.first().look.borderOpacity, 0.0);
        QCOMPARE(z.boxes.first().look.borderWidth, 0);
        QCOMPARE(z.boxes.first().look.titleHeight, 24);
    }

    // Settings file: save and round trips

    /** <summary>save then load returns the General defaults with the four new fields.</summary> */
    void saveRoundTripGeneral()
    {
        SettingsData in;
        in.defaults.borderColour = QStringLiteral("#0a0b0c");
        in.defaults.borderOpacity = 0.6;
        in.defaults.borderWidth = 7;
        in.defaults.titleHeight = 90;
        const QString path = freshPath();
        QString err;
        QVERIFY2(BoxSettings::save(path, in, &err), qPrintable(err));
        const SettingsData out = BoxSettings::load(path);
        QVERIFY2(out.error.isEmpty(), qPrintable(out.error));
        QCOMPARE(out.defaults.borderColour.toLower(), QStringLiteral("#0a0b0c"));
        QCOMPARE(out.defaults.borderOpacity, 0.6);
        QCOMPARE(out.defaults.borderWidth, 7);
        QCOMPARE(out.defaults.titleHeight, 90);
    }

    /** <summary>save then load returns each box's own four fields.</summary> */
    void saveRoundTripBox()
    {
        Appearance look;
        look.borderColour = QStringLiteral("#778899");
        look.borderOpacity = 0.33;
        look.borderWidth = 3;
        look.titleHeight = 55;
        SettingsData in;
        in.boxes = {boxWith(look)};
        const QString path = freshPath();
        QString err;
        QVERIFY2(BoxSettings::save(path, in, &err), qPrintable(err));
        const SettingsData out = BoxSettings::load(path);
        QVERIFY2(out.error.isEmpty(), qPrintable(out.error));
        QCOMPARE(out.boxes.size(), 1);
        QCOMPARE(out.boxes.first().look.borderColour.toLower(), QStringLiteral("#778899"));
        QCOMPARE(out.boxes.first().look.borderOpacity, 0.33);
        QCOMPARE(out.boxes.first().look.borderWidth, 3);
        QCOMPARE(out.boxes.first().look.titleHeight, 55);
    }

    /** <summary>A value of 0 for opacity and width is written and read back as set, not as unset.</summary> */
    void saveRoundTripZeroValues()
    {
        Appearance look;
        look.borderOpacity = 0.0;
        look.borderWidth = 0;
        SettingsData in;
        in.boxes = {boxWith(look)};
        const QString path = freshPath();
        QVERIFY(BoxSettings::save(path, in));
        const SettingsData out = BoxSettings::load(path);
        QVERIFY2(out.error.isEmpty(), qPrintable(out.error));
        QCOMPARE(out.boxes.first().look.borderOpacity, 0.0);
        QCOMPARE(out.boxes.first().look.borderWidth, 0);
    }

    /** <summary>A key set for a box is written in that box's group.</summary> */
    void saveWritesSetKeysInBoxGroup()
    {
        Appearance look;
        look.borderWidth = 5;
        look.titleHeight = 40;
        SettingsData in;
        in.boxes = {boxWith(look)};
        const QString path = freshPath();
        QVERIFY(BoxSettings::save(path, in));
        QSettings raw(path, QSettings::IniFormat);
        QVERIFY(raw.contains(QStringLiteral("Box1/borderWidth")));
        QVERIFY(raw.contains(QStringLiteral("Box1/titleHeight")));
        QCOMPARE(raw.value(QStringLiteral("Box1/borderWidth")).toInt(), 5);
        QCOMPARE(raw.value(QStringLiteral("Box1/titleHeight")).toInt(), 40);
    }

    /** <summary>An unset key for a box is not written in that box's group.</summary> */
    void saveOmitsUnsetKeys()
    {
        Appearance look;
        look.borderWidth = 5;
        SettingsData in;
        in.boxes = {boxWith(look)};
        const QString path = freshPath();
        QVERIFY(BoxSettings::save(path, in));
        QSettings raw(path, QSettings::IniFormat);
        QVERIFY(!raw.contains(QStringLiteral("Box1/borderColour")));
        QVERIFY(!raw.contains(QStringLiteral("Box1/borderOpacity")));
        QVERIFY(!raw.contains(QStringLiteral("Box1/titleHeight")));
    }

    /** <summary>A box with an entirely unset look has none of the four keys in its group and loads back unset.</summary> */
    void saveUnsetBoxStaysUnset()
    {
        SettingsData in;
        in.boxes = {boxWith(blank())};
        const QString path = freshPath();
        QVERIFY(BoxSettings::save(path, in));
        QSettings raw(path, QSettings::IniFormat);
        for (const char *key : {"borderColour", "borderOpacity", "borderWidth", "titleHeight"})
            QVERIFY2(!raw.contains(QStringLiteral("Box1/") + QLatin1String(key)), key);
        const SettingsData out = BoxSettings::load(path);
        QVERIFY(out.boxes.first().look.isEmpty());
    }

    /** <summary>Loading a file, saving it and loading again gives the same data for the four fields.</summary> */
    void loadSaveLoadStable()
    {
        const SettingsData first = loadText(fileText(
            QStringLiteral("borderColour=#102030\nborderOpacity=0.4\nborderWidth=6\ntitleHeight=48\n"),
            QStringLiteral("borderWidth=0\ntitleHeight=77\n")));
        QVERIFY2(first.error.isEmpty(), qPrintable(first.error));
        const QString path = freshPath();
        QVERIFY(BoxSettings::save(path, first));
        const SettingsData second = BoxSettings::load(path);
        QVERIFY2(second.error.isEmpty(), qPrintable(second.error));
        QCOMPARE(second.defaults.borderOpacity, first.defaults.borderOpacity);
        QCOMPARE(second.defaults.borderWidth, first.defaults.borderWidth);
        QCOMPARE(second.defaults.titleHeight, first.defaults.titleHeight);
        QCOMPARE(second.defaults.borderColour.toLower(), first.defaults.borderColour.toLower());
        QCOMPARE(second.boxes.first().look.borderWidth, 0);
        QCOMPARE(second.boxes.first().look.titleHeight, 77);
        QVERIFY(second.boxes.first().look.borderColour.isEmpty());
        QVERIFY(second.boxes.first().look.borderOpacity < 0);
    }
};

QTEST_GUILESS_MAIN(TstBorders)
#include "tst_borders.moc"
