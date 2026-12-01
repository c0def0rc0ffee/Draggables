/**
 * <summary>
 * Unit tests for the two General settings keys of phase 14, hideDesktopIcons
 * and hidePanels, and the BoxSettings members that edit them.
 * </summary>
 * <remarks>
 * Written from the specification in src/BoxSettings.h alone. Every test works
 * on files inside a QTemporaryDir, so the user's own settings are never
 * touched. Saves are made quick with saveDelayMs 0 and waited for with the
 * saved signal or QTRY_VERIFY.
 * </remarks>
 */

#include "BoxList.h"
#include "BoxSettings.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

namespace {

/**
 * <summary>Writes a whole text file, replacing any content.</summary>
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
 * <summary>Builds a settings file with one valid box and the General values given.</summary>
 * <param name="extra">Extra General lines, each ending in a new line.</param>
 * <returns>The file text.</returns>
 */
QByteArray fileWith(const QString &extra)
{
    return (QStringLiteral("[General]\niconSize=48\nhidden=false\nstartWithSession=true\n") + extra
            + QStringLiteral("\n[Box1]\nfolder=/box/one\ntitle=Work\nx=10\ny=10\nwidth=300\nheight=200\nrolled=false\n"))
        .toUtf8();
}

/**
 * <summary>Makes an empty model on a 1920 by 1080 screen.</summary>
 * <returns>The model, owned by the caller.</returns>
 */
std::unique_ptr<BoxListModel> makeModel()
{
    return std::make_unique<BoxListModel>(BoxList(QSize(1920, 1080), 48), 48);
}

} // namespace

/**
 * <summary>Test class for the phase 14 settings keys.</summary>
 * <remarks>Each slot checks one stated rule from the header of BoxSettings.</remarks>
 */
class TstHideOptions : public QObject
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
        return m_dir.filePath(QStringLiteral("settings%1/draggablesrc").arg(++m_counter));
    }

private Q_SLOTS:
    /** <summary>Makes sure the temporary folder exists before any test uses it.</summary> */
    void initTestCase() { QVERIFY(m_dir.isValid()); }

    /** <summary>With neither key in the file, hideDesktopIcons is false and hidePanels is empty without an error.</summary> */
    void defaultsWhenKeysAbsent()
    {
        const QString path = freshPath();
        QDir().mkpath(QFileInfo(path).absolutePath());
        writeText(path, fileWith(QString()));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.hideDesktopIcons, false);
        QVERIFY(data.hidePanels.isEmpty());
    }

    /** <summary>A file that does not exist reads as the defaults for both keys.</summary> */
    void defaultsWhenFileMissing()
    {
        const SettingsData data = BoxSettings::load(freshPath());
        QVERIFY(data.error.isEmpty());
        QCOMPARE(data.hideDesktopIcons, false);
        QVERIFY(data.hidePanels.isEmpty());
    }

    /** <summary>An empty hidePanels value means no panels and is not an error.</summary> */
    void emptyHidePanelsMeansNone()
    {
        const QString path = freshPath();
        QDir().mkpath(QFileInfo(path).absolutePath());
        writeText(path, fileWith(QStringLiteral("hidePanels=\n")));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QVERIFY(data.hidePanels.isEmpty());
    }

    /** <summary>hideDesktopIcons true and hidePanels "3 7" survive a save and a load, and the file holds them with single spaces.</summary> */
    void roundTrip()
    {
        const QString path = freshPath();
        SettingsData in;
        in.hideDesktopIcons = true;
        in.hidePanels = {3, 7};
        QString error;
        QVERIFY2(BoxSettings::save(path, in, &error), qPrintable(error));
        const SettingsData out = BoxSettings::load(path);
        QVERIFY2(out.error.isEmpty(), qPrintable(out.error));
        QCOMPARE(out.hideDesktopIcons, true);
        QCOMPARE(out.hidePanels, (QList<uint>{3, 7}));
        QVERIFY(readBytes(path).contains("hidePanels=3 7"));
        QVERIFY(readBytes(path).contains("hideDesktopIcons=true"));
    }

    /** <summary>Duplicates are kept as written and the order is the file's order.</summary> */
    void duplicatesAndOrderKept()
    {
        const QString path = freshPath();
        SettingsData in;
        in.hidePanels = {7, 3, 7};
        QVERIFY(BoxSettings::save(path, in));
        QCOMPARE(BoxSettings::load(path).hidePanels, (QList<uint>{7, 3, 7}));
        QVERIFY(readBytes(path).contains("hidePanels=7 3 7"));
    }

    /** <summary>Repeated spaces between ids are accepted.</summary> */
    void repeatedSpacesAccepted()
    {
        const QString path = freshPath();
        QDir().mkpath(QFileInfo(path).absolutePath());
        writeText(path, fileWith(QStringLiteral("hidePanels=3   7  12\n")));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.hidePanels, (QList<uint>{3, 7, 12}));
    }

    /** <summary>A hidePanels value with a letter, a zero, a negative number or a comma is an error for the whole file.</summary> */
    void badHidePanelsIsWholeFileError_data()
    {
        QTest::addColumn<QString>("value");
        QTest::newRow("letter") << QStringLiteral("3 a");
        QTest::newRow("zero") << QStringLiteral("3 0 7");
        QTest::newRow("negative") << QStringLiteral("3 -1");
        QTest::newRow("comma") << QStringLiteral("3,7");
        QTest::newRow("fraction") << QStringLiteral("3 2.5");
    }
    /** <summary>Each bad hidePanels value from the data rows makes the whole file an error with no boxes.</summary> */
    void badHidePanelsIsWholeFileError()
    {
        QFETCH(QString, value);
        const QString path = freshPath();
        QDir().mkpath(QFileInfo(path).absolutePath());
        writeText(path, fileWith(QStringLiteral("hidePanels=\"%1\"\n").arg(value)));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY(!data.error.isEmpty());
        QVERIFY(data.boxes.isEmpty());
        QVERIFY(data.hidePanels.isEmpty());
    }

    /** <summary>hideDesktopIcons that is neither true nor false is an error for the whole file; true and false are accepted.</summary> */
    void hideDesktopIconsMustBeBool()
    {
        const QString path = freshPath();
        QDir().mkpath(QFileInfo(path).absolutePath());
        writeText(path, fileWith(QStringLiteral("hideDesktopIcons=maybe\n")));
        SettingsData bad = BoxSettings::load(path);
        QVERIFY(!bad.error.isEmpty());
        QVERIFY(bad.boxes.isEmpty());

        writeText(path, fileWith(QStringLiteral("hideDesktopIcons=true\n")));
        SettingsData yes = BoxSettings::load(path);
        QVERIFY2(yes.error.isEmpty(), qPrintable(yes.error));
        QCOMPARE(yes.hideDesktopIcons, true);

        writeText(path, fileWith(QStringLiteral("hideDesktopIcons=false\n")));
        SettingsData no = BoxSettings::load(path);
        QVERIFY(no.error.isEmpty());
        QCOMPARE(no.hideDesktopIcons, false);
    }

    /** <summary>setPanelHidden true adds an id at the end, and adding one already present does not duplicate it.</summary> */
    void setPanelHiddenAddsAtEndWithoutDuplicate()
    {
        BoxSettings settings(freshPath());
        settings.setPanelHidden(3, true);
        settings.setPanelHidden(7, true);
        QCOMPARE(settings.hidePanels(), (QList<uint>{3, 7}));
        settings.setPanelHidden(5, true);
        QCOMPARE(settings.hidePanels(), (QList<uint>{3, 7, 5}));
        settings.setPanelHidden(3, true);
        QCOMPARE(settings.hidePanels(), (QList<uint>{3, 7, 5}));
    }

    /** <summary>setPanelHidden false removes every occurrence of the id and leaves the others in order.</summary> */
    void setPanelHiddenFalseRemovesEveryOccurrence()
    {
        BoxSettings settings(freshPath());
        settings.setHidePanels({3, 7, 3, 9, 3});
        settings.setPanelHidden(3, false);
        QCOMPARE(settings.hidePanels(), (QList<uint>{7, 9}));
        settings.setPanelHidden(42, false);
        QCOMPARE(settings.hidePanels(), (QList<uint>{7, 9}));
    }

    /** <summary>setHidePanelsVariant keeps whole numbers from 1 up and drops zero, negatives, fractions and text.</summary> */
    void setHidePanelsVariantDropsInvalidEntries()
    {
        BoxSettings settings(freshPath());
        settings.setHidePanelsVariant(QVariantList{3, 0, -1, 2.5, QStringLiteral("abc"), 7});
        QCOMPARE(settings.hidePanels(), (QList<uint>{3, 7}));
        const QVariantList back = settings.hidePanelsVariant();
        QCOMPARE(back.size(), 2);
        QCOMPARE(back.at(0).toUInt(), 3u);
        QCOMPARE(back.at(1).toUInt(), 7u);
    }

    /** <summary>Changing hideDesktopIcons emits its signal and is saved to the file.</summary> */
    void hideDesktopIconsChangeIsSaved()
    {
        const QString path = freshPath();
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setSaveDelayMs(0);
        QVERIFY(settings.attach(model.get()));
        QSignalSpy changed(&settings, &BoxSettings::hideDesktopIconsChanged);
        settings.setHideDesktopIcons(true);
        QCOMPARE(changed.count(), 1);
        QVERIFY(settings.hideDesktopIcons());
        QTRY_VERIFY(BoxSettings::load(path).hideDesktopIcons);
    }

    /** <summary>Changing the panel list emits its signal and is saved to the file.</summary> */
    void hidePanelsChangeIsSaved()
    {
        const QString path = freshPath();
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setSaveDelayMs(0);
        QVERIFY(settings.attach(model.get()));
        QSignalSpy changed(&settings, &BoxSettings::hidePanelsChanged);
        settings.setPanelHidden(3, true);
        settings.setPanelHidden(7, true);
        QVERIFY(changed.count() >= 1);
        QTRY_COMPARE(BoxSettings::load(path).hidePanels, (QList<uint>{3, 7}));
        settings.setHidePanelsVariant(QVariantList{7});
        QTRY_COMPARE(BoxSettings::load(path).hidePanels, (QList<uint>{7}));
    }

    /** <summary>attach reads both keys from an existing file into the instance.</summary> */
    void attachReadsKeys()
    {
        const QString path = freshPath();
        QDir().mkpath(QFileInfo(path).absolutePath());
        writeText(path, fileWith(QStringLiteral("hideDesktopIcons=true\nhidePanels=4 8\n")));
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(settings.attach(model.get()));
        QCOMPARE(settings.hideDesktopIcons(), true);
        QCOMPARE(settings.hidePanels(), (QList<uint>{4, 8}));
    }
};

QTEST_GUILESS_MAIN(TstHideOptions)
#include "tst_hideoptions.moc"
