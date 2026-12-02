/**
 * <summary>
 * Unit tests for the two General settings keys of milestone 7,
 * checkForUpdates and skippedUpdate, and the BoxSettings members that edit
 * them.
 * </summary>
 * <remarks>
 * Written from PLAN.md section 17.6 and the comments in src/BoxSettings.h.
 * Every test works on files inside a QTemporaryDir, so the user's own
 * settings are never touched. Saves are made quick with saveDelayMs 0 and
 * waited for with QTRY_VERIFY. Nothing here touches the network.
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
 * <summary>Writes a whole text file, replacing any content, making its folder first.</summary>
 * <param name="path">Absolute path.</param>
 * <param name="text">The bytes to write.</param>
 */
void writeText(const QString &path, const QByteArray &text)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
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
 * <summary>Test class for the milestone 7 settings keys.</summary>
 * <remarks>Each slot checks one stated rule.</remarks>
 */
class TstUpdateKeys : public QObject
{
    Q_OBJECT

private:
    /** <summary>Holds every file the tests write.</summary> */
    QTemporaryDir m_dir;
    /** <summary>Counts the files handed out, so each test gets its own.</summary> */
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

    /** <summary>A file that does not exist reads as checking on and nothing passed over.</summary> */
    void defaultsWhenFileMissing()
    {
        const SettingsData data = BoxSettings::load(freshPath());
        QVERIFY(data.error.isEmpty());
        QCOMPARE(data.checkForUpdates, true);
        QVERIFY(data.skippedUpdate.isEmpty());
    }

    /** <summary>A file with neither key reads the same way, without an error.</summary> */
    void defaultsWhenKeysAbsent()
    {
        const QString path = freshPath();
        writeText(path, fileWith(QString()));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.checkForUpdates, true);
        QVERIFY(data.skippedUpdate.isEmpty());
    }

    /** <summary>A new instance has checking on and nothing passed over, as properties too.</summary> */
    void instanceDefaults()
    {
        BoxSettings settings(freshPath());
        QVERIFY(settings.checkForUpdates());
        QVERIFY(settings.skippedUpdate().isEmpty());
        QVERIFY(settings.property("checkForUpdates").toBool());
        QVERIFY(settings.property("skippedUpdate").toString().isEmpty());
    }

    /** <summary>checkForUpdates false in the file is read as false.</summary> */
    void checkFalseIsRead()
    {
        const QString path = freshPath();
        writeText(path, fileWith(QStringLiteral("checkForUpdates=false\n")));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.checkForUpdates, false);
    }

    /** <summary>A checkForUpdates value that is not true or false is an error for the whole file.</summary> */
    void badCheckIsWholeFileError_data()
    {
        QTest::addColumn<QString>("value");
        QTest::newRow("word") << QStringLiteral("maybe");
        QTest::newRow("empty") << QString();
        QTest::newRow("number") << QStringLiteral("2");
    }

    /** <summary>See badCheckIsWholeFileError_data.</summary> */
    void badCheckIsWholeFileError()
    {
        QFETCH(QString, value);
        const QString path = freshPath();
        writeText(path, fileWith(QStringLiteral("checkForUpdates=") + value + QStringLiteral("\n")));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY(!data.error.isEmpty());
        QVERIFY(data.boxes.isEmpty());
        QCOMPARE(data.checkForUpdates, true);
    }

    /** <summary>A skippedUpdate version is read, and a leading "v" is dropped.</summary> */
    void skippedIsRead_data()
    {
        QTest::addColumn<QString>("value");
        QTest::addColumn<QString>("expected");
        QTest::newRow("plain") << QStringLiteral("1.6.1") << QStringLiteral("1.6.1");
        QTest::newRow("tag") << QStringLiteral("v1.6.1") << QStringLiteral("1.6.1");
    }

    /** <summary>See skippedIsRead_data.</summary> */
    void skippedIsRead()
    {
        QFETCH(QString, value);
        QFETCH(QString, expected);
        const QString path = freshPath();
        writeText(path, fileWith(QStringLiteral("skippedUpdate=") + value + QStringLiteral("\n")));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.skippedUpdate, expected);
    }

    /** <summary>A skippedUpdate that does not read as a version is treated as absent, never as an error.</summary> */
    void badSkippedIsAbsent_data()
    {
        QTest::addColumn<QString>("value");
        QTest::newRow("word") << QStringLiteral("latest");
        QTest::newRow("empty") << QString();
        QTest::newRow("two parts") << QStringLiteral("1.6");
        QTest::newRow("suffix") << QStringLiteral("1.6.1-rc1");
    }

    /** <summary>See badSkippedIsAbsent_data.</summary> */
    void badSkippedIsAbsent()
    {
        QFETCH(QString, value);
        const QString path = freshPath();
        writeText(path, fileWith(QStringLiteral("skippedUpdate=") + value + QStringLiteral("\n")));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QVERIFY(data.skippedUpdate.isEmpty());
        QCOMPARE(data.boxes.size(), 1);
    }

    /** <summary>Both keys survive a save and a load, and the file holds them.</summary> */
    void roundTrip()
    {
        const QString path = freshPath();
        SettingsData in;
        in.checkForUpdates = false;
        in.skippedUpdate = QStringLiteral("1.6.1");
        QString error;
        QVERIFY2(BoxSettings::save(path, in, &error), qPrintable(error));
        const SettingsData out = BoxSettings::load(path);
        QVERIFY2(out.error.isEmpty(), qPrintable(out.error));
        QCOMPARE(out.checkForUpdates, false);
        QCOMPARE(out.skippedUpdate, QStringLiteral("1.6.1"));
        QVERIFY(readBytes(path).contains("checkForUpdates=false"));
        QVERIFY(readBytes(path).contains("skippedUpdate=1.6.1"));
    }

    /** <summary>With nothing passed over the skippedUpdate key is not written at all; checkForUpdates always is.</summary> */
    void unsetSkippedIsNotWritten()
    {
        const QString path = freshPath();
        QVERIFY(BoxSettings::save(path, SettingsData()));
        QVERIFY(!readBytes(path).contains("skippedUpdate"));
        QVERIFY(readBytes(path).contains("checkForUpdates=true"));
    }

    /** <summary>A skippedUpdate that is not a version is not written back.</summary> */
    void badSkippedIsNotWrittenBack()
    {
        const QString path = freshPath();
        SettingsData in;
        in.skippedUpdate = QStringLiteral("latest");
        QVERIFY(BoxSettings::save(path, in));
        QVERIFY(!readBytes(path).contains("skippedUpdate"));
    }

    /** <summary>Switching checking off emits its signal once and is saved; switching to the same value does nothing.</summary> */
    void checkChangeIsSaved()
    {
        const QString path = freshPath();
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setSaveDelayMs(0);
        QVERIFY(settings.attach(model.get()));
        QSignalSpy changed(&settings, &BoxSettings::checkForUpdatesChanged);
        settings.setCheckForUpdates(false);
        QCOMPARE(changed.count(), 1);
        QVERIFY(!settings.checkForUpdates());
        QTRY_VERIFY(!BoxSettings::load(path).checkForUpdates);
        settings.setCheckForUpdates(false);
        QCOMPARE(changed.count(), 1);
        settings.setCheckForUpdates(true);
        QCOMPARE(changed.count(), 2);
        QTRY_VERIFY(BoxSettings::load(path).checkForUpdates);
    }

    /** <summary>Passing a version over emits its signal once and is saved, without a leading "v".</summary> */
    void skippedChangeIsSaved()
    {
        const QString path = freshPath();
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setSaveDelayMs(0);
        QVERIFY(settings.attach(model.get()));
        QSignalSpy changed(&settings, &BoxSettings::skippedUpdateChanged);
        settings.setSkippedUpdate(QStringLiteral("v1.6.1"));
        QCOMPARE(changed.count(), 1);
        QCOMPARE(settings.skippedUpdate(), QStringLiteral("1.6.1"));
        QTRY_COMPARE(BoxSettings::load(path).skippedUpdate, QStringLiteral("1.6.1"));
        settings.setSkippedUpdate(QStringLiteral("1.6.1"));
        QCOMPARE(changed.count(), 1);
    }

    /** <summary>Empty text, or text that is not a version, clears the version passed over and removes the key.</summary> */
    void skippedIsCleared_data()
    {
        QTest::addColumn<QString>("value");
        QTest::newRow("empty") << QString();
        QTest::newRow("not a version") << QStringLiteral("latest");
    }

    /** <summary>See skippedIsCleared_data.</summary> */
    void skippedIsCleared()
    {
        QFETCH(QString, value);
        const QString path = freshPath();
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setSaveDelayMs(0);
        QVERIFY(settings.attach(model.get()));
        settings.setSkippedUpdate(QStringLiteral("1.6.1"));
        QTRY_VERIFY(readBytes(path).contains("skippedUpdate=1.6.1"));
        QSignalSpy changed(&settings, &BoxSettings::skippedUpdateChanged);
        settings.setSkippedUpdate(value);
        QCOMPARE(changed.count(), 1);
        QVERIFY(settings.skippedUpdate().isEmpty());
        QTRY_VERIFY(!readBytes(path).contains("skippedUpdate"));
    }

    /** <summary>attach reads both keys from an existing file into the instance.</summary> */
    void attachReadsKeys()
    {
        const QString path = freshPath();
        writeText(path, fileWith(QStringLiteral("checkForUpdates=false\nskippedUpdate=1.6.1\n")));
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(settings.attach(model.get()));
        QVERIFY(!settings.checkForUpdates());
        QCOMPARE(settings.skippedUpdate(), QStringLiteral("1.6.1"));
    }

    /** <summary>A hand edit followed by reload announces only the key that changed.</summary> */
    void reloadAnnouncesOnlyWhatChanged()
    {
        const QString path = freshPath();
        writeText(path, fileWith(QStringLiteral("skippedUpdate=1.6.1\n")));
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(settings.attach(model.get()));
        QSignalSpy check(&settings, &BoxSettings::checkForUpdatesChanged);
        QSignalSpy skipped(&settings, &BoxSettings::skippedUpdateChanged);
        writeText(path, fileWith(QStringLiteral("checkForUpdates=false\nskippedUpdate=1.6.1\n")));
        QVERIFY(settings.reload());
        QVERIFY(!settings.checkForUpdates());
        QCOMPARE(check.count(), 1);
        QCOMPARE(skipped.count(), 0);
    }

    /** <summary>Changing one of the two keys leaves the other options as they were.</summary> */
    void otherOptionsUntouched()
    {
        const QString path = freshPath();
        writeText(path, fileWith(QStringLiteral("hideDesktopIcons=true\nhidePanels=3 7\n")));
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setSaveDelayMs(0);
        QVERIFY(settings.attach(model.get()));
        settings.setCheckForUpdates(false);
        settings.setSkippedUpdate(QStringLiteral("1.6.1"));
        QTRY_COMPARE(BoxSettings::load(path).skippedUpdate, QStringLiteral("1.6.1"));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.hideDesktopIcons, true);
        QCOMPARE(data.hidePanels, (QList<uint>{3, 7}));
        QCOMPARE(data.startWithSession, true);
        QCOMPARE(data.boxes.size(), 1);
    }
};

QTEST_GUILESS_MAIN(TstUpdateKeys)
#include "tst_updatekeys.moc"
