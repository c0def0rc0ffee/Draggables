/**
 * <summary>
 * Unit tests for BoxSettings: the settings file reader and writer, the
 * attachment to a BoxListModel and the file watcher.
 * </summary>
 * <remarks>
 * Written from PLAN.md sections 5.6 and 7 and the specification in
 * src/BoxSettings.h alone. Every test works on files inside a QTemporaryDir,
 * so the user's own settings are never touched. newBoxFolder is only tested
 * with HOME pointed at a temporary folder. The watcher tests give a generous
 * timeout, because file system notifications are asynchronous.
 * </remarks>
 */

#include "BoxList.h"
#include "BoxSettings.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

namespace {

/**
 * <summary>Writes a whole text file, replacing any content, creating nothing else.</summary>
 * <param name="path">Absolute path of the file.</param>
 * <param name="text">The bytes to write, UTF-8.</param>
 */
void writeText(const QString &path, const QByteArray &text)
{
    QFile file(path);
    QVERIFY2(file.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(file.errorString()));
    file.write(text);
    file.close();
}

/**
 * <summary>Reads a whole file as bytes.</summary>
 * <param name="path">Absolute path of the file.</param>
 * <returns>The content, empty if it cannot be read.</returns>
 */
QByteArray readBytes(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

/**
 * <summary>Builds the text of one box group in the documented layout.</summary>
 * <param name="n">The group number.</param>
 * <param name="folder">Folder value.</param>
 * <param name="title">Title value.</param>
 * <param name="x">Left edge.</param>
 * <param name="y">Top edge.</param>
 * <param name="w">Width.</param>
 * <param name="h">Height.</param>
 * <param name="rolled">Rolled flag text, written as given.</param>
 * <returns>The group as INI text.</returns>
 */
QByteArray boxGroup(int n, const QString &folder, const QString &title, int x, int y, int w, int h,
                    const QString &rolled = QStringLiteral("false"))
{
    return QStringLiteral("[Box%1]\nfolder=%2\ntitle=%3\nx=%4\ny=%5\nwidth=%6\nheight=%7\nrolled=%8\n\n")
        .arg(n).arg(folder, title).arg(x).arg(y).arg(w).arg(h).arg(rolled).toUtf8();
}

/**
 * <summary>Builds a General group.</summary>
 * <param name="iconSize">Icon size text.</param>
 * <param name="hidden">Hidden text.</param>
 * <param name="start">Start with session text.</param>
 * <returns>The group as INI text.</returns>
 */
QByteArray generalGroup(const QString &iconSize = QStringLiteral("48"),
                        const QString &hidden = QStringLiteral("false"),
                        const QString &start = QStringLiteral("true"))
{
    return QStringLiteral("[General]\niconSize=%1\nhidden=%2\nstartWithSession=%3\n\n")
        .arg(iconSize, hidden, start).toUtf8();
}

/**
 * <summary>Makes an empty model on a 1920 by 1080 screen.</summary>
 * <returns>The model, owned by the caller.</returns>
 */
std::unique_ptr<BoxListModel> makeModel()
{
    return std::make_unique<BoxListModel>(BoxList(QSize(1920, 1080), 48), 48);
}

/**
 * <summary>Collects the titles of a model in row order.</summary>
 * <param name="model">The model to read.</param>
 * <returns>The titles, back to front.</returns>
 */
QStringList titlesOf(const BoxListModel &model)
{
    QStringList titles;
    for (const Box &box : model.list().boxes()) {
        titles << box.title;
    }
    return titles;
}

/**
 * <summary>Makes a box for the save tests, with the id left at zero.</summary>
 * <param name="folder">Folder path to store.</param>
 * <param name="title">Title to store.</param>
 * <param name="rect">Rectangle to store, as given.</param>
 * <param name="rolled">Rolled flag.</param>
 * <returns>The box.</returns>
 */
Box makeBox(const QString &folder, const QString &title, const QRect &rect, bool rolled = false)
{
    Box box;
    box.folder = folder;
    box.title = title;
    box.rect = rect;
    box.rolled = rolled;
    return box;
}

} // namespace

/**
 * <summary>Test class for BoxSettings.</summary>
 * <remarks>
 * Each slot checks one stated rule. initTestCase makes the temporary folder
 * and each test uses its own file name inside it; nothing is removed.
 * </remarks>
 */
class TstBoxSettings : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;
    int m_counter = 0;

    /** <summary>A fresh file path inside the temporary folder.</summary> */
    QString freshPath()
    {
        return m_dir.filePath(QStringLiteral("case%1/draggablesrc").arg(++m_counter));
    }

    /** <summary>A fresh file path whose folder already exists.</summary> */
    QString freshPathWithFolder()
    {
        const QString path = freshPath();
        QDir().mkpath(QFileInfo(path).absolutePath());
        return path;
    }

private Q_SLOTS:
    /** <summary>The temporary folder must exist for the other tests to mean anything.</summary> */
    void initTestCase() { QVERIFY(m_dir.isValid()); }

    /** <summary>defaultPath returns DRAGGABLES_SETTINGS_FILE when it is set.</summary> */
    void defaultPathUsesEnvironment()
    {
        const QByteArray old = qgetenv("DRAGGABLES_SETTINGS_FILE");
        const bool hadOld = qEnvironmentVariableIsSet("DRAGGABLES_SETTINGS_FILE");
        qputenv("DRAGGABLES_SETTINGS_FILE", "/tmp/example/override.rc");
        QCOMPARE(BoxSettings::defaultPath(), QStringLiteral("/tmp/example/override.rc"));
        if (hadOld) {
            qputenv("DRAGGABLES_SETTINGS_FILE", old);
        } else {
            qunsetenv("DRAGGABLES_SETTINGS_FILE");
        }
    }

    /** <summary>defaultPath falls back to the config folder when the variable is unset.</summary> */
    void defaultPathUnset()
    {
        const QByteArray old = qgetenv("DRAGGABLES_SETTINGS_FILE");
        const bool hadOld = qEnvironmentVariableIsSet("DRAGGABLES_SETTINGS_FILE");
        qunsetenv("DRAGGABLES_SETTINGS_FILE");
        QVERIFY(BoxSettings::defaultPath().endsWith(QStringLiteral("draggables/draggablesrc")));
        if (hadOld) {
            qputenv("DRAGGABLES_SETTINGS_FILE", old);
        }
    }

    /** <summary>defaultPath falls back to the config folder when the variable is empty.</summary> */
    void defaultPathEmpty()
    {
        const QByteArray old = qgetenv("DRAGGABLES_SETTINGS_FILE");
        const bool hadOld = qEnvironmentVariableIsSet("DRAGGABLES_SETTINGS_FILE");
        qputenv("DRAGGABLES_SETTINGS_FILE", "");
        QVERIFY(BoxSettings::defaultPath().endsWith(QStringLiteral("draggables/draggablesrc")));
        if (hadOld) {
            qputenv("DRAGGABLES_SETTINGS_FILE", old);
        } else {
            qunsetenv("DRAGGABLES_SETTINGS_FILE");
        }
    }

    /** <summary>A missing file loads as the defaults with no boxes and no error.</summary> */
    void loadMissingFileGivesDefaults()
    {
        const SettingsData data = BoxSettings::load(m_dir.filePath(QStringLiteral("nothing-here/rc")));
        QVERIFY(data.boxes.isEmpty());
        QCOMPARE(data.iconSize, 48);
        QCOMPARE(data.hidden, false);
        QCOMPARE(data.startWithSession, true);
        QVERIFY(data.error.isEmpty());
    }

    /** <summary>Groups load in group number order, gaps allowed, values exactly as written.</summary> */
    void loadReadsBoxesInNumberOrderWithGaps()
    {
        const QString path = freshPathWithFolder();
        QByteArray text = generalGroup(QStringLiteral("64"), QStringLiteral("true"), QStringLiteral("false"));
        // Written out of order and with a gap, and with a rect far off screen to prove it is not clamped.
        text += boxGroup(7, QStringLiteral("/data/seven"), QStringLiteral("Seven"), 30, 40, 500, 350);
        text += boxGroup(1, QStringLiteral("/data/one"), QStringLiteral("One"), 10, 20, 400, 300, QStringLiteral("true"));
        text += boxGroup(3, QStringLiteral("/data/three"), QStringLiteral("Three"), -50, 5000, 7, 9);
        writeText(path, text);

        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.boxes.size(), 3);
        QCOMPARE(data.boxes[0].title, QStringLiteral("One"));
        QCOMPARE(data.boxes[1].title, QStringLiteral("Three"));
        QCOMPARE(data.boxes[2].title, QStringLiteral("Seven"));
        QCOMPARE(data.boxes[0].folder, QStringLiteral("/data/one"));
        QCOMPARE(data.boxes[0].rect, QRect(10, 20, 400, 300));
        QCOMPARE(data.boxes[0].rolled, true);
        QCOMPARE(data.boxes[1].rect, QRect(-50, 5000, 7, 9));
        QCOMPARE(data.boxes[1].rolled, false);
        QCOMPARE(data.boxes[2].rect, QRect(30, 40, 500, 350));
    }

    /** <summary>Numeric order of the suffix is used, so Box10 comes after Box9 and not after Box1.</summary> */
    void loadOrdersGroupsNumericallyNotAlphabetically()
    {
        const QString path = freshPathWithFolder();
        QByteArray text = generalGroup();
        text += boxGroup(10, QStringLiteral("/d/ten"), QStringLiteral("Ten"), 0, 0, 400, 300);
        text += boxGroup(2, QStringLiteral("/d/two"), QStringLiteral("Two"), 0, 0, 400, 300);
        text += boxGroup(9, QStringLiteral("/d/nine"), QStringLiteral("Nine"), 0, 0, 400, 300);
        writeText(path, text);

        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.boxes.size(), 3);
        QCOMPARE(data.boxes[0].title, QStringLiteral("Two"));
        QCOMPARE(data.boxes[1].title, QStringLiteral("Nine"));
        QCOMPARE(data.boxes[2].title, QStringLiteral("Ten"));
    }

    /** <summary>The General group values are read.</summary> */
    void loadReadsGeneralValues()
    {
        const QString path = freshPathWithFolder();
        writeText(path, generalGroup(QStringLiteral("96"), QStringLiteral("true"), QStringLiteral("false")));
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.iconSize, 96);
        QCOMPARE(data.hidden, true);
        QCOMPARE(data.startWithSession, false);
        QVERIFY(data.boxes.isEmpty());
    }

    /** <summary>Keys and groups that are not listed are ignored.</summary> */
    void loadIgnoresUnknownKeys()
    {
        const QString path = freshPathWithFolder();
        QByteArray text = "[General]\niconSize=48\nmystery=1\nhidden=false\nstartWithSession=true\n\n";
        text += "[Elsewhere]\nthing=value\n\n";
        text += "[Box1]\nfolder=/d/a\ntitle=A\nx=1\ny=2\nwidth=400\nheight=300\nrolled=false\nextra=yes\n\n";
        writeText(path, text);
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.boxes.size(), 1);
        QCOMPARE(data.boxes[0].title, QStringLiteral("A"));
    }

    /** <summary>A malformed file gives an error, no boxes and default options (non data half).</summary> */
    void loadMalformedGivesErrorAndDefaults() { runMalformedCases(); }

    /** <summary>Each kind of malformed file gives a non empty error, no boxes and default options.</summary> */
    void loadMalformedGivesErrorAndDefaults_data()
    {
        QTest::addColumn<QByteArray>("text");

        const QByteArray good = boxGroup(1, QStringLiteral("/d/good"), QStringLiteral("Good"), 1, 2, 400, 300);
        // A General group that is not the default, so "default options" is observable.
        const QByteArray general = generalGroup(QStringLiteral("64"), QStringLiteral("true"), QStringLiteral("false"));

        QTest::newRow("missing folder")
            << general + good + "[Box2]\ntitle=T\nx=1\ny=2\nwidth=400\nheight=300\nrolled=false\n";
        QTest::newRow("missing title")
            << general + good + "[Box2]\nfolder=/d/f\nx=1\ny=2\nwidth=400\nheight=300\nrolled=false\n";
        QTest::newRow("x not a number")
            << general + good + "[Box2]\nfolder=/d/f\ntitle=T\nx=abc\ny=2\nwidth=400\nheight=300\nrolled=false\n";
        QTest::newRow("rolled not a bool")
            << general + good + "[Box2]\nfolder=/d/f\ntitle=T\nx=1\ny=2\nwidth=400\nheight=300\nrolled=maybe\n";
        QTest::newRow("iconSize too small")
            << generalGroup(QStringLiteral("8")) + good;
        QTest::newRow("iconSize too large")
            << generalGroup(QStringLiteral("1000")) + good;
        QTest::newRow("hidden not a bool")
            << generalGroup(QStringLiteral("64"), QStringLiteral("perhaps")) + good;
    }

    /** <summary>Saving then loading gives the same boxes and options, including awkward titles.</summary> */
    void saveThenLoadRoundTrips()
    {
        const QString path = freshPath();
        SettingsData in;
        in.iconSize = 64;
        in.hidden = true;
        in.startWithSession = false;
        in.boxes << makeBox(QStringLiteral("/data/a b"), QStringLiteral("My  box with spaces"), QRect(10, 20, 400, 300))
                 << makeBox(QStringLiteral("/data/q"), QStringLiteral("\"quoted\" and 'single'"), QRect(30, 40, 410, 310), true)
                 << makeBox(QStringLiteral("/data/u"), QString::fromUtf8("Caf\xc3\xa9 \xe4\xb8\xad\xe6\x96\x87"), QRect(50, 60, 420, 320))
                 << makeBox(QStringLiteral("/data/e"), QStringLiteral("a=b"), QRect(-5, 70, 430, 330))
                 << makeBox(QStringLiteral("/data/s"), QStringLiteral("semi;colon"), QRect(90, 100, 440, 340), true);

        QString error;
        QVERIFY2(BoxSettings::save(path, in, &error), qPrintable(error));
        const SettingsData out = BoxSettings::load(path);
        QVERIFY2(out.error.isEmpty(), qPrintable(out.error));
        QCOMPARE(out.iconSize, 64);
        QCOMPARE(out.hidden, true);
        QCOMPARE(out.startWithSession, false);
        QCOMPARE(out.boxes.size(), in.boxes.size());
        for (int i = 0; i < in.boxes.size(); ++i) {
            QCOMPARE(out.boxes[i].folder, in.boxes[i].folder);
            QCOMPARE(out.boxes[i].title, in.boxes[i].title);
            QCOMPARE(out.boxes[i].rect, in.boxes[i].rect);
            QCOMPARE(out.boxes[i].rolled, in.boxes[i].rolled);
        }
    }

    /** <summary>Saving fewer boxes over a file that had more leaves only the new groups.</summary> */
    void saveFewerBoxesRemovesOldGroups()
    {
        const QString path = freshPath();
        SettingsData big;
        for (int i = 0; i < 5; ++i) {
            big.boxes << makeBox(QStringLiteral("/data/%1").arg(i), QStringLiteral("Box %1").arg(i), QRect(10 * i, 10, 400, 300));
        }
        QVERIFY(BoxSettings::save(path, big));
        QCOMPARE(BoxSettings::load(path).boxes.size(), 5);

        SettingsData small;
        small.boxes << makeBox(QStringLiteral("/data/x"), QStringLiteral("Only"), QRect(1, 2, 400, 300));
        QVERIFY(BoxSettings::save(path, small));
        const SettingsData out = BoxSettings::load(path);
        QVERIFY2(out.error.isEmpty(), qPrintable(out.error));
        QCOMPARE(out.boxes.size(), 1);
        QCOMPARE(out.boxes[0].title, QStringLiteral("Only"));
    }

    /** <summary>Saving creates any missing parent folders.</summary> */
    void saveCreatesMissingFolders()
    {
        const QString path = m_dir.filePath(QStringLiteral("deep/er/still/draggablesrc"));
        QString error;
        QVERIFY2(BoxSettings::save(path, SettingsData(), &error), qPrintable(error));
        QVERIFY(QFileInfo::exists(path));
    }

    /** <summary>Saving into a path whose parent is a plain file fails and sets the error string.</summary> */
    void saveFailsWhenParentIsAFile()
    {
        const QString blocker = m_dir.filePath(QStringLiteral("plainfile"));
        writeText(blocker, "not a folder");
        QString error;
        QVERIFY(!BoxSettings::save(blocker + QStringLiteral("/sub/draggablesrc"), SettingsData(), &error));
        QVERIFY(!error.isEmpty());
    }

    /** <summary>newBoxFolder makes an existing folder under Draggables, named from the title; checks each row with HOME in a temporary folder.</summary> */
    void newBoxFolderNaming() { runNewBoxFolderCases(); }

    /** <summary>Rows for newBoxFolderNaming: title in, folder name out.</summary> */
    void newBoxFolderNaming_data()
    {
        QTest::addColumn<QString>("title");
        QTest::addColumn<QString>("expectedName");
        QTest::newRow("plain") << QStringLiteral("Work") << QStringLiteral("Work");
        QTest::newRow("slash becomes space") << QStringLiteral("a/b") << QStringLiteral("a b");
        QTest::newRow("empty becomes Box") << QString() << QStringLiteral("Box");
    }

    /** <summary>A second newBoxFolder call with the same title gives a different, numbered folder.</summary> */
    void newBoxFolderSecondCallIsNumbered()
    {
        QTemporaryDir home;
        QVERIFY(home.isValid());
        const QByteArray oldHome = qgetenv("HOME");
        qputenv("HOME", QFile::encodeName(home.path()));
        if (QDir::homePath() != QDir(home.path()).absolutePath() && QDir::homePath() != home.path()) {
            qputenv("HOME", oldHome);
            QSKIP("HOME cannot be redirected on this platform.");
        }
        const QString first = BoxSettings::newBoxFolder(QStringLiteral("Dup"));
        const QString second = BoxSettings::newBoxFolder(QStringLiteral("Dup"));
        qputenv("HOME", oldHome);
        QVERIFY(!first.isEmpty());
        QVERIFY(!second.isEmpty());
        QVERIFY(first != second);
        QVERIFY(QFileInfo(first).isDir());
        QVERIFY(QFileInfo(second).isDir());
        QVERIFY(QFileInfo(second).fileName().startsWith(QStringLiteral("Dup")));
        QVERIFY(QFileInfo(second).fileName() != QStringLiteral("Dup"));
    }

    /** <summary>attach with a good file fills the model, returns true, emits reloaded once and follows the options.</summary> */
    void attachFillsModelFromGoodFile()
    {
        const QString path = freshPathWithFolder();
        QByteArray text = generalGroup(QStringLiteral("48"), QStringLiteral("true"), QStringLiteral("false"));
        text += boxGroup(1, QStringLiteral("/d/a"), QStringLiteral("Alpha"), 10, 20, 400, 300);
        text += boxGroup(4, QStringLiteral("/d/b"), QStringLiteral("Beta"), 30, 40, 400, 300);
        writeText(path, text);

        auto model = makeModel();
        BoxSettings settings(path);
        QSignalSpy reloaded(&settings, &BoxSettings::reloaded);
        QVERIFY(settings.attach(model.get()));
        QCOMPARE(model->rowCount(), 2);
        QCOMPARE(titlesOf(*model), QStringList({QStringLiteral("Alpha"), QStringLiteral("Beta")}));
        QCOMPARE(reloaded.count(), 1);
        QVERIFY(settings.lastError().isEmpty());
        QCOMPARE(settings.hidden(), true);
        QCOMPARE(settings.startWithSession(), false);
    }

    /** <summary>attach with a malformed file returns false, empties the model, sets lastError and leaves the file alone.</summary> */
    void attachMalformedLeavesFileUnchanged()
    {
        const QString path = freshPathWithFolder();
        const QByteArray text = generalGroup() + boxGroup(1, QStringLiteral("/d/a"), QStringLiteral("A"), 1, 2, 400, 300)
                                + "[Box2]\nfolder=/d/b\ntitle=B\nx=oops\ny=2\nwidth=400\nheight=300\nrolled=false\n";
        writeText(path, text);

        auto model = makeModel();
        model->add(QStringLiteral("/d/pre"), QStringLiteral("Pre"), 10, 10, 400, 300);
        BoxSettings settings(path);
        QVERIFY(!settings.attach(model.get()));
        QCOMPARE(model->rowCount(), 0);
        QVERIFY(!settings.lastError().isEmpty());
        QCOMPARE(readBytes(path), text);
    }

    /** <summary>attach with a missing file returns true, leaves the model empty and does not create the file.</summary> */
    void attachMissingFileCreatesNothing()
    {
        const QString path = freshPathWithFolder();
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(settings.attach(model.get()));
        QCOMPARE(model->rowCount(), 0);
        QVERIFY(settings.lastError().isEmpty());
        QVERIFY(!QFileInfo::exists(path));
    }

    /** <summary>model.add after attach saves the file.</summary> */
    void modelAddSaves()
    {
        const QString path = freshPathWithFolder();
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(settings.attach(model.get()));
        QSignalSpy saved(&settings, &BoxSettings::saved);
        model->add(QStringLiteral("/d/new"), QStringLiteral("Fresh"), 100, 120, 400, 300);
        // Saves are delayed so a drag writes once; wait for the write.
        QTRY_VERIFY(saved.count() >= 1);
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.boxes.size(), 1);
        QCOMPARE(data.boxes[0].title, QStringLiteral("Fresh"));
        QCOMPARE(data.boxes[0].folder, QStringLiteral("/d/new"));
    }

    /** <summary>model.move, rename, setRolled and remove after attach each save the file.</summary> */
    void modelChangesSave()
    {
        const QString path = freshPathWithFolder();
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(settings.attach(model.get()));
        QSignalSpy saved(&settings, &BoxSettings::saved);
        const int a = model->add(QStringLiteral("/d/a"), QStringLiteral("A"), 100, 100, 400, 300);
        const int b = model->add(QStringLiteral("/d/b"), QStringLiteral("B"), 200, 200, 400, 300);
        QTRY_VERIFY(saved.count() >= 1);

        // Saves are delayed so a drag writes once; each change waits for its write.
        int writes = saved.count();
        QVERIFY(model->move(a, 300, 310));
        QTRY_VERIFY(saved.count() > writes);
        QCOMPARE(BoxSettings::load(path).boxes[0].rect.topLeft(), QPoint(300, 310));

        writes = saved.count();
        QVERIFY(model->rename(a, QStringLiteral("Renamed")));
        QTRY_VERIFY(saved.count() > writes);
        QCOMPARE(BoxSettings::load(path).boxes[0].title, QStringLiteral("Renamed"));

        writes = saved.count();
        QVERIFY(model->setRolled(b, true));
        QTRY_VERIFY(saved.count() > writes);
        QCOMPARE(BoxSettings::load(path).boxes[1].rolled, true);

        writes = saved.count();
        QVERIFY(model->remove(a));
        QTRY_VERIFY(saved.count() > writes);
        const SettingsData data = BoxSettings::load(path);
        QCOMPARE(data.boxes.size(), 1);
        QCOMPARE(data.boxes[0].title, QStringLiteral("B"));
    }

    /** <summary>setHidden(true) saves the file with hidden true.</summary> */
    void setHiddenSaves()
    {
        const QString path = freshPathWithFolder();
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(settings.attach(model.get()));
        settings.setHidden(true);
        QCOMPARE(settings.hidden(), true);
        QTRY_VERIFY(QFileInfo::exists(path));
        QCOMPARE(BoxSettings::load(path).hidden, true);
    }

    /** <summary>setStartWithSession(false) saves the file with the option false.</summary> */
    void setStartWithSessionSaves()
    {
        const QString path = freshPathWithFolder();
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(settings.attach(model.get()));
        settings.setStartWithSession(false);
        QTRY_VERIFY(QFileInfo::exists(path));
        QCOMPARE(BoxSettings::load(path).startWithSession, false);
    }

    /** <summary>Setting hidden to its current value emits nothing and does not rewrite the file.</summary> */
    void setHiddenSameValueDoesNothing()
    {
        const QString path = freshPathWithFolder();
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(settings.attach(model.get()));
        settings.setHidden(true);
        QTRY_VERIFY(QFileInfo::exists(path));
        const QByteArray before = readBytes(path);
        const QDateTime stamp = QFileInfo(path).lastModified();

        QSignalSpy changed(&settings, &BoxSettings::hiddenChanged);
        QSignalSpy saved(&settings, &BoxSettings::saved);
        QTest::qWait(1100);
        settings.setHidden(true);
        QCOMPARE(changed.count(), 0);
        QCOMPARE(saved.count(), 0);
        QCOMPARE(readBytes(path), before);
        QCOMPARE(QFileInfo(path).lastModified(), stamp);
    }

    /** <summary>reload reads the file again, applies it to the model and emits reloaded.</summary> */
    void reloadAppliesEditedFile()
    {
        const QString path = freshPathWithFolder();
        writeText(path, generalGroup() + boxGroup(1, QStringLiteral("/d/a"), QStringLiteral("Old"), 10, 10, 400, 300));
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(settings.attach(model.get()));
        QCOMPARE(titlesOf(*model), QStringList({QStringLiteral("Old")}));

        writeText(path, generalGroup() + boxGroup(1, QStringLiteral("/d/x"), QStringLiteral("NewOne"), 10, 10, 400, 300)
                            + boxGroup(2, QStringLiteral("/d/y"), QStringLiteral("NewTwo"), 20, 20, 400, 300));
        QSignalSpy reloaded(&settings, &BoxSettings::reloaded);
        QVERIFY(settings.reload());
        QCOMPARE(titlesOf(*model), QStringList({QStringLiteral("NewOne"), QStringLiteral("NewTwo")}));
        QVERIFY(reloaded.count() >= 1);
    }

    /** <summary>A change made to the file on disk is picked up by the watcher without a reload call.</summary> */
    void watcherPicksUpEdit()
    {
        const QString path = freshPathWithFolder();
        writeText(path, generalGroup() + boxGroup(1, QStringLiteral("/d/a"), QStringLiteral("Before"), 10, 10, 400, 300));
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setCoalesceMs(50);
        QVERIFY(settings.attach(model.get()));

        writeText(path, generalGroup() + boxGroup(1, QStringLiteral("/d/b"), QStringLiteral("After"), 10, 10, 400, 300));
        QTRY_COMPARE_WITH_TIMEOUT(titlesOf(*model), QStringList({QStringLiteral("After")}), 8000);
    }

    /** <summary>A malformed hand edit sets lastError and empties the model but does not rewrite the file.</summary> */
    void watcherMalformedEditReportsAndKeepsFile()
    {
        const QString path = freshPathWithFolder();
        writeText(path, generalGroup() + boxGroup(1, QStringLiteral("/d/a"), QStringLiteral("Fine"), 10, 10, 400, 300));
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setCoalesceMs(50);
        QVERIFY(settings.attach(model.get()));
        QCOMPARE(model->rowCount(), 1);

        const QByteArray bad = generalGroup() + "[Box1]\nfolder=/d/a\ntitle=T\nx=nope\ny=1\nwidth=400\nheight=300\nrolled=false\n";
        writeText(path, bad);
        QTRY_VERIFY_WITH_TIMEOUT(!settings.lastError().isEmpty(), 8000);
        QCOMPARE(model->rowCount(), 0);
        QTest::qWait(500);
        QCOMPARE(readBytes(path), bad);
    }

    /** <summary>The instance's own saves do not cause a reload.</summary> */
    void ownSaveDoesNotReload()
    {
        const QString path = freshPathWithFolder();
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setCoalesceMs(50);
        QSignalSpy reloaded(&settings, &BoxSettings::reloaded);
        QVERIFY(settings.attach(model.get()));
        QCOMPARE(reloaded.count(), 1);

        model->add(QStringLiteral("/d/a"), QStringLiteral("Mine"), 10, 10, 400, 300);
        QTest::qWait(500);
        QCOMPARE(reloaded.count(), 1);
        QCOMPARE(model->rowCount(), 1);
    }

    /** <summary>A negative coalesceMs becomes 0.</summary> */
    void setCoalesceMsNegativeBecomesZero()
    {
        BoxSettings settings(m_dir.filePath(QStringLiteral("unused/rc")));
        settings.setCoalesceMs(-5);
        QCOMPARE(settings.coalesceMs(), 0);
    }

    /** <summary>Setting coalesceMs to its current value emits nothing, and a new value emits once.</summary> */
    void setCoalesceMsSameValueEmitsNothing()
    {
        BoxSettings settings(m_dir.filePath(QStringLiteral("unused/rc")));
        QSignalSpy spy(&settings, &BoxSettings::coalesceMsChanged);
        settings.setCoalesceMs(settings.coalesceMs());
        QCOMPARE(spy.count(), 0);
        settings.setCoalesceMs(75);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(settings.coalesceMs(), 75);
        settings.setCoalesceMs(75);
        QCOMPARE(spy.count(), 1);
    }

    // Pinned after the phase 4 adversarial pass (JOURNAL.md, 28/11/2026).
    /** <summary>A value with a comma reads back as one string, never as a list or as empty: exactly when quoted, as the program writes it, and with the comma kept when typed bare.</summary> */
    void loadKeepsCommasInValues()
    {
        const QString path = freshPathWithFolder();
        writeText(path, "[General]\niconSize=48\n\n[Box1]\nfolder=\"/data/work, play\"\ntitle=Work,Play\nx=1\ny=2\nwidth=300\nheight=200\nrolled=false\n");
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.boxes.size(), 1);
        QCOMPARE(data.boxes[0].title, QStringLiteral("Work,Play"));
        QCOMPARE(data.boxes[0].folder, QStringLiteral("/data/work, play"));
    }

    /** <summary>A save after a malformed read renames the unreadable file aside instead of writing over it.</summary> */
    void saveAfterMalformedKeepsTheOldFileAside()
    {
        const QString path = freshPathWithFolder();
        const QByteArray bad = "[Box1]\nfolder=/x\ntitle=T\nx=abc\ny=1\nwidth=300\nheight=200\n";
        writeText(path, bad);
        auto model = makeModel();
        BoxSettings settings(path);
        QVERIFY(!settings.attach(model.get()));
        settings.setHidden(true);
        const QStringList aside = QDir(QFileInfo(path).absolutePath()).entryList({QStringLiteral("draggablesrc.broken-*")}, QDir::Files);
        QCOMPARE(aside.size(), 1);
        QCOMPARE(readBytes(QFileInfo(path).absolutePath() + QLatin1Char('/') + aside.first()), bad);
        const SettingsData data = BoxSettings::load(path);
        QVERIFY2(data.error.isEmpty(), qPrintable(data.error));
        QCOMPARE(data.hidden, true);
        QCOMPARE(data.boxes.size(), 0);
    }

    /** <summary>A hand edit put back to exactly what the program last wrote is still a change, and is applied.</summary> */
    void watcherPicksUpEditPutBack()
    {
        const QString path = freshPathWithFolder();
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setCoalesceMs(50);
        QVERIFY(settings.attach(model.get()));
        model->add(QStringLiteral("/d/a"), QStringLiteral("Before"), 10, 10, 400, 300);
        QVERIFY(settings.save());
        const QByteArray own = readBytes(path);

        QByteArray edited = own;
        edited.replace("title=Before", "title=After");
        writeText(path, edited);
        QTRY_COMPARE_WITH_TIMEOUT(titlesOf(*model), QStringList({QStringLiteral("After")}), 8000);
        writeText(path, own);
        QTRY_COMPARE_WITH_TIMEOUT(titlesOf(*model), QStringList({QStringLiteral("Before")}), 8000);
    }

    /** <summary>Undoing a typo brings the boxes back and clears the error, and the next save keeps them and moves nothing aside.</summary> */
    void watcherRecoversWhenTypoIsUndone()
    {
        const QString path = freshPathWithFolder();
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setCoalesceMs(50);
        QVERIFY(settings.attach(model.get()));
        model->add(QStringLiteral("/d/a"), QStringLiteral("Mine"), 10, 10, 400, 300);
        QVERIFY(settings.save());
        const QByteArray own = readBytes(path);

        QByteArray typo = own;
        typo.replace("width=400", "width=4oo");
        // QSettings tells a changed file by its size and time. The typo keeps
        // the size, so it must not land in the same clock tick as the save.
        QTest::qWait(50);
        writeText(path, typo);
        QTRY_VERIFY_WITH_TIMEOUT(!settings.lastError().isEmpty(), 8000);
        QCOMPARE(model->rowCount(), 0);
        writeText(path, own);
        QTRY_COMPARE_WITH_TIMEOUT(titlesOf(*model), QStringList({QStringLiteral("Mine")}), 8000);
        QVERIFY(settings.lastError().isEmpty());

        settings.setHidden(true);
        QCOMPARE(BoxSettings::load(path).boxes.size(), 1);
        QVERIFY(QDir(QFileInfo(path).absolutePath()).entryList({QStringLiteral("draggablesrc.broken-*")}, QDir::Files).isEmpty());
    }

    /** <summary>titleAtBottom per box round trips through the file, reads as false when absent, and a value that is not a bool is an error (phase 7).</summary> */
    void titleAtBottomRoundTripsAndDefaults()
    {
        const QString path = freshPathWithFolder();
        SettingsData in;
        in.boxes << makeBox(QStringLiteral("/data/a"), QStringLiteral("Top"), QRect(10, 20, 400, 300))
                 << makeBox(QStringLiteral("/data/b"), QStringLiteral("Bottom"), QRect(50, 60, 400, 300));
        in.boxes[1].titleAtBottom = true;
        QVERIFY(BoxSettings::save(path, in));
        const SettingsData out = BoxSettings::load(path);
        QVERIFY2(out.error.isEmpty(), qPrintable(out.error));
        QCOMPARE(out.boxes.size(), 2);
        QCOMPARE(out.boxes[0].titleAtBottom, false);
        QCOMPARE(out.boxes[1].titleAtBottom, true);

        writeText(path, "[Box1]\nfolder=/x\ntitle=T\nx=1\ny=2\nwidth=300\nheight=200\n");
        const SettingsData absent = BoxSettings::load(path);
        QVERIFY2(absent.error.isEmpty(), qPrintable(absent.error));
        QCOMPARE(absent.boxes[0].titleAtBottom, false);

        writeText(path, "[Box1]\nfolder=/x\ntitle=T\nx=1\ny=2\nwidth=300\nheight=200\ntitleAtBottom=sideways\n");
        const SettingsData bad = BoxSettings::load(path);
        QVERIFY(!bad.error.isEmpty());
        QCOMPARE(bad.boxes.size(), 0);
    }

    /** <summary>A drag's many moves write the file once, after the save delay, not once per move.</summary> */
    void movesAreCoalescedIntoOneSave()
    {
        const QString path = freshPathWithFolder();
        auto model = makeModel();
        BoxSettings settings(path);
        settings.setSaveDelayMs(100);
        QVERIFY(settings.attach(model.get()));
        QSignalSpy saved(&settings, &BoxSettings::saved);
        const int a = model->add(QStringLiteral("/d/a"), QStringLiteral("A"), 100, 100, 400, 300);
        for (int i = 0; i < 30; ++i) {
            QVERIFY(model->move(a, 100 + i, 100 + i));
        }
        QTRY_VERIFY(saved.count() >= 1);
        QTest::qWait(400);
        QCOMPARE(saved.count(), 1);
        QCOMPARE(BoxSettings::load(path).boxes[0].rect.topLeft(), QPoint(129, 129));
    }

private:
    /** <summary>Body of the malformed file test: reads the current data row and checks the rules.</summary> */
    void runMalformedCases()
    {
        QFETCH(QByteArray, text);
        const QString path = freshPathWithFolder();
        writeText(path, text);
        const SettingsData data = BoxSettings::load(path);
        QVERIFY(!data.error.isEmpty());
        QVERIFY(data.boxes.isEmpty());
        QCOMPARE(data.iconSize, 48);
        QCOMPARE(data.hidden, false);
        QCOMPARE(data.startWithSession, true);
    }

    /** <summary>Body of the newBoxFolder naming test, with HOME redirected for the call.</summary> */
    void runNewBoxFolderCases()
    {
        QFETCH(QString, title);
        QFETCH(QString, expectedName);
        QTemporaryDir home;
        QVERIFY(home.isValid());
        const QByteArray oldHome = qgetenv("HOME");
        qputenv("HOME", QFile::encodeName(home.path()));
        if (QDir::homePath() != QDir(home.path()).absolutePath() && QDir::homePath() != home.path()) {
            qputenv("HOME", oldHome);
            QSKIP("HOME cannot be redirected on this platform.");
        }
        const QString folder = BoxSettings::newBoxFolder(title);
        qputenv("HOME", oldHome);
        QVERIFY(!folder.isEmpty());
        QVERIFY(QDir::isAbsolutePath(folder));
        QVERIFY(QFileInfo(folder).isDir());
        QCOMPARE(folder, QDir(home.path()).filePath(QStringLiteral("Draggables/") + expectedName));
    }
};

QTEST_GUILESS_MAIN(TstBoxSettings)
#include "tst_boxsettings.moc"
