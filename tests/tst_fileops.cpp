/**
 * <summary>
 * Unit tests for FileOps, written from the header and PLAN.md sections 5.4,
 * 5.5 and 7 alone, apart from the three drag tests at the end, written by the
 * implementer with the drag rework of 30/11/2026.
 * </summary>
 * <remarks>
 * Every test builds its own tree inside a QTemporaryDir, so nothing outside
 * the temporary folder is touched. The wastebasket and the open calls reach
 * the real desktop and are checked by hand, so they are not called here; nor
 * is the platform drag, for the same reason.
 * </remarks>
 */

#include "FileOps.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QMimeData>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QCoreApplication>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

/**
 * <summary>Writes a small file, creating nothing else, and returns whether it worked.</summary>
 * <param name="path">Absolute path of the file.</param>
 * <param name="content">Bytes to write.</param>
 * <returns>True when the file was written in full.</returns>
 */
bool writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    return file.write(content) == content.size();
}

/**
 * <summary>Reads a whole file.</summary>
 * <param name="path">Absolute path of the file.</param>
 * <returns>The bytes, or an empty array when the file cannot be read.</returns>
 */
QByteArray readFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    return file.readAll();
}

/**
 * <summary>Makes a folder, parents included.</summary>
 * <param name="path">Absolute path of the folder.</param>
 * <returns>True when the folder exists afterwards.</returns>
 */
bool makeDir(const QString &path)
{
    return QDir().mkpath(path);
}

/**
 * <summary>Whether anything exists at the path, a broken link included.</summary>
 * <param name="path">Absolute path.</param>
 * <returns>True when an entry is there.</returns>
 */
bool present(const QString &path)
{
    return QFileInfo::exists(path) || QFileInfo(path).isSymLink();
}

/** <summary>Folder permissions 0700: the owner alone.</summary> */
constexpr QFile::Permissions privateFolder = QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner;
/** <summary>Folder permissions 0500: the owner alone, and nothing may be added or removed.</summary> */
constexpr QFile::Permissions readOnlyFolder = QFile::ReadOwner | QFile::ExeOwner;
/** <summary>The nine ordinary permission bits, without the four QFileInfo adds for the user running the test.</summary> */
constexpr QFile::Permissions ownerGroupOther = QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner | QFile::ReadGroup | QFile::WriteGroup
    | QFile::ExeGroup | QFile::ReadOther | QFile::WriteOther | QFile::ExeOther;

} // namespace

/**
 * <summary>Test class for the static and instance functions of FileOps.</summary>
 * <remarks>One slot per stated rule; data driven slots name their cases.</remarks>
 */
class TstFileOps : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>A free name is returned exactly as given.</summary> */
    void uniqueNameFreeNameIsUnchanged();

    /** <summary>A clashing name gets the numbered suffix before the last full stop.</summary> */
    void uniqueNameClash();
    /** <summary>Data for uniqueNameClash: the name, what already exists, and the expected result.</summary> */
    void uniqueNameClash_data();

    /** <summary>A clashing folder name is treated like a clashing file name.</summary> */
    void uniqueNameClashingFolder();

    /** <summary>Moving a file puts it at destination/name, removes the source and keeps the content.</summary> */
    void moveToFolderMovesFile();
    /** <summary>A free name is kept on a move.</summary> */
    void moveToFolderKeepsFreeName();
    /** <summary>A clashing name takes the unique name and the existing file is untouched.</summary> */
    void moveToFolderClashTakesUniqueName();
    /** <summary>Moving a folder moves its whole tree.</summary> */
    void moveToFolderMovesWholeTree();
    /** <summary>A source already directly in the destination returns ok with the source path and changes nothing.</summary> */
    void moveToFolderAlreadyThereIsNoOp();
    /** <summary>A missing source fails with a message and nothing is created.</summary> */
    void moveToFolderMissingSourceFails();
    /** <summary>A destination that is not a folder fails and the source stays.</summary> */
    void moveToFolderDestinationNotFolderFails();
    /** <summary>A destination equal to the source folder fails and the source stays.</summary> */
    void moveToFolderDestinationIsSourceFails();
    /** <summary>A destination inside the folder being moved fails and the tree stays.</summary> */
    void moveToFolderDestinationInsideSourceFails();
    /** <summary>A failure message names the file and never contains the full temporary path.</summary> */
    void moveToFolderMessageNamesFileNotPath();

    /** <summary>Copying a file leaves both in place with the same content.</summary> */
    void copyToFolderCopiesFile();
    /** <summary>Copying a folder is recursive and includes hidden entries.</summary> */
    void copyToFolderCopiesFolderRecursivelyWithHidden();
    /** <summary>A source already in the destination is copied under a unique name.</summary> */
    void copyToFolderSameFolderGetsUniqueName();
    /** <summary>A missing source fails with a message.</summary> */
    void copyToFolderMissingSourceFails();
    /** <summary>A destination that is not a folder fails with a message.</summary> */
    void copyToFolderDestinationNotFolderFails();

    /** <summary>moveByCopy moves a file to an explicit destination path.</summary> */
    void moveByCopyMovesFile();
    /** <summary>moveByCopy moves a folder tree to an explicit destination path.</summary> */
    void moveByCopyMovesTree();
    /** <summary>moveByCopy fails and leaves the source alone when the destination already exists.</summary> */
    void moveByCopyDestinationExistsFails();
    /** <summary>moveByCopy fails and leaves nothing behind when the destination parent is missing.</summary> */
    void moveByCopyMissingParentFails();

    /** <summary>isLocal accepts only a file URL with a non empty path.</summary> */
    void isLocal();
    /** <summary>Data for isLocal: the URL and whether it counts as local.</summary> */
    void isLocal_data();

    /** <summary>moveInto returns true on success and emits no failed signal.</summary> */
    void moveIntoSuccessIsSilent();
    /** <summary>moveInto returns false on failure and emits failed once with a message.</summary> */
    void moveIntoFailureEmitsOnce();
    /** <summary>copyInto returns true on success and emits no failed signal.</summary> */
    void copyIntoSuccessIsSilent();
    /** <summary>copyInto returns false on failure and emits failed once with a message.</summary> */
    void copyIntoFailureEmitsOnce();

    /** <summary>An empty drop returns 0 and emits nothing.</summary> */
    void dropUrlsEmptyListDoesNothing();
    /** <summary>Local files dropped with move true are moved, counted, and cause no failure.</summary> */
    void dropUrlsMovesLocalFiles();
    /** <summary>Local files dropped with move false are copied.</summary> */
    void dropUrlsCopiesLocalFiles();
    /** <summary>A mixed drop counts the local file and reports the remote refusal once, with the count.</summary> */
    void dropUrlsRemoteRefusedOnceWithCount();
    /** <summary>A local URL for a missing file emits failed once and counts nothing.</summary> */
    void dropUrlsMissingLocalFileFails();

    // Pinned after the phase 3 adversarial pass (JOURNAL.md, 28/11/2026).
    /** <summary>A dangling symbolic link at the wanted name counts as a clash, so it is neither replaced nor removed.</summary> */
    void danglingLinkAtTargetIsAClash();
    /** <summary>A symbolic link inside a copied tree arrives as a link with the same target text, not as a copy of its target.</summary> */
    void copyKeepsSymbolicLinksAsLinks();
    /** <summary>A destination reached through a link back into the source is refused as into itself.</summary> */
    void linkedDestinationInsideSourceIsRefused();
    /** <summary>A link to the entry's own folder is the same folder, so the move is a no op.</summary> */
    void moveOntoLinkToOwnFolderIsNoOp();
    /** <summary>A trailing slash on the source path is harmless and the message still names the entry.</summary> */
    void trailingSlashOnSourceIsHarmless();
    /** <summary>The drag mark names this process, so a mark from elsewhere is not treated as our own.</summary> */
    void dragMarkIsProcessSpecific();
    /** <summary>A drag's data carries the file as its only URL and the box's mark, and belongs to the caller.</summary> */
    void dragMimeDataCarriesUrlAndMark();
    /** <summary>The own drag's URL and mark are there only between the start and the end of a drag, and dragging signals each change once.</summary> */
    void ownDragDetailsOnlyWhileDragging();
    /** <summary>A drag asked for with no file starts nothing and leaves dragging false.</summary> */
    void startDragWithoutPathDoesNothing();

    // Pinned after the code review of 15/12/2026.
    /** <summary>Copied folders keep their own permissions, at every depth, so a private folder stays private.</summary> */
    void copyKeepsFolderPermissions();
    /** <summary>The copy a move falls back to keeps folder permissions too.</summary> */
    void moveByCopyKeepsFolderPermissions();
    /** <summary>A copy that fails part way is removed whole, even past a read only folder already copied.</summary> */
    void failedCopyWithReadOnlyFolderLeavesNothing();
    /** <summary>While a copy runs, the folder being made is open to its owner alone, whatever the source allows.</summary> */
    void folderIsPrivateWhileCopying();
    /** <summary>A link to a folder that holds the destination is an entry like any other, so it can be moved and copied there.</summary> */
    void linkToFolderAboveDestinationMoves();
    /** <summary>A link is refused as into itself when the destination's own path runs through it, since moving it would take that path away.</summary> */
    void linkOnThePathToDestinationIsRefused();
    /** <summary>A link to a file moved to another file system arrives as the link, not as a copy of the file.</summary> */
    void linkMovedAcrossFileSystemsStaysALink();
};

void TstFileOps::uniqueNameFreeNameIsUnchanged()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(writeFile(tmp.filePath("other.txt"), "x"));
    QCOMPARE(FileOps::uniqueName(tmp.path(), "notes.txt"), QStringLiteral("notes.txt"));
}

void TstFileOps::uniqueNameClash_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QStringList>("existing");
    QTest::addColumn<QString>("expected");

    QTest::newRow("plain suffix") << "notes.txt" << QStringList{"notes.txt"} << "notes (2).txt";
    QTest::newRow("second clash") << "notes.txt" << QStringList{"notes.txt", "notes (2).txt"} << "notes (3).txt";
    QTest::newRow("last full stop") << "archive.tar.gz" << QStringList{"archive.tar.gz"} << "archive.tar (2).gz";
    QTest::newRow("no full stop") << "Makefile" << QStringList{"Makefile"} << "Makefile (2)";
    QTest::newRow("leading full stop only") << ".hidden" << QStringList{".hidden"} << ".hidden (2)";
}

void TstFileOps::uniqueNameClash()
{
    QFETCH(QString, name);
    QFETCH(QStringList, existing);
    QFETCH(QString, expected);

    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    for (const QString &entry : existing) {
        QVERIFY(writeFile(tmp.filePath(entry), "x"));
    }
    QCOMPARE(FileOps::uniqueName(tmp.path(), name), expected);
}

void TstFileOps::uniqueNameClashingFolder()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("Photos")));
    QCOMPARE(FileOps::uniqueName(tmp.path(), "Photos"), QStringLiteral("Photos (2)"));
    QVERIFY(makeDir(tmp.filePath("Photos (2)")));
    QCOMPARE(FileOps::uniqueName(tmp.path(), "Photos"), QStringLiteral("Photos (3)"));
}

void TstFileOps::moveToFolderMovesFile()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    const QString source = tmp.filePath("a/one.txt");
    QVERIFY(writeFile(source, "alpha"));

    const FileOpResult result = FileOps::moveToFolder(source, tmp.filePath("b"));
    QVERIFY2(result.ok, qPrintable(result.message));
    QCOMPARE(result.path, tmp.filePath("b/one.txt"));
    QVERIFY(!present(source));
    QCOMPARE(readFile(tmp.filePath("b/one.txt")), QByteArray("alpha"));
}

void TstFileOps::moveToFolderKeepsFreeName()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("b/unrelated.txt"), "zzz"));
    QVERIFY(writeFile(tmp.filePath("a/report.txt"), "beta"));

    const FileOpResult result = FileOps::moveToFolder(tmp.filePath("a/report.txt"), tmp.filePath("b"));
    QVERIFY(result.ok);
    QCOMPARE(QFileInfo(result.path).fileName(), QStringLiteral("report.txt"));
}

void TstFileOps::moveToFolderClashTakesUniqueName()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/notes.txt"), "incoming"));
    QVERIFY(writeFile(tmp.filePath("b/notes.txt"), "existing"));

    const FileOpResult result = FileOps::moveToFolder(tmp.filePath("a/notes.txt"), tmp.filePath("b"));
    QVERIFY2(result.ok, qPrintable(result.message));
    QCOMPARE(result.path, tmp.filePath("b/notes (2).txt"));
    QCOMPARE(readFile(tmp.filePath("b/notes.txt")), QByteArray("existing"));
    QCOMPARE(readFile(tmp.filePath("b/notes (2).txt")), QByteArray("incoming"));
    QVERIFY(!present(tmp.filePath("a/notes.txt")));
}

void TstFileOps::moveToFolderMovesWholeTree()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a/project/inner")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/project/top.txt"), "top"));
    QVERIFY(writeFile(tmp.filePath("a/project/inner/deep.txt"), "deep"));

    const FileOpResult result = FileOps::moveToFolder(tmp.filePath("a/project"), tmp.filePath("b"));
    QVERIFY2(result.ok, qPrintable(result.message));
    QCOMPARE(result.path, tmp.filePath("b/project"));
    QVERIFY(!present(tmp.filePath("a/project")));
    QCOMPARE(readFile(tmp.filePath("b/project/top.txt")), QByteArray("top"));
    QCOMPARE(readFile(tmp.filePath("b/project/inner/deep.txt")), QByteArray("deep"));
}

void TstFileOps::moveToFolderAlreadyThereIsNoOp()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    const QString source = tmp.filePath("a/stay.txt");
    QVERIFY(writeFile(source, "stay"));

    const FileOpResult result = FileOps::moveToFolder(source, tmp.filePath("a"));
    QVERIFY(result.ok);
    QCOMPARE(result.path, source);
    QCOMPARE(readFile(source), QByteArray("stay"));
    QVERIFY(!present(tmp.filePath("a/stay (2).txt")));
    QCOMPARE(QDir(tmp.filePath("a")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden).size(), 1);
}

void TstFileOps::moveToFolderMissingSourceFails()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("b")));

    const FileOpResult result = FileOps::moveToFolder(tmp.filePath("a/ghost.txt"), tmp.filePath("b"));
    QVERIFY(!result.ok);
    QVERIFY(!result.message.isEmpty());
    QVERIFY(QDir(tmp.filePath("b")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).isEmpty());
}

void TstFileOps::moveToFolderDestinationNotFolderFails()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(writeFile(tmp.filePath("one.txt"), "one"));
    QVERIFY(writeFile(tmp.filePath("plain.txt"), "plain"));

    const FileOpResult onFile = FileOps::moveToFolder(tmp.filePath("one.txt"), tmp.filePath("plain.txt"));
    QVERIFY(!onFile.ok);
    QVERIFY(!onFile.message.isEmpty());
    QVERIFY(present(tmp.filePath("one.txt")));

    const FileOpResult onMissing = FileOps::moveToFolder(tmp.filePath("one.txt"), tmp.filePath("nowhere"));
    QVERIFY(!onMissing.ok);
    QVERIFY(!onMissing.message.isEmpty());
    QVERIFY(present(tmp.filePath("one.txt")));
}

void TstFileOps::moveToFolderDestinationIsSourceFails()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("folder")));
    QVERIFY(writeFile(tmp.filePath("folder/in.txt"), "in"));

    const FileOpResult result = FileOps::moveToFolder(tmp.filePath("folder"), tmp.filePath("folder"));
    QVERIFY(!result.ok);
    QVERIFY(!result.message.isEmpty());
    QCOMPARE(readFile(tmp.filePath("folder/in.txt")), QByteArray("in"));
}

void TstFileOps::moveToFolderDestinationInsideSourceFails()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("folder/sub")));
    QVERIFY(writeFile(tmp.filePath("folder/sub/in.txt"), "in"));

    const FileOpResult result = FileOps::moveToFolder(tmp.filePath("folder"), tmp.filePath("folder/sub"));
    QVERIFY(!result.ok);
    QVERIFY(!result.message.isEmpty());
    QVERIFY(QFileInfo(tmp.filePath("folder")).isDir());
    QCOMPARE(readFile(tmp.filePath("folder/sub/in.txt")), QByteArray("in"));
    QVERIFY(!present(tmp.filePath("folder/sub/folder")));
}

void TstFileOps::moveToFolderMessageNamesFileNotPath()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("b")));

    const FileOpResult missing = FileOps::moveToFolder(tmp.filePath("vanished.txt"), tmp.filePath("b"));
    QVERIFY(!missing.ok);
    QVERIFY2(missing.message.contains("vanished.txt"), qPrintable(missing.message));
    QVERIFY2(!missing.message.contains(tmp.path()), qPrintable(missing.message));

    QVERIFY(writeFile(tmp.filePath("real.txt"), "r"));
    QVERIFY(writeFile(tmp.filePath("plain.txt"), "p"));
    const FileOpResult notFolder = FileOps::moveToFolder(tmp.filePath("real.txt"), tmp.filePath("plain.txt"));
    QVERIFY(!notFolder.ok);
    QVERIFY2(notFolder.message.contains("real.txt"), qPrintable(notFolder.message));
    QVERIFY2(!notFolder.message.contains(tmp.path()), qPrintable(notFolder.message));
}

void TstFileOps::copyToFolderCopiesFile()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/data.txt"), "gamma"));

    const FileOpResult result = FileOps::copyToFolder(tmp.filePath("a/data.txt"), tmp.filePath("b"));
    QVERIFY2(result.ok, qPrintable(result.message));
    QCOMPARE(result.path, tmp.filePath("b/data.txt"));
    QCOMPARE(readFile(tmp.filePath("a/data.txt")), QByteArray("gamma"));
    QCOMPARE(readFile(tmp.filePath("b/data.txt")), QByteArray("gamma"));
}

void TstFileOps::copyToFolderCopiesFolderRecursivelyWithHidden()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a/set/inner")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/set/visible.txt"), "vis"));
    QVERIFY(writeFile(tmp.filePath("a/set/.secret"), "hid"));
    QVERIFY(writeFile(tmp.filePath("a/set/inner/deep.txt"), "deep"));

    const FileOpResult result = FileOps::copyToFolder(tmp.filePath("a/set"), tmp.filePath("b"));
    QVERIFY2(result.ok, qPrintable(result.message));
    QCOMPARE(result.path, tmp.filePath("b/set"));
    QCOMPARE(readFile(tmp.filePath("b/set/visible.txt")), QByteArray("vis"));
    QCOMPARE(readFile(tmp.filePath("b/set/.secret")), QByteArray("hid"));
    QCOMPARE(readFile(tmp.filePath("b/set/inner/deep.txt")), QByteArray("deep"));
    QCOMPARE(readFile(tmp.filePath("a/set/.secret")), QByteArray("hid"));
}

void TstFileOps::copyToFolderSameFolderGetsUniqueName()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    const QString source = tmp.filePath("a/doc.txt");
    QVERIFY(writeFile(source, "delta"));

    const FileOpResult result = FileOps::copyToFolder(source, tmp.filePath("a"));
    QVERIFY2(result.ok, qPrintable(result.message));
    QVERIFY(result.path != source);
    QCOMPARE(result.path, tmp.filePath("a/doc (2).txt"));
    QCOMPARE(readFile(source), QByteArray("delta"));
    QCOMPARE(readFile(result.path), QByteArray("delta"));
}

void TstFileOps::copyToFolderMissingSourceFails()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("b")));

    const FileOpResult result = FileOps::copyToFolder(tmp.filePath("ghost.txt"), tmp.filePath("b"));
    QVERIFY(!result.ok);
    QVERIFY(!result.message.isEmpty());
    QVERIFY(!result.message.contains(tmp.path()));
    QVERIFY(QDir(tmp.filePath("b")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).isEmpty());
}

void TstFileOps::copyToFolderDestinationNotFolderFails()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(writeFile(tmp.filePath("one.txt"), "one"));
    QVERIFY(writeFile(tmp.filePath("plain.txt"), "plain"));

    const FileOpResult result = FileOps::copyToFolder(tmp.filePath("one.txt"), tmp.filePath("plain.txt"));
    QVERIFY(!result.ok);
    QVERIFY(!result.message.isEmpty());
    QCOMPARE(readFile(tmp.filePath("plain.txt")), QByteArray("plain"));
    QCOMPARE(readFile(tmp.filePath("one.txt")), QByteArray("one"));
}

void TstFileOps::moveByCopyMovesFile()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/f.txt"), "epsilon"));

    const FileOpResult result = FileOps::moveByCopy(tmp.filePath("a/f.txt"), tmp.filePath("b/renamed.txt"));
    QVERIFY2(result.ok, qPrintable(result.message));
    QCOMPARE(result.path, tmp.filePath("b/renamed.txt"));
    QVERIFY(!present(tmp.filePath("a/f.txt")));
    QCOMPARE(readFile(tmp.filePath("b/renamed.txt")), QByteArray("epsilon"));
}

void TstFileOps::moveByCopyMovesTree()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a/tree/sub")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/tree/one.txt"), "1"));
    QVERIFY(writeFile(tmp.filePath("a/tree/sub/two.txt"), "22"));

    const FileOpResult result = FileOps::moveByCopy(tmp.filePath("a/tree"), tmp.filePath("b/tree"));
    QVERIFY2(result.ok, qPrintable(result.message));
    QCOMPARE(result.path, tmp.filePath("b/tree"));
    QVERIFY(!present(tmp.filePath("a/tree")));
    QCOMPARE(readFile(tmp.filePath("b/tree/one.txt")), QByteArray("1"));
    QCOMPARE(readFile(tmp.filePath("b/tree/sub/two.txt")), QByteArray("22"));
}

void TstFileOps::moveByCopyDestinationExistsFails()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/f.txt"), "source"));
    QVERIFY(writeFile(tmp.filePath("b/f.txt"), "occupant"));

    const FileOpResult result = FileOps::moveByCopy(tmp.filePath("a/f.txt"), tmp.filePath("b/f.txt"));
    QVERIFY(!result.ok);
    QVERIFY(!result.message.isEmpty());
    QCOMPARE(readFile(tmp.filePath("a/f.txt")), QByteArray("source"));
    QCOMPARE(readFile(tmp.filePath("b/f.txt")), QByteArray("occupant"));
}

void TstFileOps::moveByCopyMissingParentFails()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(writeFile(tmp.filePath("a/f.txt"), "source"));

    const FileOpResult result = FileOps::moveByCopy(tmp.filePath("a/f.txt"), tmp.filePath("nodir/f.txt"));
    QVERIFY(!result.ok);
    QVERIFY(!result.message.isEmpty());
    QCOMPARE(readFile(tmp.filePath("a/f.txt")), QByteArray("source"));
    QVERIFY(!present(tmp.filePath("nodir/f.txt")));
    QVERIFY(!present(tmp.filePath("nodir")));
}

void TstFileOps::isLocal_data()
{
    QTest::addColumn<QUrl>("url");
    QTest::addColumn<bool>("expected");

    QTest::newRow("local file") << QUrl::fromLocalFile("/some/path/file.txt") << true;
    QTest::newRow("http") << QUrl("http://example.com/file.txt") << false;
    QTest::newRow("empty") << QUrl() << false;
    QTest::newRow("file scheme empty path") << QUrl("file:") << false;
    QTest::newRow("mailto") << QUrl("mailto:someone@example.com") << false;
}

void TstFileOps::isLocal()
{
    QFETCH(QUrl, url);
    QFETCH(bool, expected);
    QCOMPARE(FileOps::isLocal(url), expected);
}

void TstFileOps::moveIntoSuccessIsSilent()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/f.txt"), "m"));

    FileOps ops;
    QSignalSpy spy(&ops, &FileOps::failed);
    QVERIFY(ops.moveInto(tmp.filePath("a/f.txt"), tmp.filePath("b")));
    QCOMPARE(spy.count(), 0);
    QVERIFY(present(tmp.filePath("b/f.txt")));
    QVERIFY(!present(tmp.filePath("a/f.txt")));
}

void TstFileOps::moveIntoFailureEmitsOnce()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("b")));

    FileOps ops;
    QSignalSpy spy(&ops, &FileOps::failed);
    QVERIFY(!ops.moveInto(tmp.filePath("ghost.txt"), tmp.filePath("b")));
    QCOMPARE(spy.count(), 1);
    QVERIFY(!spy.at(0).at(0).toString().isEmpty());
}

void TstFileOps::copyIntoSuccessIsSilent()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/f.txt"), "c"));

    FileOps ops;
    QSignalSpy spy(&ops, &FileOps::failed);
    QVERIFY(ops.copyInto(tmp.filePath("a/f.txt"), tmp.filePath("b")));
    QCOMPARE(spy.count(), 0);
    QVERIFY(present(tmp.filePath("b/f.txt")));
    QVERIFY(present(tmp.filePath("a/f.txt")));
}

void TstFileOps::copyIntoFailureEmitsOnce()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(writeFile(tmp.filePath("f.txt"), "c"));

    FileOps ops;
    QSignalSpy spy(&ops, &FileOps::failed);
    QVERIFY(!ops.copyInto(tmp.filePath("f.txt"), tmp.filePath("not a folder")));
    QCOMPARE(spy.count(), 1);
    QVERIFY(!spy.at(0).at(0).toString().isEmpty());
}

void TstFileOps::dropUrlsEmptyListDoesNothing()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("b")));

    FileOps ops;
    QSignalSpy spy(&ops, &FileOps::failed);
    QCOMPARE(ops.dropUrls({}, tmp.filePath("b"), true), 0);
    QCOMPARE(spy.count(), 0);
}

void TstFileOps::dropUrlsMovesLocalFiles()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/one.txt"), "1"));
    QVERIFY(writeFile(tmp.filePath("a/two.txt"), "2"));

    FileOps ops;
    QSignalSpy spy(&ops, &FileOps::failed);
    const QList<QUrl> urls{QUrl::fromLocalFile(tmp.filePath("a/one.txt")),
                           QUrl::fromLocalFile(tmp.filePath("a/two.txt"))};
    QCOMPARE(ops.dropUrls(urls, tmp.filePath("b"), true), 2);
    QCOMPARE(spy.count(), 0);
    QVERIFY(!present(tmp.filePath("a/one.txt")));
    QVERIFY(!present(tmp.filePath("a/two.txt")));
    QCOMPARE(readFile(tmp.filePath("b/one.txt")), QByteArray("1"));
    QCOMPARE(readFile(tmp.filePath("b/two.txt")), QByteArray("2"));
}

void TstFileOps::dropUrlsCopiesLocalFiles()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/one.txt"), "1"));
    QVERIFY(writeFile(tmp.filePath("a/two.txt"), "2"));

    FileOps ops;
    QSignalSpy spy(&ops, &FileOps::failed);
    const QList<QUrl> urls{QUrl::fromLocalFile(tmp.filePath("a/one.txt")),
                           QUrl::fromLocalFile(tmp.filePath("a/two.txt"))};
    QCOMPARE(ops.dropUrls(urls, tmp.filePath("b"), false), 2);
    QCOMPARE(spy.count(), 0);
    QCOMPARE(readFile(tmp.filePath("a/one.txt")), QByteArray("1"));
    QCOMPARE(readFile(tmp.filePath("a/two.txt")), QByteArray("2"));
    QCOMPARE(readFile(tmp.filePath("b/one.txt")), QByteArray("1"));
    QCOMPARE(readFile(tmp.filePath("b/two.txt")), QByteArray("2"));
}

void TstFileOps::dropUrlsRemoteRefusedOnceWithCount()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/one.txt"), "1"));

    FileOps ops;
    QSignalSpy spy(&ops, &FileOps::failed);
    const QList<QUrl> urls{QUrl("http://example.com/a.png"),
                           QUrl::fromLocalFile(tmp.filePath("a/one.txt")),
                           QUrl("http://example.com/b.png")};
    QCOMPARE(ops.dropUrls(urls, tmp.filePath("b"), true), 1);
    QCOMPARE(spy.count(), 1);
    const QString message = spy.at(0).at(0).toString();
    QVERIFY2(message.contains("2") || message.contains("two", Qt::CaseInsensitive), qPrintable(message));
    QVERIFY(present(tmp.filePath("b/one.txt")));
}

void TstFileOps::dropUrlsMissingLocalFileFails()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("b")));

    FileOps ops;
    QSignalSpy spy(&ops, &FileOps::failed);
    const QList<QUrl> urls{QUrl::fromLocalFile(tmp.filePath("ghost.txt"))};
    QCOMPARE(ops.dropUrls(urls, tmp.filePath("b"), true), 0);
    QCOMPARE(spy.count(), 1);
    QVERIFY(!spy.at(0).at(0).toString().isEmpty());
}

void TstFileOps::danglingLinkAtTargetIsAClash()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a")));
    QVERIFY(makeDir(tmp.filePath("b")));
    QVERIFY(writeFile(tmp.filePath("a/f.txt"), "real"));
    QVERIFY(QFile::link(tmp.filePath("nowhere"), tmp.filePath("b/f.txt")));
    QVERIFY(QFileInfo(tmp.filePath("b/f.txt")).isSymLink());

    QCOMPARE(FileOps::uniqueName(tmp.filePath("b"), "f.txt"), QStringLiteral("f (2).txt"));

    const FileOpResult moved = FileOps::moveToFolder(tmp.filePath("a/f.txt"), tmp.filePath("b"));
    QVERIFY(moved.ok);
    QCOMPARE(moved.path, tmp.filePath("b/f (2).txt"));
    QVERIFY(QFileInfo(tmp.filePath("b/f.txt")).isSymLink());

    QVERIFY(writeFile(tmp.filePath("a/g.txt"), "copy me"));
    QVERIFY(QFile::link(tmp.filePath("nowhere"), tmp.filePath("b/g.txt")));
    const FileOpResult copied = FileOps::copyToFolder(tmp.filePath("a/g.txt"), tmp.filePath("b"));
    QVERIFY(copied.ok);
    QCOMPARE(copied.path, tmp.filePath("b/g (2).txt"));
    QVERIFY(QFileInfo(tmp.filePath("b/g.txt")).isSymLink());
}

void TstFileOps::copyKeepsSymbolicLinksAsLinks()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("src/tree")));
    QVERIFY(makeDir(tmp.filePath("outside")));
    QVERIFY(writeFile(tmp.filePath("outside/big.txt"), "elsewhere"));
    QVERIFY(QFile::link(tmp.filePath("outside"), tmp.filePath("src/tree/ext")));
    QVERIFY(QFile::link(QStringLiteral("gone"), tmp.filePath("src/tree/broken")));
    QVERIFY(makeDir(tmp.filePath("dest")));

    const FileOpResult r = FileOps::copyToFolder(tmp.filePath("src/tree"), tmp.filePath("dest"));
    QVERIFY2(r.ok, qPrintable(r.message));
    const QFileInfo ext(tmp.filePath("dest/tree/ext"));
    QVERIFY(ext.isSymLink());
    QCOMPARE(ext.readSymLink(), tmp.filePath("outside"));
    const QFileInfo broken(tmp.filePath("dest/tree/broken"));
    QVERIFY(broken.isSymLink());
    QCOMPARE(broken.readSymLink(), QStringLiteral("gone"));
    QVERIFY(QFileInfo::exists(tmp.filePath("outside/big.txt")));
}

void TstFileOps::linkedDestinationInsideSourceIsRefused()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("a/sub")));
    QVERIFY(writeFile(tmp.filePath("a/keep.txt"), "k"));
    QVERIFY(QFile::link(tmp.filePath("a/sub"), tmp.filePath("link")));

    const FileOpResult r = FileOps::moveToFolder(tmp.filePath("a"), tmp.filePath("link"));
    QVERIFY(!r.ok);
    QVERIFY(r.message.contains(QStringLiteral("into itself")));
    QVERIFY(QFileInfo::exists(tmp.filePath("a/keep.txt")));
    QVERIFY(!present(tmp.filePath("a/sub/a")));
}

void TstFileOps::moveOntoLinkToOwnFolderIsNoOp()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("d")));
    QVERIFY(writeFile(tmp.filePath("d/f.txt"), "f"));
    QVERIFY(QFile::link(tmp.filePath("d"), tmp.filePath("ld")));

    const FileOpResult r = FileOps::moveToFolder(tmp.filePath("d/f.txt"), tmp.filePath("ld"));
    QVERIFY(r.ok);
    QCOMPARE(r.path, tmp.filePath("d/f.txt"));
    QVERIFY(!present(tmp.filePath("d/f (2).txt")));
}

void TstFileOps::trailingSlashOnSourceIsHarmless()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("real/inner")));
    QVERIFY(makeDir(tmp.filePath("dest")));

    const FileOpResult refused = FileOps::moveToFolder(tmp.filePath("real/"), tmp.filePath("real/inner"));
    QVERIFY(!refused.ok);
    QVERIFY(refused.message.contains(QStringLiteral("\"real\"")));

    const FileOpResult moved = FileOps::moveToFolder(tmp.filePath("real/"), tmp.filePath("dest"));
    QVERIFY(moved.ok);
    QCOMPARE(moved.path, tmp.filePath("dest/real"));
    QVERIFY(QFileInfo(tmp.filePath("dest/real/inner")).isDir());
}

void TstFileOps::dragMarkIsProcessSpecific()
{
    const QString mark = FileOps::dragMark(7);
    QVERIFY(mark.endsWith(QStringLiteral(":7")));
    QVERIFY(FileOps::isOwnDragMark(mark));
    QVERIFY(!FileOps::isOwnDragMark(QStringLiteral("7")));
    QVERIFY(!FileOps::isOwnDragMark(QStringLiteral("1:7")) || QCoreApplication::applicationPid() == 1);
    QVERIFY(!FileOps::isOwnDragMark(QString()));
}

void TstFileOps::dragMimeDataCarriesUrlAndMark()
{
    const QString path = QStringLiteral("/tmp/some folder/a file.txt");
    std::unique_ptr<QMimeData> data(FileOps::dragMimeData(path, 4));
    QCOMPARE(data->urls(), QList<QUrl>{QUrl::fromLocalFile(path)});
    QCOMPARE(QString::fromUtf8(data->data(QStringLiteral("application/x-draggables-box"))), FileOps::dragMark(4));
    QVERIFY(data->hasFormat(QStringLiteral("text/uri-list")));
}

void TstFileOps::ownDragDetailsOnlyWhileDragging()
{
    FileOps ops;
    QSignalSpy changed(&ops, &FileOps::draggingChanged);
    QVERIFY(!ops.dragging());
    QVERIFY(ops.ownDragUrls().isEmpty());
    QVERIFY(ops.ownDragMark().isEmpty());

    ops.beginDragForTest(QStringLiteral("/tmp/x/y.txt"), 3);
    QVERIFY(ops.dragging());
    QCOMPARE(changed.count(), 1);
    QCOMPARE(ops.ownDragUrls(), QList<QUrl>{QUrl::fromLocalFile(QStringLiteral("/tmp/x/y.txt"))});
    QCOMPARE(ops.ownDragMark(), FileOps::dragMark(3));
    QVERIFY(FileOps::isOwnDragMark(ops.ownDragMark()));

    ops.endDragForTest();
    QVERIFY(!ops.dragging());
    QCOMPARE(changed.count(), 2);
    QVERIFY(ops.ownDragUrls().isEmpty());
    QVERIFY(ops.ownDragMark().isEmpty());
}

void TstFileOps::startDragWithoutPathDoesNothing()
{
    FileOps ops;
    QSignalSpy changed(&ops, &FileOps::draggingChanged);
    ops.startDrag(QString(), 1, QVariant());
    QVERIFY(!ops.dragging());
    QCOMPARE(changed.count(), 0);
}

void TstFileOps::copyKeepsFolderPermissions()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("src/private/readonly")));
    QVERIFY(writeFile(tmp.filePath("src/private/readonly/f.txt"), "f"));
    QVERIFY(makeDir(tmp.filePath("dest")));
    QVERIFY(QFile::setPermissions(tmp.filePath("src/private/readonly"), readOnlyFolder));
    QVERIFY(QFile::setPermissions(tmp.filePath("src/private"), privateFolder));

    const FileOpResult r = FileOps::copyToFolder(tmp.filePath("src/private"), tmp.filePath("dest"));
    const QFile::Permissions outer = QFileInfo(tmp.filePath("dest/private")).permissions();
    const QFile::Permissions inner = QFileInfo(tmp.filePath("dest/private/readonly")).permissions();
    const QByteArray content = readFile(tmp.filePath("dest/private/readonly/f.txt"));
    // Writable again, or the temporary folder could not be cleared.
    QFile::setPermissions(tmp.filePath("src/private/readonly"), privateFolder);
    QFile::setPermissions(tmp.filePath("dest/private/readonly"), privateFolder);

    QVERIFY2(r.ok, qPrintable(r.message));
    QCOMPARE(outer & ownerGroupOther, privateFolder);
    QCOMPARE(inner & ownerGroupOther, readOnlyFolder);
    QCOMPARE(content, QByteArray("f"));
}

void TstFileOps::moveByCopyKeepsFolderPermissions()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("src/private")));
    QVERIFY(writeFile(tmp.filePath("src/private/f.txt"), "f"));
    QVERIFY(makeDir(tmp.filePath("dest")));
    QVERIFY(QFile::setPermissions(tmp.filePath("src/private"), privateFolder));

    const FileOpResult r = FileOps::moveByCopy(tmp.filePath("src/private"), tmp.filePath("dest/private"));
    QVERIFY2(r.ok, qPrintable(r.message));
    QCOMPARE(QFileInfo(tmp.filePath("dest/private")).permissions() & ownerGroupOther, privateFolder);
    QVERIFY(!present(tmp.filePath("src/private")));
}

void TstFileOps::failedCopyWithReadOnlyFolderLeavesNothing()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    for (const char *name : {"a", "b", "c", "d"}) {
        QVERIFY(makeDir(tmp.filePath(QStringLiteral("src/tree/") + QLatin1String(name))));
    }
    QVERIFY(makeDir(tmp.filePath("dest")));
    // The order a folder is listed in is the file system's own, so it is read
    // here: the file that cannot be copied goes in the last folder, and the
    // read only ones before it have been copied by the time it fails.
    QStringList folders;
    QDirIterator it(tmp.filePath("src/tree"), QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
    while (it.hasNext()) {
        folders << it.next();
    }
    QCOMPARE(folders.size(), 4);
    for (const QString &folder : std::as_const(folders)) {
        QVERIFY(writeFile(folder + QStringLiteral("/f.txt"), "f"));
    }
    const QString unreadable = folders.last() + QStringLiteral("/f.txt");
    QVERIFY(QFile::setPermissions(unreadable, QFile::Permissions()));
    if (QFile(unreadable).open(QIODevice::ReadOnly)) {
        QSKIP("Runs as a user that can read any file, so the copy cannot be made to fail.");
    }
    for (const QString &folder : std::as_const(folders)) {
        QVERIFY(QFile::setPermissions(folder, readOnlyFolder));
    }

    const FileOpResult r = FileOps::copyToFolder(tmp.filePath("src/tree"), tmp.filePath("dest"));
    const bool left = present(tmp.filePath("dest/tree"));
    // Writable again, or the temporary folder could not be cleared.
    for (const QString &folder : std::as_const(folders)) {
        QFile::setPermissions(folder, privateFolder);
        QFile::setPermissions(tmp.filePath("dest/tree/") + QFileInfo(folder).fileName(), privateFolder);
    }
    QVERIFY(!r.ok);
    QVERIFY(!left);
}

void TstFileOps::folderIsPrivateWhileCopying()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("src/tree")));
    QVERIFY(makeDir(tmp.filePath("dest")));
    const QByteArray pipe = QFile::encodeName(tmp.filePath("src/tree/pipe"));
    QCOMPARE(::mkfifo(pipe.constData(), 0600), 0);

    // Reading a named pipe waits for a writer, which holds the copy still
    // half way. The thread becomes that writer, looks at the folder being
    // made, and lets go. It never waits itself, so it cannot hang the test.
    const QString copy = tmp.filePath("dest/tree");
    std::atomic<bool> done = false;
    std::atomic<int> seen = -1;
    std::thread writer([&] {
        while (!done) {
            const int fd = ::open(pipe.constData(), O_WRONLY | O_NONBLOCK);
            if (fd >= 0) {
                if (seen < 0 && QFileInfo(copy).isDir()) {
                    seen = int(QFileInfo(copy).permissions() & ownerGroupOther);
                }
                ::close(fd);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    });
    FileOps::copyToFolder(tmp.filePath("src/tree"), tmp.filePath("dest"));
    done = true;
    writer.join();

    QVERIFY2(seen >= 0, "The copy was never caught half way.");
    QCOMPARE(QFile::Permissions(seen.load()), privateFolder);
}

void TstFileOps::linkToFolderAboveDestinationMoves()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("one")));
    QVERIFY(makeDir(tmp.filePath("two")));
    QVERIFY(QFile::link(tmp.path(), tmp.filePath("one/top")));

    const FileOpResult copied = FileOps::copyToFolder(tmp.filePath("one/top"), tmp.filePath("two"));
    QVERIFY2(copied.ok, qPrintable(copied.message));
    QCOMPARE(QFileInfo(copied.path).readSymLink(), tmp.path());

    const FileOpResult moved = FileOps::moveToFolder(tmp.filePath("one/top"), tmp.filePath("two"));
    QVERIFY2(moved.ok, qPrintable(moved.message));
    QCOMPARE(moved.path, tmp.filePath("two/top (2)"));
    QCOMPARE(QFileInfo(moved.path).readSymLink(), tmp.path());
    QVERIFY(!present(tmp.filePath("one/top")));
}

void TstFileOps::linkOnThePathToDestinationIsRefused()
{
    QTemporaryDir tmp;
    QVERIFY(tmp.isValid());
    QVERIFY(makeDir(tmp.filePath("real/box")));
    QVERIFY(QFile::link(tmp.filePath("real"), tmp.filePath("way")));

    for (const char *into : {"way/box", "way"}) {
        const FileOpResult r = FileOps::moveToFolder(tmp.filePath("way"), tmp.filePath(QLatin1String(into)));
        QVERIFY(!r.ok);
        QVERIFY(r.message.contains(QStringLiteral("into itself")));
        QVERIFY(present(tmp.filePath("way")));
    }
}

void TstFileOps::linkMovedAcrossFileSystemsStaysALink()
{
    QTemporaryDir here;
    QTemporaryDir there(QStringLiteral("/dev/shm/draggables-test-XXXXXX"));
    struct stat a = {};
    struct stat b = {};
    if (!here.isValid() || !there.isValid() || ::stat(QFile::encodeName(here.path()).constData(), &a) != 0
        || ::stat(QFile::encodeName(there.path()).constData(), &b) != 0 || a.st_dev == b.st_dev) {
        QSKIP("Needs /dev/shm to be a file system other than the temporary folder's.");
    }
    QVERIFY(writeFile(here.filePath("real.txt"), "kept"));
    QVERIFY(QFile::link(here.filePath("real.txt"), here.filePath("link")));

    const FileOpResult r = FileOps::moveToFolder(here.filePath("link"), there.path());
    QVERIFY2(r.ok, qPrintable(r.message));
    QVERIFY(QFileInfo(r.path).isSymLink());
    QCOMPARE(QFileInfo(r.path).readSymLink(), here.filePath("real.txt"));
    QVERIFY(!present(here.filePath("link")));
    QCOMPARE(readFile(here.filePath("real.txt")), QByteArray("kept"));
}

QTEST_GUILESS_MAIN(TstFileOps)
#include "tst_fileops.moc"
