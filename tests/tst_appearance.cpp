/**
 * <summary>
 * Tests for the phase 8 appearance work: the Appearance value type, the
 * look of a box in BoxList, the look roles and defaults of BoxListModel, and
 * the look keys of the settings file.
 * </summary>
 * <remarks>
 * Written from the specification alone (PLAN.md section 11.2 and 11.3, and
 * the doc comments of BoxList.h and BoxSettings.h), not from the code under
 * test. BoxListModel needs a QCoreApplication, which QTEST_GUILESS_MAIN
 * provides. Settings files live in a QTemporaryDir and nothing else on disk
 * is touched.
 * </remarks>
 */

#include "BoxList.h"
#include "BoxSettings.h"

#include <QFile>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTextStream>
#include <QtTest>

namespace {

/** <summary>True when the text is a colour of the form "#rrggbb".</summary> */
bool isHexColour(const QString &text)
{
    static const QRegularExpression pattern(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    return pattern.match(text).hasMatch();
}

/** <summary>An appearance with every field set to values unlike the system defaults.</summary>
 * <returns>A fully set Appearance.</returns> */
Appearance customLook()
{
    Appearance a;
    a.bodyColour = QStringLiteral("#102030");
    a.bodyOpacity = 0.25;
    a.titleColour = QStringLiteral("#405060");
    a.titleOpacity = 0.75;
    a.fontFamily = QStringLiteral("Example Sans");
    a.fontSize = 14;
    a.fontBold = 0;
    // The milestone 6 fields too, so the look stays fully set, as a General
    // section read back from the file always is (PLAN.md section 15.6).
    a.borderColour = QStringLiteral("#708090");
    a.borderOpacity = 0.5;
    a.borderWidth = 3;
    a.titleHeight = 40;
    return a;
}

/** <summary>Writes a text file, creating nothing but that file.</summary>
 * <param name="path">Absolute path.</param>
 * <param name="text">Whole file contents.</param> */
void writeText(const QString &path, const QString &text)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    QTextStream out(&f);
    out << text;
}

} // namespace

/**
 * <summary>The test class for appearance, in four groups: the value type, the list, the model and the file.</summary>
 * <remarks>Each slot checks one stated rule.</remarks>
 */
class TstAppearance : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // Appearance

    /** <summary>A default constructed Appearance is empty.</summary> */
    void defaultIsEmpty()
    {
        QVERIFY(Appearance().isEmpty());
    }

    /** <summary>Setting any single field makes the Appearance not empty (data driven, the test body).</summary> */
    void singleFieldMakesNotEmpty()
    {
        QFETCH(int, which);
        Appearance a;
        switch (which) {
        case 0: a.bodyColour = QStringLiteral("#112233"); break;
        case 1: a.bodyOpacity = 0.5; break;
        case 2: a.titleColour = QStringLiteral("#112233"); break;
        case 3: a.titleOpacity = 0.5; break;
        case 4: a.fontFamily = QStringLiteral("Example Sans"); break;
        case 5: a.fontSize = 12; break;
        case 6: a.fontBold = 0; break;
        default: QFAIL("unknown field");
        }
        QVERIFY(!a.isEmpty());
    }

    /** <summary>Supplies one row per field (data for singleFieldMakesNotEmpty).</summary> */
    void singleFieldMakesNotEmpty_data()
    {
        QTest::addColumn<int>("which");
        QTest::newRow("bodyColour") << 0;
        QTest::newRow("bodyOpacity") << 1;
        QTest::newRow("titleColour") << 2;
        QTest::newRow("titleOpacity") << 3;
        QTest::newRow("fontFamily") << 4;
        QTest::newRow("fontSize") << 5;
        QTest::newRow("fontBold zero") << 6;
    }

    /** <summary>systemDefaults has the seven original fields set and in range, with fontFamily allowed to be empty; the four of milestone 6 are covered by tst_borders.</summary> */
    void systemDefaultsAreFullySet()
    {
        const Appearance d = Appearance::systemDefaults();
        QVERIFY(!d.isEmpty());
        QVERIFY(isHexColour(d.bodyColour));
        QVERIFY(isHexColour(d.titleColour));
        QVERIFY(d.bodyOpacity >= 0.0 && d.bodyOpacity <= 1.0);
        QVERIFY(d.titleOpacity >= 0.0 && d.titleOpacity <= 1.0);
        QVERIFY(d.fontSize > 0);
        QVERIFY(d.fontBold == 0 || d.fontBold == 1);
    }

    /** <summary>resolved takes each unset field from the fallback and keeps each set field.</summary> */
    void resolvedFillsUnsetKeepsSet()
    {
        Appearance own;
        own.bodyColour = QStringLiteral("#aa0000");
        own.fontSize = 20;
        const Appearance fallback = customLook();
        const Appearance r = own.resolved(fallback);
        QCOMPARE(r.bodyColour, QStringLiteral("#aa0000"));
        QCOMPARE(r.fontSize, 20);
        QCOMPARE(r.bodyOpacity, fallback.bodyOpacity);
        QCOMPARE(r.titleColour, fallback.titleColour);
        QCOMPARE(r.titleOpacity, fallback.titleOpacity);
        QCOMPARE(r.fontFamily, fallback.fontFamily);
        QCOMPARE(r.fontBold, fallback.fontBold);
    }

    /** <summary>A field unset in both the appearance and the fallback stays unset.</summary> */
    void resolvedKeepsUnsetWhenBothUnset()
    {
        Appearance own;
        own.bodyColour = QStringLiteral("#aa0000");
        const Appearance r = own.resolved(Appearance());
        QCOMPARE(r.bodyColour, QStringLiteral("#aa0000"));
        QVERIFY(r.titleColour.isEmpty());
        QVERIFY(r.bodyOpacity < 0);
        QVERIFY(r.titleOpacity < 0);
        QVERIFY(r.fontFamily.isEmpty());
        QVERIFY(r.fontSize <= 0);
        QCOMPARE(r.fontBold, -1);
    }

    /** <summary>toMap leaves unset fields out and a fully empty appearance gives an empty map.</summary> */
    void toMapOmitsUnsetFields()
    {
        QVERIFY(Appearance().toMap().isEmpty());
        Appearance a;
        a.titleColour = QStringLiteral("#010203");
        a.fontBold = 1;
        const QVariantMap m = a.toMap();
        QCOMPARE(m.size(), 2);
        QVERIFY(m.contains(QStringLiteral("titleColour")));
        QVERIFY(m.contains(QStringLiteral("fontBold")));
        QVERIFY(!m.contains(QStringLiteral("bodyColour")));
    }

    /** <summary>toMap then fromMap reads back the same appearance, for a full and a partial look.</summary> */
    void mapRoundTrip()
    {
        const Appearance full = customLook();
        QCOMPARE(Appearance::fromMap(full.toMap()), full);

        Appearance partial;
        partial.bodyOpacity = 0.4;
        partial.fontSize = 9;
        QCOMPARE(Appearance::fromMap(partial.toMap()), partial);
    }

    /** <summary>fromMap with a string for bodyOpacity leaves that field unset.</summary> */
    void fromMapWrongKindOpacity()
    {
        QVariantMap m;
        m.insert(QStringLiteral("bodyOpacity"), QStringLiteral("lots"));
        const Appearance a = Appearance::fromMap(m);
        QVERIFY(a.bodyOpacity < 0);
        QVERIFY(a.isEmpty());
    }

    /** <summary>fromMap with a number for bodyColour leaves that field unset.</summary> */
    void fromMapWrongKindColour()
    {
        QVariantMap m;
        m.insert(QStringLiteral("bodyColour"), 42);
        m.insert(QStringLiteral("fontSize"), 11);
        const Appearance a = Appearance::fromMap(m);
        QVERIFY(a.bodyColour.isEmpty());
        QCOMPARE(a.fontSize, 11);
    }

    /** <summary>fromMap of an empty map is empty.</summary> */
    void fromMapEmpty()
    {
        QVERIFY(Appearance::fromMap(QVariantMap()).isEmpty());
    }

    // BoxList

    /** <summary>BoxList::setLook on an unknown id returns false.</summary> */
    void listSetLookUnknownId()
    {
        BoxList list(QSize(1000, 800));
        QVERIFY(!list.setLook(99, customLook()));
    }

    /** <summary>BoxList::setLook stores the look on the box and leaves its geometry alone.</summary> */
    void listSetLookSetsLookKeepsGeometry()
    {
        BoxList list(QSize(1000, 800));
        const Box b = list.add(QStringLiteral("/example/a"), QStringLiteral("A"), QRect(100, 100, 300, 200));
        QVERIFY(list.setLook(b.id, customLook()));
        const Box after = list.box(b.id);
        QCOMPARE(after.look, customLook());
        QCOMPARE(after.rect, b.rect);
        QCOMPARE(after.title, b.title);
        QCOMPARE(after.folder, b.folder);
        QCOMPARE(after.rolled, b.rolled);
    }

    /** <summary>BoxList::setLook with an empty Appearance makes the box follow the defaults again.</summary> */
    void listSetLookEmptyFollowsDefaults()
    {
        BoxList list(QSize(1000, 800));
        const Box b = list.add(QStringLiteral("/example/a"), QStringLiteral("A"), QRect(100, 100, 300, 200));
        QVERIFY(list.setLook(b.id, customLook()));
        QVERIFY(list.setLook(b.id, Appearance()));
        QVERIFY(list.box(b.id).look.isEmpty());
    }

    /** <summary>BoxList::replaceAll copies each box's look over.</summary> */
    void listReplaceAllCopiesLook()
    {
        BoxList list(QSize(1000, 800));
        Box one;
        one.folder = QStringLiteral("/example/a");
        one.title = QStringLiteral("A");
        one.rect = QRect(50, 50, 300, 200);
        one.look = customLook();
        Box two = one;
        two.title = QStringLiteral("B");
        two.look = Appearance();
        list.replaceAll({one, two});
        QCOMPARE(list.count(), 2);
        QCOMPARE(list.boxes().at(0).look, customLook());
        QVERIFY(list.boxes().at(1).look.isEmpty());
    }

    // BoxListModel

    /** <summary>The model's defaults start as systemDefaults.</summary> */
    void modelDefaultsStartAsSystem()
    {
        BoxListModel model(BoxList(QSize(1000, 800)), 48);
        QCOMPARE(model.defaults(), Appearance::systemDefaults().toMap());
        QCOMPARE(model.defaultsLook(), Appearance::systemDefaults());
    }

    /** <summary>setDefaults with a partial map fills the missing fields from systemDefaults.</summary> */
    void modelSetDefaultsFillsGaps()
    {
        BoxListModel model(BoxList(QSize(1000, 800)), 48);
        QVariantMap partial;
        partial.insert(QStringLiteral("bodyColour"), QStringLiteral("#778899"));
        model.setDefaults(partial);
        const Appearance d = model.defaultsLook();
        const Appearance sys = Appearance::systemDefaults();
        QCOMPARE(d.bodyColour, QStringLiteral("#778899"));
        QVERIFY(isHexColour(d.titleColour));
        QVERIFY(d.bodyOpacity >= 0.0 && d.bodyOpacity <= 1.0);
        QVERIFY(d.titleOpacity >= 0.0 && d.titleOpacity <= 1.0);
        QVERIFY(d.fontSize > 0);
        QVERIFY(d.fontBold == 0 || d.fontBold == 1);
        QCOMPARE(d.titleColour, sys.titleColour);
        QCOMPARE(d.bodyOpacity, sys.bodyOpacity);
        QCOMPARE(d.fontSize, sys.fontSize);
        QCOMPARE(d.fontBold, sys.fontBold);
    }

    /** <summary>setDefaults emits defaultsChanged, looksChanged and dataChanged covering every row.</summary> */
    void modelSetDefaultsSignals()
    {
        BoxListModel model(BoxList(QSize(1000, 800)), 48);
        model.add(QStringLiteral("/example/a"), QStringLiteral("A"), 10, 10, 300, 200);
        model.add(QStringLiteral("/example/b"), QStringLiteral("B"), 400, 10, 300, 200);
        QSignalSpy defaultsSpy(&model, &BoxListModel::defaultsChanged);
        QSignalSpy looksSpy(&model, &BoxListModel::looksChanged);
        QSignalSpy dataSpy(&model, &QAbstractItemModel::dataChanged);
        model.setDefaults(customLook().toMap());
        QVERIFY(defaultsSpy.count() >= 1);
        QVERIFY(looksSpy.count() >= 1);
        QVERIFY(dataSpy.count() >= 1);
        QVERIFY(model.rowCount() == 2);
        // Every row must lie inside some emitted range.
        for (int row = 0; row < model.rowCount(); ++row) {
            bool covered = false;
            for (const QList<QVariant> &args : dataSpy) {
                const int top = args.at(0).value<QModelIndex>().row();
                const int bottom = args.at(1).value<QModelIndex>().row();
                if (row >= top && row <= bottom)
                    covered = true;
            }
            QVERIFY2(covered, "a row was not reported as changed");
        }
    }

    /** <summary>A box with no own look reads the defaults through every look role.</summary> */
    void modelRolesFollowDefaults()
    {
        BoxListModel model(BoxList(QSize(1000, 800)), 48);
        model.add(QStringLiteral("/example/a"), QStringLiteral("A"), 10, 10, 300, 200);
        model.setDefaults(customLook().toMap());
        const QModelIndex ix = model.index(0);
        const Appearance c = customLook();
        QCOMPARE(model.data(ix, BoxListModel::BodyColourRole).toString(), c.bodyColour);
        QCOMPARE(model.data(ix, BoxListModel::BodyOpacityRole).toDouble(), c.bodyOpacity);
        QCOMPARE(model.data(ix, BoxListModel::TitleColourRole).toString(), c.titleColour);
        QCOMPARE(model.data(ix, BoxListModel::TitleOpacityRole).toDouble(), c.titleOpacity);
        QCOMPARE(model.data(ix, BoxListModel::FontFamilyRole).toString(), c.fontFamily);
        QCOMPARE(model.data(ix, BoxListModel::FontSizeRole).toInt(), c.fontSize);
        QCOMPARE(model.data(ix, BoxListModel::FontBoldRole).toInt(), c.fontBold);
    }

    /** <summary>A box with its own bodyColour shows that colour and the defaults for the other fields.</summary> */
    void modelRolesOwnOverridesDefaultsRest()
    {
        BoxListModel model(BoxList(QSize(1000, 800)), 48);
        const int id = model.add(QStringLiteral("/example/a"), QStringLiteral("A"), 10, 10, 300, 200);
        model.setDefaults(customLook().toMap());
        QVariantMap own;
        own.insert(QStringLiteral("bodyColour"), QStringLiteral("#abcdef"));
        QVERIFY(model.setLook(id, own));
        const QModelIndex ix = model.index(0);
        const Appearance c = customLook();
        QCOMPARE(model.data(ix, BoxListModel::BodyColourRole).toString(), QStringLiteral("#abcdef"));
        QCOMPARE(model.data(ix, BoxListModel::BodyOpacityRole).toDouble(), c.bodyOpacity);
        QCOMPARE(model.data(ix, BoxListModel::TitleColourRole).toString(), c.titleColour);
        QCOMPARE(model.data(ix, BoxListModel::TitleOpacityRole).toDouble(), c.titleOpacity);
        QCOMPARE(model.data(ix, BoxListModel::FontFamilyRole).toString(), c.fontFamily);
        QCOMPARE(model.data(ix, BoxListModel::FontSizeRole).toInt(), c.fontSize);
        QCOMPARE(model.data(ix, BoxListModel::FontBoldRole).toInt(), c.fontBold);
    }

    /** <summary>look(id) gives only the box's own fields: empty for a box that follows the defaults.</summary> */
    void modelLookGivesOwnFieldsOnly()
    {
        BoxListModel model(BoxList(QSize(1000, 800)), 48);
        const int plain = model.add(QStringLiteral("/example/a"), QStringLiteral("A"), 10, 10, 300, 200);
        const int styled = model.add(QStringLiteral("/example/b"), QStringLiteral("B"), 400, 10, 300, 200);
        QVariantMap own;
        own.insert(QStringLiteral("bodyColour"), QStringLiteral("#abcdef"));
        QVERIFY(model.setLook(styled, own));
        QVERIFY(model.look(plain).isEmpty());
        QCOMPARE(model.look(styled), own);
        QVERIFY(model.look(9999).isEmpty());
    }

    /** <summary>Model setLook emits dataChanged for that row and looksChanged, and not rectsChanged.</summary> */
    void modelSetLookSignals()
    {
        BoxListModel model(BoxList(QSize(1000, 800)), 48);
        model.add(QStringLiteral("/example/a"), QStringLiteral("A"), 10, 10, 300, 200);
        const int id = model.add(QStringLiteral("/example/b"), QStringLiteral("B"), 400, 10, 300, 200);
        QSignalSpy dataSpy(&model, &QAbstractItemModel::dataChanged);
        QSignalSpy looksSpy(&model, &BoxListModel::looksChanged);
        QSignalSpy rectsSpy(&model, &BoxListModel::rectsChanged);
        QVariantMap own;
        own.insert(QStringLiteral("titleColour"), QStringLiteral("#123456"));
        QVERIFY(model.setLook(id, own));
        QVERIFY(dataSpy.count() >= 1);
        bool coversRow = false;
        for (const QList<QVariant> &args : dataSpy) {
            const int top = args.at(0).value<QModelIndex>().row();
            const int bottom = args.at(1).value<QModelIndex>().row();
            if (1 >= top && 1 <= bottom)
                coversRow = true;
        }
        QVERIFY(coversRow);
        QVERIFY(looksSpy.count() >= 1);
        QCOMPARE(rectsSpy.count(), 0);
    }

    /** <summary>Model setLook on an unknown id returns false.</summary> */
    void modelSetLookUnknownId()
    {
        BoxListModel model(BoxList(QSize(1000, 800)), 48);
        QVERIFY(!model.setLook(99, QVariantMap()));
    }

    /** <summary>roleNames contains the seven original look role names; the milestone 6 roles are covered by tst_titleheight.</summary> */
    void modelRoleNamesContainLookRoles()
    {
        BoxListModel model(BoxList(QSize(1000, 800)), 48);
        const QList<QByteArray> names = model.roleNames().values();
        for (const char *name : {"bodyColour", "bodyOpacity", "titleColour", "titleOpacity",
                                 "fontFamily", "fontSize", "fontBold"})
            QVERIFY2(names.contains(QByteArray(name)), name);
    }

    // BoxSettings

    /** <summary>A saved file loads back with the defaults and the one box's own look exact, and the other box's look empty.</summary> */
    void fileRoundTrip()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("draggablesrc"));

        SettingsData data;
        data.defaults = customLook();
        Box one;
        one.folder = QStringLiteral("/example/a");
        one.title = QStringLiteral("A");
        one.rect = QRect(10, 10, 300, 200);
        one.look.bodyColour = QStringLiteral("#0a0b0c");
        one.look.fontSize = 18;
        one.look.fontBold = 1;
        Box two = one;
        two.title = QStringLiteral("B");
        two.look = Appearance();
        data.boxes = {one, two};

        QString error;
        QVERIFY2(BoxSettings::save(path, data, &error), qPrintable(error));
        const SettingsData back = BoxSettings::load(path);
        QVERIFY2(back.error.isEmpty(), qPrintable(back.error));
        QCOMPARE(back.defaults, customLook());
        QCOMPARE(back.boxes.size(), 2);
        QCOMPARE(back.boxes.at(0).look, one.look);
        QVERIFY(back.boxes.at(1).look.isEmpty());
    }

    /** <summary>A file with no look keys loads with the system defaults and empty box looks.</summary> */
    void fileWithoutLookKeys()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("draggablesrc"));
        writeText(path, QStringLiteral(
            "[General]\niconSize=48\n\n"
            "[Box1]\nfolder=/example/a\ntitle=A\nx=10\ny=10\nwidth=300\nheight=200\nrolled=false\n"));
        const SettingsData d = BoxSettings::load(path);
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        QCOMPARE(d.defaults, Appearance::systemDefaults());
        QCOMPARE(d.boxes.size(), 1);
        QVERIFY(d.boxes.at(0).look.isEmpty());
    }

    /** <summary>A malformed look value, in General or in a Box group, gives an error and no boxes (data driven, the test body).</summary> */
    void malformedLookValueIsError()
    {
        QFETCH(QString, line);
        QFETCH(bool, inGeneral);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("draggablesrc"));
        const QString general = QStringLiteral("[General]\niconSize=48\n") + (inGeneral ? line + QLatin1Char('\n') : QString()) + QLatin1Char('\n');
        const QString box = QStringLiteral("[Box1]\nfolder=/example/a\ntitle=A\nx=10\ny=10\nwidth=300\nheight=200\nrolled=false\n")
            + (inGeneral ? QString() : line + QLatin1Char('\n'));
        writeText(path, general + box);
        const SettingsData d = BoxSettings::load(path);
        QVERIFY(!d.error.isEmpty());
        QVERIFY(d.boxes.isEmpty());
    }

    /** <summary>Supplies each malformed key in each section (data for malformedLookValueIsError).</summary> */
    void malformedLookValueIsError_data()
    {
        QTest::addColumn<QString>("line");
        QTest::addColumn<bool>("inGeneral");
        const QList<QPair<QString, QString>> bad = {
            {QStringLiteral("colour not hex"), QStringLiteral("bodyColour=red")},
            {QStringLiteral("opacity above one"), QStringLiteral("bodyOpacity=1.5")},
            {QStringLiteral("size below six"), QStringLiteral("fontSize=3")},
            {QStringLiteral("bold not a bool"), QStringLiteral("fontBold=maybe")},
        };
        for (const auto &p : bad) {
            QTest::newRow(qPrintable(p.first + QStringLiteral(" in General"))) << p.second << true;
            QTest::newRow(qPrintable(p.first + QStringLiteral(" in Box"))) << p.second << false;
        }
    }

    /** <summary>An empty fontFamily and an empty bodyColour read as unset, not as errors.</summary> */
    void emptyColourAndFamilyAreUnset()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("draggablesrc"));
        writeText(path, QStringLiteral(
            "[General]\niconSize=48\nbodyColour=\nfontFamily=\n\n"
            "[Box1]\nfolder=/example/a\ntitle=A\nx=10\ny=10\nwidth=300\nheight=200\nrolled=false\n"
            "bodyColour=\nfontFamily=\n"));
        const SettingsData d = BoxSettings::load(path);
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        QCOMPARE(d.boxes.size(), 1);
        QVERIFY(d.boxes.at(0).look.bodyColour.isEmpty());
        QVERIFY(d.boxes.at(0).look.fontFamily.isEmpty());
        QVERIFY(d.boxes.at(0).look.isEmpty());
        // Unset in General means the program's own default is used.
        QCOMPARE(d.defaults.bodyColour, Appearance::systemDefaults().bodyColour);
        QVERIFY(d.defaults.fontFamily.isEmpty());
    }

    /** <summary>Colour case does not matter on load and the text is kept as written.</summary> */
    void colourCaseAcceptedAndKept()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("draggablesrc"));
        writeText(path, QStringLiteral(
            "[General]\niconSize=48\nbodyColour=#AABBCC\n\n"
            "[Box1]\nfolder=/example/a\ntitle=A\nx=10\ny=10\nwidth=300\nheight=200\nrolled=false\n"
            "titleColour=#DdEeFf\n"));
        const SettingsData d = BoxSettings::load(path);
        QVERIFY2(d.error.isEmpty(), qPrintable(d.error));
        QCOMPARE(d.defaults.bodyColour, QStringLiteral("#AABBCC"));
        QCOMPARE(d.boxes.size(), 1);
        QCOMPARE(d.boxes.at(0).look.titleColour, QStringLiteral("#DdEeFf"));
    }

    /** <summary>A box set to the system font has it over a default of another font, and keeps it through the settings file.</summary> */
    void systemFontOverridesTheDefaultFamily()
    {
        Appearance custom = Appearance::systemDefaults();
        custom.fontFamily = QStringLiteral("Example Sans");
        Appearance own;
        own.fontFamily = QStringLiteral("(system)");
        QVERIFY(!own.isEmpty());
        // Empty is what the drawing takes as the system font.
        QCOMPARE(own.resolved(custom).fontFamily, QString());
        QCOMPARE(Appearance::fromMap(own.toMap()), own);

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString path = dir.filePath(QStringLiteral("draggablesrc"));
        SettingsData data;
        data.defaults = custom;
        Box box;
        box.folder = QStringLiteral("/example/a");
        box.title = QStringLiteral("A");
        box.rect = QRect(10, 10, 300, 200);
        box.look = own;
        data.boxes.append(box);
        QVERIFY(BoxSettings::save(path, data));
        const SettingsData read = BoxSettings::load(path);
        QVERIFY2(read.error.isEmpty(), qPrintable(read.error));
        QCOMPARE(read.boxes.size(), 1);
        QCOMPARE(read.boxes.at(0).look, own);
        QCOMPARE(read.defaults.fontFamily, QStringLiteral("Example Sans"));
    }
};

QTEST_GUILESS_MAIN(TstAppearance)
#include "tst_appearance.moc"
