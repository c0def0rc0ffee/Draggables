/**
 * <summary>
 * Unit tests for FolderModel, written from the header doc comments and
 * PLAN.md section 5.4 alone.
 * </summary>
 * <remarks>
 * Every test builds its own folder tree inside a QTemporaryDir, so nothing
 * outside the temporary area is read or changed. The watcher tests are
 * tolerant on timing (generous waits, because file system notification is not
 * instant) but strict on the outcome. open() is only called with a row that
 * does not exist, so no application is ever launched.
 * </remarks>
 */

#include "FolderModel.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

namespace {

/**
 * <summary>Creates a file with the given text, making it if needed.</summary>
 * <param name="path">Absolute path of the file.</param>
 * <param name="text">Content to write.</param>
 * <returns>True when the file was written.</returns>
 */
bool writeFile(const QString &path, const QByteArray &text = "some text\n")
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    return f.write(text) == text.size();
}

/**
 * <summary>Collects the names of a listing, in order.</summary>
 * <param name="list">Entries to read.</param>
 * <returns>The names, in the order given.</returns>
 */
QStringList namesOf(const QList<FolderEntry> &list)
{
    QStringList out;
    for (const FolderEntry &e : list)
        out << e.name;
    return out;
}

/**
 * <summary>Finds an entry by name.</summary>
 * <param name="list">Entries to search.</param>
 * <param name="name">Name to find.</param>
 * <returns>The entry, or a default entry with an empty name when absent.</returns>
 */
FolderEntry entryNamed(const QList<FolderEntry> &list, const QString &name)
{
    for (const FolderEntry &e : list)
        if (e.name == name)
            return e;
    return {};
}

} // namespace

/**
 * <summary>Qt Test class covering the FolderModel listing rule, model surface and watching.</summary>
 * <remarks>Each slot checks one stated rule of the specification.</remarks>
 */
class TstFolderModel : public QObject
{
    Q_OBJECT

private slots:
    // Listing rule

    /** <summary>Hidden entries, those starting with a full stop, are left out.</summary> */
    void listFolder_excludesHidden()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir d(tmp.path());
        QVERIFY(writeFile(d.filePath(".hiddenfile")));
        QVERIFY(d.mkdir(".hiddendir"));
        QVERIFY(writeFile(d.filePath("shown.txt")));
        const QStringList names = namesOf(FolderModel::listFolder(tmp.path()));
        QCOMPARE(names, QStringList{"shown.txt"});
    }

    /** <summary>The entries "." and ".." never appear in a listing.</summary> */
    void listFolder_neverDotOrDotDot()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(writeFile(QDir(tmp.path()).filePath("a.txt")));
        const QStringList names = namesOf(FolderModel::listFolder(tmp.path()));
        QVERIFY(!names.contains("."));
        QVERIFY(!names.contains(".."));
    }

    /** <summary>Folders come before files whatever their names.</summary> */
    void listFolder_foldersBeforeFiles()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir d(tmp.path());
        QVERIFY(writeFile(d.filePath("aaa.txt")));
        QVERIFY(d.mkdir("zzz"));
        QVERIFY(writeFile(d.filePath("bbb.txt")));
        QVERIFY(d.mkdir("mmm"));
        const QStringList names = namesOf(FolderModel::listFolder(tmp.path()));
        QCOMPARE(names, (QStringList{"mmm", "zzz", "aaa.txt", "bbb.txt"}));
    }

    /** <summary>Within a group names are ordered case insensitively.</summary> */
    void listFolder_caseInsensitiveOrder()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir d(tmp.path());
        QVERIFY(writeFile(d.filePath("banana")));
        QVERIFY(writeFile(d.filePath("Cherry")));
        QVERIFY(writeFile(d.filePath("apple")));
        QVERIFY(d.mkdir("Zeta"));
        QVERIFY(d.mkdir("alpha"));
        const QStringList names = namesOf(FolderModel::listFolder(tmp.path()));
        QCOMPARE(names, (QStringList{"alpha", "Zeta", "apple", "banana", "Cherry"}));
    }

    /** <summary>Names differing only by case are still totally ordered, by a case sensitive tie break.</summary> */
    void listFolder_caseSensitiveTieBreak()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir d(tmp.path());
        QVERIFY(writeFile(d.filePath("apple")));
        QVERIFY(writeFile(d.filePath("Apple")));
        QVERIFY(writeFile(d.filePath("APPLE")));
        QVERIFY(writeFile(d.filePath("banana")));
        const QList<FolderEntry> list = FolderModel::listFolder(tmp.path());
        QCOMPARE(list.size(), 4);
        // The three spellings sit together, before banana, in the order
        // given by a plain case sensitive comparison.
        QStringList firstThree = namesOf(list).mid(0, 3);
        QStringList expected{"apple", "Apple", "APPLE"};
        std::sort(expected.begin(), expected.end(), [](const QString &a, const QString &b) {
            return a.compare(b, Qt::CaseSensitive) < 0;
        });
        QCOMPARE(firstThree, expected);
        QCOMPARE(list.at(3).name, QString("banana"));
    }

    /** <summary>entryLessThan is a strict total order: folder before file, then name, and never true both ways.</summary> */
    void entryLessThan_isStrictAndTotal()
    {
        FolderEntry dir;
        dir.name = "zzz";
        dir.isDir = true;
        FolderEntry file;
        file.name = "aaa";
        file.isDir = false;
        QVERIFY(FolderModel::entryLessThan(dir, file));
        QVERIFY(!FolderModel::entryLessThan(file, dir));

        FolderEntry lower;
        lower.name = "apple";
        FolderEntry upper;
        upper.name = "Apple";
        QVERIFY(FolderModel::entryLessThan(lower, upper) != FolderModel::entryLessThan(upper, lower));
        QVERIFY(!FolderModel::entryLessThan(lower, lower));

        FolderEntry b;
        b.name = "Banana";
        QVERIFY(FolderModel::entryLessThan(lower, b));
        QVERIFY(!FolderModel::entryLessThan(b, lower));
    }

    /** <summary>A symbolic link to a folder is listed as a folder, and one to a file as a file.</summary> */
    void listFolder_symlinksListedAsTarget()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir d(tmp.path());
        QVERIFY(d.mkdir("realdir"));
        QVERIFY(writeFile(d.filePath("real.txt")));
        QVERIFY(QFile::link(d.filePath("realdir"), d.filePath("linkdir")));
        QVERIFY(QFile::link(d.filePath("real.txt"), d.filePath("linkfile")));
        const QList<FolderEntry> list = FolderModel::listFolder(tmp.path());
        QVERIFY(entryNamed(list, "linkdir").isDir);
        QVERIFY(!entryNamed(list, "linkfile").name.isEmpty());
        QVERIFY(!entryNamed(list, "linkfile").isDir);
        // Folders, including the linked one, come before files.
        QVERIFY(namesOf(list).indexOf("linkdir") < namesOf(list).indexOf("linkfile"));
    }

    /** <summary>A broken symbolic link is listed, as a file.</summary> */
    void listFolder_brokenLinkIsFile()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir d(tmp.path());
        QVERIFY(QFile::link(d.filePath("does-not-exist"), d.filePath("dangling")));
        const QList<FolderEntry> list = FolderModel::listFolder(tmp.path());
        QCOMPARE(list.size(), 1);
        QCOMPARE(list.at(0).name, QString("dangling"));
        QVERIFY(!list.at(0).isDir);
    }

    /** <summary>A missing path gives an empty listing.</summary> */
    void listFolder_missingPathIsEmpty()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(FolderModel::listFolder(QDir(tmp.path()).filePath("nope")).isEmpty());
    }

    /** <summary>A path that is a file gives an empty listing.</summary> */
    void listFolder_filePathIsEmpty()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString f = QDir(tmp.path()).filePath("plain.txt");
        QVERIFY(writeFile(f));
        QVERIFY(FolderModel::listFolder(f).isEmpty());
    }

    /** <summary>Name, path, isDir, mimeType and iconName are filled for folders and files.</summary> */
    void listFolder_fieldsFilled()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir d(tmp.path());
        QVERIFY(d.mkdir("sub"));
        QVERIFY(writeFile(d.filePath("note.txt"), "Hello, plain text.\n"));
        const QList<FolderEntry> list = FolderModel::listFolder(tmp.path());
        QCOMPARE(list.size(), 2);

        const FolderEntry dir = entryNamed(list, "sub");
        QVERIFY(dir.isDir);
        QCOMPARE(dir.mimeType, QString("inode/directory"));

        const FolderEntry file = entryNamed(list, "note.txt");
        QVERIFY(!file.isDir);
        QVERIFY2(file.mimeType.startsWith("text/"), qPrintable(file.mimeType));

        for (const FolderEntry &e : list) {
            QVERIFY(QFileInfo(e.path).isAbsolute());
            QCOMPARE(QFileInfo(e.path).fileName(), e.name);
            QCOMPARE(QFileInfo(e.path).absolutePath(), QFileInfo(tmp.path()).absoluteFilePath());
            QVERIFY(!e.iconName.isEmpty());
            QVERIFY2(!e.iconName.contains('/'), qPrintable(e.iconName));
        }
    }

    // Model surface

    /** <summary>A fresh model has missing true, no rows and no folder.</summary> */
    void model_freshIsMissingAndEmpty()
    {
        FolderModel m;
        QVERIFY(m.missing());
        QCOMPARE(m.rowCount(), 0);
        QCOMPARE(m.property("count").toInt(), 0);
        QVERIFY(m.folder().isEmpty());
    }

    /** <summary>The default coalescing delay is 150 milliseconds.</summary> */
    void model_defaultCoalesceIs150()
    {
        FolderModel m;
        QCOMPARE(m.coalesceMs(), 150);
    }

    /** <summary>setFolder lists at once and emits each change signal, and refreshed, exactly once.</summary> */
    void setFolder_listsAtOnceWithOneOfEachSignal()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir d(tmp.path());
        QVERIFY(writeFile(d.filePath("a.txt")));
        QVERIFY(writeFile(d.filePath("b.txt")));

        FolderModel m;
        QSignalSpy folderSpy(&m, &FolderModel::folderChanged);
        QSignalSpy countSpy(&m, &FolderModel::countChanged);
        QSignalSpy missingSpy(&m, &FolderModel::missingChanged);
        QSignalSpy refreshedSpy(&m, &FolderModel::refreshed);

        m.setFolder(tmp.path());

        QCOMPARE(m.rowCount(), 2);
        QVERIFY(!m.missing());
        QCOMPARE(m.folder(), tmp.path());
        QCOMPARE(folderSpy.size(), 1);
        QCOMPARE(countSpy.size(), 1);
        QCOMPARE(missingSpy.size(), 1);
        QCOMPARE(refreshedSpy.size(), 1);
    }

    /** <summary>Setting the same path again emits nothing.</summary> */
    void setFolder_samePathEmitsNothing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(writeFile(QDir(tmp.path()).filePath("a.txt")));
        FolderModel m;
        m.setFolder(tmp.path());

        QSignalSpy folderSpy(&m, &FolderModel::folderChanged);
        QSignalSpy countSpy(&m, &FolderModel::countChanged);
        QSignalSpy missingSpy(&m, &FolderModel::missingChanged);
        QSignalSpy refreshedSpy(&m, &FolderModel::refreshed);
        m.setFolder(tmp.path());
        QCOMPARE(folderSpy.size(), 0);
        QCOMPARE(countSpy.size(), 0);
        QCOMPARE(missingSpy.size(), 0);
        QCOMPARE(refreshedSpy.size(), 0);
    }

    /** <summary>An empty folder path is treated as missing, with no rows.</summary> */
    void setFolder_emptyStringIsMissing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(writeFile(QDir(tmp.path()).filePath("a.txt")));
        FolderModel m;
        m.setFolder(tmp.path());
        QVERIFY(!m.missing());
        QCOMPARE(m.rowCount(), 1);

        m.setFolder(QString());
        QVERIFY(m.missing());
        QCOMPARE(m.rowCount(), 0);
    }

    /** <summary>A path that does not exist is missing, with no rows.</summary> */
    void setFolder_nonExistentIsMissing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        FolderModel m;
        m.setFolder(QDir(tmp.path()).filePath("not-there"));
        QVERIFY(m.missing());
        QCOMPARE(m.rowCount(), 0);
    }

    /** <summary>A path that is a file is missing, with no rows.</summary> */
    void setFolder_filePathIsMissing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString f = QDir(tmp.path()).filePath("plain.txt");
        QVERIFY(writeFile(f));
        FolderModel m;
        m.setFolder(f);
        QVERIFY(m.missing());
        QCOMPARE(m.rowCount(), 0);
    }

    /** <summary>roleNames maps the five roles to name, path, isDir, mimeType and iconName.</summary> */
    void roleNames_matchHeader()
    {
        FolderModel m;
        const QHash<int, QByteArray> roles = m.roleNames();
        QCOMPARE(roles.value(FolderModel::NameRole), QByteArray("name"));
        QCOMPARE(roles.value(FolderModel::PathRole), QByteArray("path"));
        QCOMPARE(roles.value(FolderModel::IsDirRole), QByteArray("isDir"));
        QCOMPARE(roles.value(FolderModel::MimeTypeRole), QByteArray("mimeType"));
        QCOMPARE(roles.value(FolderModel::IconNameRole), QByteArray("iconName"));
    }

    /** <summary>data() returns each role's value for a valid row, matching the listing.</summary> */
    void data_rolesMatchEntries()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir d(tmp.path());
        QVERIFY(d.mkdir("sub"));
        QVERIFY(writeFile(d.filePath("note.txt"), "text here\n"));
        FolderModel m;
        m.setFolder(tmp.path());
        QCOMPARE(m.rowCount(), 2);

        const QModelIndex first = m.index(0);
        QCOMPARE(m.data(first, FolderModel::NameRole).toString(), QString("sub"));
        QCOMPARE(m.data(first, FolderModel::PathRole).toString(), d.filePath("sub"));
        QCOMPARE(m.data(first, FolderModel::IsDirRole).toBool(), true);
        QCOMPARE(m.data(first, FolderModel::MimeTypeRole).toString(), QString("inode/directory"));
        QVERIFY(!m.data(first, FolderModel::IconNameRole).toString().isEmpty());

        const QModelIndex second = m.index(1);
        QCOMPARE(m.data(second, FolderModel::NameRole).toString(), QString("note.txt"));
        QCOMPARE(m.data(second, FolderModel::IsDirRole).toBool(), false);
        QVERIFY(m.data(second, FolderModel::MimeTypeRole).toString().startsWith("text/"));
    }

    /** <summary>data() for a row outside the list or an unknown role is an invalid QVariant.</summary> */
    void data_invalidRowOrRoleIsInvalid()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(writeFile(QDir(tmp.path()).filePath("a.txt")));
        FolderModel m;
        m.setFolder(tmp.path());
        QCOMPARE(m.rowCount(), 1);

        QVERIFY(!m.data(m.index(0), Qt::UserRole + 999).isValid());
        QVERIFY(!m.data(m.index(5), FolderModel::NameRole).isValid());
        QVERIFY(!m.data(QModelIndex(), FolderModel::NameRole).isValid());
    }

    // Watching

    /** <summary>Creating a file in the watched folder produces one refresh and the new row.</summary> */
    void watch_newFileAppears()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        FolderModel m;
        m.setCoalesceMs(20);
        m.setFolder(tmp.path());
        QCOMPARE(m.rowCount(), 0);

        QSignalSpy refreshedSpy(&m, &FolderModel::refreshed);
        QVERIFY(writeFile(QDir(tmp.path()).filePath("new.txt")));
        QTRY_COMPARE_WITH_TIMEOUT(m.rowCount(), 1, 8000);
        QCOMPARE(m.data(m.index(0), FolderModel::NameRole).toString(), QString("new.txt"));
        QTest::qWait(300);
        // Creating one file can reach the watcher as more than one event
        // further apart than the short coalesce used here, so a small count
        // is the rule; one per file is what the burst test forbids.
        QVERIFY(refreshedSpy.size() >= 1 && refreshedSpy.size() <= 3);
    }

    /** <summary>A burst of fifteen new files causes a few refreshes at most, not one per file, and all rows appear.</summary> */
    void watch_burstIsCoalesced()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        FolderModel m;
        m.setCoalesceMs(20);
        m.setFolder(tmp.path());

        QSignalSpy refreshedSpy(&m, &FolderModel::refreshed);
        QDir d(tmp.path());
        for (int i = 0; i < 15; ++i)
            QVERIFY(writeFile(d.filePath(QString("file%1.txt").arg(i, 2, 10, QChar('0')))));

        QTRY_COMPARE_WITH_TIMEOUT(m.rowCount(), 15, 8000);
        QTest::qWait(400);
        QCOMPARE(m.rowCount(), 15);
        QVERIFY2(refreshedSpy.size() >= 1, "expected at least one refresh");
        QVERIFY2(refreshedSpy.size() <= 4, qPrintable(QString("too many refreshes: %1").arg(refreshedSpy.size())));
    }

    /** <summary>A file that arrives while the list is being rebuilt is not missed, and the rebuilds then stop.</summary> */
    void watch_fileArrivingDuringRefreshAppears()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        // A folder inside the temporary one: the model watches the parent as
        // well, and anything another program puts in the shared temporary
        // folder would count as a refresh here.
        const QDir box(tmp.filePath("box"));
        QVERIFY(box.mkpath("."));
        FolderModel m;
        m.setCoalesceMs(20);
        m.setFolder(box.path());

        // countChanged comes after the folder was read and before the refresh
        // is over, which is where a file used to be lost.
        bool made = false;
        connect(&m, &FolderModel::countChanged, &m, [&] {
            if (!made)
                made = writeFile(box.filePath("second.txt"));
        });
        QVERIFY(writeFile(box.filePath("first.txt")));
        QTRY_COMPARE_WITH_TIMEOUT(m.rowCount(), 2, 8000);
        QVERIFY(made);

        QTest::qWait(300);
        QSignalSpy refreshedSpy(&m, &FolderModel::refreshed);
        QTest::qWait(500);
        QCOMPARE(refreshedSpy.size(), 0);
    }

    /** <summary>Removing a file from the watched folder removes its row.</summary> */
    void watch_removedFileDisappears()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QDir d(tmp.path());
        QVERIFY(writeFile(d.filePath("keep.txt")));
        QVERIFY(writeFile(d.filePath("gone.txt")));
        FolderModel m;
        m.setCoalesceMs(20);
        m.setFolder(tmp.path());
        QCOMPARE(m.rowCount(), 2);

        QVERIFY(QFile::remove(d.filePath("gone.txt")));
        QTRY_COMPARE_WITH_TIMEOUT(m.rowCount(), 1, 8000);
        QCOMPARE(m.data(m.index(0), FolderModel::NameRole).toString(), QString("keep.txt"));
    }

    /** <summary>Removing the folder itself flips missing to true and empties the rows.</summary> */
    void watch_removedFolderIsMissing()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString sub = QDir(tmp.path()).filePath("watched");
        QVERIFY(QDir().mkdir(sub));
        QVERIFY(writeFile(QDir(sub).filePath("a.txt")));
        FolderModel m;
        m.setCoalesceMs(20);
        m.setFolder(sub);
        QCOMPARE(m.rowCount(), 1);
        QVERIFY(!m.missing());

        QSignalSpy missingSpy(&m, &FolderModel::missingChanged);
        QVERIFY(QDir(sub).removeRecursively());
        QTRY_VERIFY_WITH_TIMEOUT(m.missing(), 8000);
        QCOMPARE(m.rowCount(), 0);
        QVERIFY(missingSpy.size() >= 1);
    }

    /** <summary>Recreating the removed folder at the same path flips missing back to false and lists it again.</summary> */
    void watch_recreatedFolderIsListedAgain()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        const QString sub = QDir(tmp.path()).filePath("watched");
        QVERIFY(QDir().mkdir(sub));
        FolderModel m;
        m.setCoalesceMs(20);
        m.setFolder(sub);
        QVERIFY(!m.missing());

        QVERIFY(QDir(sub).removeRecursively());
        QTRY_VERIFY_WITH_TIMEOUT(m.missing(), 8000);

        QVERIFY(QDir().mkdir(sub));
        QVERIFY(writeFile(QDir(sub).filePath("back.txt")));
        QTRY_VERIFY_WITH_TIMEOUT(!m.missing(), 8000);
        QTRY_COMPARE_WITH_TIMEOUT(m.rowCount(), 1, 8000);
        QCOMPARE(m.data(m.index(0), FolderModel::NameRole).toString(), QString("back.txt"));
    }

    // refresh()

    /** <summary>refresh() rebuilds at once and emits refreshed exactly once.</summary> */
    void refresh_rebuildsAtOnceAndEmitsOnce()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        FolderModel m;
        m.setCoalesceMs(5000); // long, so only an explicit refresh can explain a change
        m.setFolder(tmp.path());
        QCOMPARE(m.rowCount(), 0);

        QVERIFY(writeFile(QDir(tmp.path()).filePath("x.txt")));
        QSignalSpy refreshedSpy(&m, &FolderModel::refreshed);
        m.refresh();
        QCOMPARE(m.rowCount(), 1);
        QCOMPARE(refreshedSpy.size(), 1);
    }

    /** <summary>refresh() cancels a pending coalesced refresh, so a burst followed by refresh() ends with few refreshes.</summary> */
    void refresh_cancelsPendingCoalescedRefresh()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        FolderModel m;
        m.setCoalesceMs(200);
        m.setFolder(tmp.path());

        QSignalSpy refreshedSpy(&m, &FolderModel::refreshed);
        QDir d(tmp.path());
        for (int i = 0; i < 10; ++i)
            QVERIFY(writeFile(d.filePath(QString("f%1.txt").arg(i))));
        m.refresh();
        QCOMPARE(m.rowCount(), 10);

        QTest::qWait(1000);
        QCOMPARE(m.rowCount(), 10);
        QVERIFY2(refreshedSpy.size() <= 3, qPrintable(QString("too many refreshes: %1").arg(refreshedSpy.size())));
    }

    // setCoalesceMs

    /** <summary>A negative delay is treated as zero.</summary> */
    void setCoalesceMs_negativeBecomesZero_data()
    {
        QTest::addColumn<int>("input");
        QTest::newRow("minus one") << -1;
        QTest::newRow("minus large") << -5000;
    }

    /** <summary>Negative input is stored as 0 and the change is announced.</summary> */
    void setCoalesceMs_negativeBecomesZero()
    {
        QFETCH(int, input);
        FolderModel m;
        m.setCoalesceMs(40);
        QSignalSpy spy(&m, &FolderModel::coalesceMsChanged);
        m.setCoalesceMs(input);
        QCOMPARE(m.coalesceMs(), 0);
        QCOMPARE(spy.size(), 1);
    }

    /** <summary>A new value emits coalesceMsChanged once and is stored.</summary> */
    void setCoalesceMs_changeEmits()
    {
        FolderModel m;
        QSignalSpy spy(&m, &FolderModel::coalesceMsChanged);
        m.setCoalesceMs(30);
        QCOMPARE(m.coalesceMs(), 30);
        QCOMPARE(spy.size(), 1);
    }

    /** <summary>Setting the same value emits nothing.</summary> */
    void setCoalesceMs_sameValueEmitsNothing()
    {
        FolderModel m;
        m.setCoalesceMs(30);
        QSignalSpy spy(&m, &FolderModel::coalesceMsChanged);
        m.setCoalesceMs(30);
        QCOMPARE(spy.size(), 0);
    }

    /** <summary>Setting a negative value when the delay is already zero emits nothing.</summary> */
    void setCoalesceMs_negativeWhenZeroEmitsNothing()
    {
        FolderModel m;
        m.setCoalesceMs(0);
        QSignalSpy spy(&m, &FolderModel::coalesceMsChanged);
        m.setCoalesceMs(-10);
        QCOMPARE(m.coalesceMs(), 0);
        QCOMPARE(spy.size(), 0);
    }

    // open()

    /** <summary>open() returns false for a row outside the list, on an empty model and a populated one.</summary> */
    void open_outOfRangeReturnsFalse()
    {
        FolderModel empty;
        QVERIFY(!empty.open(0));
        QVERIFY(!empty.open(-1));

        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        QVERIFY(writeFile(QDir(tmp.path()).filePath("a.txt")));
        FolderModel m;
        m.setFolder(tmp.path());
        QCOMPARE(m.rowCount(), 1);
        QVERIFY(!m.open(1));
        QVERIFY(!m.open(-1));
        QVERIFY(!m.open(1000));
    }
};

QTEST_GUILESS_MAIN(TstFolderModel)
#include "tst_foldermodel.moc"
