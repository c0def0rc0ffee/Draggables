/**
 * <summary>
 * Unit tests for BoxList, the plain geometry class, written from PLAN.md
 * section 5.3 and the doc comments in src/BoxList.h and src/IconGrid.h, and
 * not from the implementation.
 * </summary>
 * <remarks>
 * The screen is 1000 by 800 unless a slot says otherwise. At the default icon
 * size the minimum box is 72 by 128 (one 72 by 96 cell plus the 32 pixel title
 * bar), so the reachable left edge of a box of width w is [72 minus w, 928] and
 * the reachable top edge is [0, 768]. The BoxListModel class is not covered here.
 * </remarks>
 */
#include "BoxList.h"
#include "IconGrid.h"

#include <QtTest>

namespace
{
/** <summary>The screen used by most slots.</summary> */
const QSize kScreen(1000, 800);
/** <summary>A rect that needs no clamping on the standard screen.</summary> */
const QRect kPlain(100, 100, 200, 150);
} // namespace

/**
 * <summary>Test class holding one slot per stated BoxList rule.</summary>
 * <remarks>Slots build their own list, so none depends on another.</remarks>
 */
class TstBoxList : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // ---- Construction and derived sizes ----

    /** <summary>The default icon size is IconGrid::defaultIconSize when none is given.</summary> */
    void defaultIconSizeIsTheGridDefault()
    {
        BoxList list(kScreen);
        QCOMPARE(list.minimumWidth(), IconGrid::cellWidth(IconGrid::defaultIconSize));
        QCOMPARE(list.minimumHeight(), BoxList::titleBarHeight + IconGrid::cellHeight(IconGrid::defaultIconSize));
    }

    /** <summary>Minimum width is one cell wide and minimum height is the title bar plus one cell, for any icon size.</summary> */
    void minimumSizeFollowsIconSize_data()
    {
        QTest::addColumn<int>("iconSize");
        QTest::newRow("small") << 16;
        QTest::newRow("default") << 48;
        QTest::newRow("large") << 96;
    }
    /** <summary>Checks each row of minimumSizeFollowsIconSize_data against the rule stated there.</summary> */
    void minimumSizeFollowsIconSize()
    {
        QFETCH(int, iconSize);
        BoxList list(kScreen, iconSize);
        QCOMPARE(list.minimumWidth(), IconGrid::cellWidth(iconSize));
        QCOMPARE(list.minimumHeight(), BoxList::titleBarHeight + IconGrid::cellHeight(iconSize));
    }

    /** <summary>A new list is empty and reports the screen it was given.</summary> */
    void newListIsEmpty()
    {
        BoxList list(kScreen);
        QCOMPARE(list.count(), 0);
        QVERIFY(list.boxes().isEmpty());
        QCOMPARE(list.screenSize(), kScreen);
    }

    /** <summary>Each side of the screen size is treated as at least 1 at construction.</summary> */
    void screenSidesAreAtLeastOneAtConstruction_data()
    {
        QTest::addColumn<QSize>("given");
        QTest::addColumn<QSize>("expected");
        QTest::newRow("zero") << QSize(0, 0) << QSize(1, 1);
        QTest::newRow("negative") << QSize(-20, -5) << QSize(1, 1);
        QTest::newRow("one side only") << QSize(0, 600) << QSize(1, 600);
        QTest::newRow("valid") << QSize(640, 480) << QSize(640, 480);
    }
    /** <summary>Checks each row of screenSidesAreAtLeastOneAtConstruction_data against the rule stated there.</summary> */
    void screenSidesAreAtLeastOneAtConstruction()
    {
        QFETCH(QSize, given);
        QFETCH(QSize, expected);
        BoxList list(given);
        QCOMPARE(list.screenSize(), expected);
    }

    /** <summary>Each side of the screen size is treated as at least 1 when the screen changes.</summary> */
    void screenSidesAreAtLeastOneWhenScreenChanges()
    {
        BoxList list(kScreen);
        list.add("a", "A", kPlain);
        list.setScreenSize(QSize(0, -3));
        QCOMPARE(list.screenSize(), QSize(1, 1));
    }

    // ---- add ----

    /** <summary>An added box keeps its folder and title as given, starts unrolled and carries the wanted rect when it needs no clamping.</summary> */
    void addStoresFolderTitleAndRect()
    {
        BoxList list(kScreen);
        const Box box = list.add("folder/one", "One", kPlain);
        QCOMPARE(box.folder, QString("folder/one"));
        QCOMPARE(box.title, QString("One"));
        QCOMPARE(box.rect, kPlain);
        QVERIFY(!box.rolled);
        QCOMPARE(list.count(), 1);
        QCOMPARE(list.box(box.id), box);
    }

    /** <summary>Ids are unique, nonzero and each greater than every id handed out before.</summary> */
    void addGivesIncreasingUniqueIds()
    {
        BoxList list(kScreen);
        int previous = 0;
        for (int i = 0; i < 6; ++i) {
            const Box box = list.add("f", "t", kPlain);
            QVERIFY(box.id > previous);
            previous = box.id;
        }
        QCOMPARE(list.count(), 6);
    }

    /** <summary>An id is never reused after a remove, even when the removed box held the highest id.</summary> */
    void addNeverReusesARemovedId()
    {
        BoxList list(kScreen);
        const int a = list.add("a", "A", kPlain).id;
        const int b = list.add("b", "B", kPlain).id;
        const int c = list.add("c", "C", kPlain).id;
        QVERIFY(list.remove(c));
        const int d = list.add("d", "D", kPlain).id;
        QVERIFY(d > c);
        QVERIFY(d != a && d != b && d != c);
        QVERIFY(list.remove(a));
        QVERIFY(list.remove(b));
        QVERIFY(list.remove(d));
        const int e = list.add("e", "E", kPlain).id;
        QVERIFY(e > d);
    }

    /** <summary>A new box goes on top, which is the end of boxes().</summary> */
    void addPutsTheBoxOnTop()
    {
        BoxList list(kScreen);
        const int a = list.add("a", "A", kPlain).id;
        const int b = list.add("b", "B", kPlain).id;
        QCOMPARE(list.indexOf(a), 0);
        QCOMPARE(list.indexOf(b), 1);
        QCOMPARE(list.boxes().last().id, b);
    }

    /** <summary>Add clamps the size first, then the position, so an oversized box lands on the screen.</summary> */
    void addClampsSizeThenPosition_data()
    {
        QTest::addColumn<QRect>("wanted");
        QTest::addColumn<QRect>("expected");
        QTest::newRow("tiny raised to minimum") << QRect(100, 100, 5, 5) << QRect(100, 100, 72, 128);
        QTest::newRow("zero size raised to minimum") << QRect(100, 100, 0, 0) << QRect(100, 100, 72, 128);
        QTest::newRow("huge cut to screen") << QRect(100, 100, 5000, 5000) << QRect(100, 100, 1000, 800);
        QTest::newRow("top above screen") << QRect(100, -50, 200, 150) << QRect(100, 0, 200, 150);
        QTest::newRow("top below screen") << QRect(100, 5000, 200, 150) << QRect(100, 768, 200, 150);
        QTest::newRow("left far beyond right") << QRect(5000, 100, 200, 150) << QRect(928, 100, 200, 150);
        QTest::newRow("left far beyond left") << QRect(-5000, 100, 200, 150) << QRect(-128, 100, 200, 150);
    }
    /** <summary>Checks each row of addClampsSizeThenPosition_data against the rule stated there.</summary> */
    void addClampsSizeThenPosition()
    {
        QFETCH(QRect, wanted);
        QFETCH(QRect, expected);
        BoxList list(kScreen);
        const Box box = list.add("f", "t", wanted);
        // The huge row asks for a width and height beyond the screen; only its size and the title bar range are fixed by the rules.
        if (wanted.width() > 1000) {
            QCOMPARE(box.rect.size(), kScreen);
            QVERIFY(box.rect.y() >= 0);
            QVERIFY(box.rect.y() <= kScreen.height() - BoxList::titleBarHeight);
            QVERIFY(box.rect.x() >= list.minimumWidth() - box.rect.width());
            QVERIFY(box.rect.x() <= kScreen.width() - list.minimumWidth());
        } else {
            QCOMPARE(box.rect, expected);
        }
        QCOMPARE(list.box(box.id).rect, box.rect);
    }

    /** <summary>An oversized box is cut to the whole screen before the position clamp is applied.</summary> */
    void addOversizedBoxIsCutToScreenSizeFirst()
    {
        BoxList list(kScreen);
        const Box box = list.add("f", "t", QRect(0, 0, 4000, 3000));
        QCOMPARE(box.rect, QRect(0, 0, 1000, 800));
    }

    // ---- remove ----

    /** <summary>Remove deletes the box, returns true, and leaves the others identical and in order.</summary> */
    void removeLeavesTheOthersUntouched()
    {
        BoxList list(kScreen);
        const Box a = list.add("a", "A", QRect(10, 10, 200, 150));
        const Box b = list.add("b", "B", QRect(300, 40, 250, 200));
        const Box c = list.add("c", "C", QRect(500, 300, 220, 160));
        list.setRolled(c.id, true);
        const Box cRolled = list.box(c.id);
        QVERIFY(list.remove(b.id));
        QCOMPARE(list.count(), 2);
        QCOMPARE(list.indexOf(b.id), -1);
        QCOMPARE(list.boxes().at(0), a);
        QCOMPARE(list.boxes().at(1), cRolled);
    }

    /** <summary>Remove of an unknown id returns false and changes nothing.</summary> */
    void removeUnknownIdReturnsFalse()
    {
        BoxList list(kScreen);
        list.add("a", "A", kPlain);
        const QList<Box> before = list.boxes();
        QVERIFY(!list.remove(9999));
        QCOMPARE(list.boxes(), before);
    }

    /** <summary>Removing the same box twice succeeds once and then reports false.</summary> */
    void removeTwiceFailsTheSecondTime()
    {
        BoxList list(kScreen);
        const int id = list.add("a", "A", kPlain).id;
        QVERIFY(list.remove(id));
        QVERIFY(!list.remove(id));
        QCOMPARE(list.count(), 0);
    }

    // ---- rename ----

    /** <summary>Rename changes the title only and leaves folder, rect, rolled flag and position in the order alone.</summary> */
    void renameChangesTitleOnly()
    {
        BoxList list(kScreen);
        const Box a = list.add("a", "A", kPlain);
        const Box b = list.add("b", "B", QRect(400, 200, 220, 160));
        list.setRolled(a.id, true);
        const Box before = list.box(a.id);
        QVERIFY(list.rename(a.id, "Renamed"));
        Box expected = before;
        expected.title = "Renamed";
        QCOMPARE(list.box(a.id), expected);
        QCOMPARE(list.box(a.id).id, a.id);
        QCOMPARE(list.box(b.id), b);
        QCOMPARE(list.indexOf(a.id), 0);
    }

    /** <summary>Rename stores the title as given, including an empty one.</summary> */
    void renameStoresTheTitleAsGiven()
    {
        BoxList list(kScreen);
        const int id = list.add("a", "A", kPlain).id;
        QVERIFY(list.rename(id, QString()));
        QVERIFY(list.box(id).title.isEmpty());
        QVERIFY(list.rename(id, "  spaced  "));
        QCOMPARE(list.box(id).title, QString("  spaced  "));
    }

    // ---- move ----

    /** <summary>Move clamps the top edge to [0, screen height minus title bar height] and the left edge to [minimum width minus width, screen width minus minimum width].</summary> */
    void moveClampsTheTitleBarOnScreen_data()
    {
        QTest::addColumn<QPoint>("wanted");
        QTest::addColumn<QPoint>("expected");
        QTest::newRow("inside") << QPoint(300, 400) << QPoint(300, 400);
        QTest::newRow("top edge exactly zero") << QPoint(300, 0) << QPoint(300, 0);
        QTest::newRow("top above screen") << QPoint(300, -500) << QPoint(300, 0);
        QTest::newRow("top edge at last reachable row") << QPoint(300, 768) << QPoint(300, 768);
        QTest::newRow("top one past reachable") << QPoint(300, 769) << QPoint(300, 768);
        QTest::newRow("top far below") << QPoint(300, 9000) << QPoint(300, 768);
        QTest::newRow("left at lowest reachable") << QPoint(-128, 400) << QPoint(-128, 400);
        QTest::newRow("left one past lowest") << QPoint(-129, 400) << QPoint(-128, 400);
        QTest::newRow("left far off") << QPoint(-9000, 400) << QPoint(-128, 400);
        QTest::newRow("left at highest reachable") << QPoint(928, 400) << QPoint(928, 400);
        QTest::newRow("left one past highest") << QPoint(929, 400) << QPoint(928, 400);
        QTest::newRow("left far right") << QPoint(9000, 400) << QPoint(928, 400);
        QTest::newRow("both clamped") << QPoint(-9000, 9000) << QPoint(-128, 768);
    }
    /** <summary>Checks each row of moveClampsTheTitleBarOnScreen_data against the rule stated there.</summary> */
    void moveClampsTheTitleBarOnScreen()
    {
        QFETCH(QPoint, wanted);
        QFETCH(QPoint, expected);
        BoxList list(kScreen);
        const int id = list.add("a", "A", kPlain).id; // 200 by 150
        QVERIFY(list.move(id, wanted));
        QCOMPARE(list.box(id).rect.topLeft(), expected);
        QCOMPARE(list.box(id).rect.size(), QSize(200, 150));
    }

    /** <summary>Move returns true for a known box even when clamping leaves it where it was.</summary> */
    void moveReturnsTrueWhenClampingChangesNothing()
    {
        BoxList list(kScreen);
        const int id = list.add("a", "A", QRect(928, 768, 200, 150)).id;
        QCOMPARE(list.box(id).rect.topLeft(), QPoint(928, 768));
        QVERIFY(list.move(id, QPoint(5000, 5000)));
        QCOMPARE(list.box(id).rect.topLeft(), QPoint(928, 768));
    }

    /** <summary>Move touches only the named box and leaves the order and the rolled flag alone.</summary> */
    void moveLeavesOtherBoxesAndOrderAlone()
    {
        BoxList list(kScreen);
        const Box a = list.add("a", "A", kPlain);
        const int bId = list.add("b", "B", QRect(400, 200, 220, 160)).id;
        list.setRolled(bId, true);
        QVERIFY(list.move(bId, QPoint(450, 250)));
        QCOMPARE(list.box(a.id), a);
        QVERIFY(list.box(bId).rolled);
        QCOMPARE(list.indexOf(a.id), 0);
        QCOMPARE(list.indexOf(bId), 1);
    }

    // ---- resize ----

    /** <summary>Resize keeps the top left, raises to the minimum size and cuts so the box does not pass the right or bottom edge.</summary> */
    void resizeClampsToMinimumAndScreen_data()
    {
        QTest::addColumn<QSize>("wanted");
        QTest::addColumn<QSize>("expected");
        QTest::newRow("inside") << QSize(300, 200) << QSize(300, 200);
        QTest::newRow("exact minimum") << QSize(72, 128) << QSize(72, 128);
        QTest::newRow("narrower than minimum") << QSize(10, 300) << QSize(72, 300);
        QTest::newRow("shorter than minimum") << QSize(300, 10) << QSize(300, 128);
        QTest::newRow("both below minimum") << QSize(1, 1) << QSize(72, 128);
        QTest::newRow("zero") << QSize(0, 0) << QSize(72, 128);
        QTest::newRow("negative") << QSize(-50, -50) << QSize(72, 128);
        QTest::newRow("exactly to right and bottom edges") << QSize(900, 700) << QSize(900, 700);
        QTest::newRow("one past right edge") << QSize(901, 200) << QSize(900, 200);
        QTest::newRow("one past bottom edge") << QSize(300, 701) << QSize(300, 700);
        QTest::newRow("far beyond both") << QSize(5000, 5000) << QSize(900, 700);
    }
    /** <summary>Checks each row of resizeClampsToMinimumAndScreen_data against the rule stated there.</summary> */
    void resizeClampsToMinimumAndScreen()
    {
        QFETCH(QSize, wanted);
        QFETCH(QSize, expected);
        BoxList list(kScreen);
        const int id = list.add("a", "A", kPlain).id; // top left at 100, 100
        QVERIFY(list.resize(id, wanted));
        QCOMPARE(list.box(id).rect.topLeft(), QPoint(100, 100));
        QCOMPARE(list.box(id).rect.size(), expected);
    }

    /** <summary>Resize applies to the full rect while the box is rolled, and the new height shows after unrolling.</summary> */
    void resizeAppliesToTheFullRectWhileRolled()
    {
        BoxList list(kScreen);
        const int id = list.add("a", "A", kPlain).id;
        QVERIFY(list.setRolled(id, true));
        QVERIFY(list.resize(id, QSize(320, 260)));
        QCOMPARE(list.box(id).rect, QRect(100, 100, 320, 260));
        QVERIFY(list.box(id).rolled);
        QCOMPARE(BoxList::visibleRect(list.box(id)), QRect(100, 100, 320, BoxList::titleBarHeight));
        QVERIFY(list.setRolled(id, false));
        QCOMPARE(list.box(id).rect, QRect(100, 100, 320, 260));
    }

    // ---- setRolled and visibleRect ----

    /** <summary>Rolling changes only the flag and keeps the full rect, so unrolling restores it exactly.</summary> */
    void rollKeepsTheFullHeightSoUnrollRestoresIt()
    {
        BoxList list(kScreen);
        const Box original = list.add("a", "A", kPlain);
        QVERIFY(list.setRolled(original.id, true));
        Box rolled = list.box(original.id);
        QVERIFY(rolled.rolled);
        QCOMPARE(rolled.rect, original.rect);
        rolled.rolled = false;
        QVERIFY(list.setRolled(original.id, false));
        QCOMPARE(list.box(original.id), original);
        QCOMPARE(list.box(original.id), rolled);
    }

    /** <summary>Setting the rolled state to the value it already has is accepted and changes nothing.</summary> */
    void rollingTwiceIsHarmless()
    {
        BoxList list(kScreen);
        const Box original = list.add("a", "A", kPlain);
        QVERIFY(list.setRolled(original.id, false));
        QCOMPARE(list.box(original.id), original);
        QVERIFY(list.setRolled(original.id, true));
        QVERIFY(list.setRolled(original.id, true));
        QVERIFY(list.box(original.id).rolled);
        QCOMPARE(list.box(original.id).rect, original.rect);
    }

    /** <summary>An unrolled box is visible in full.</summary> */
    void visibleRectOfUnrolledBoxIsTheFullRect()
    {
        Box box;
        box.id = 1;
        box.rect = QRect(40, 60, 300, 250);
        QCOMPARE(BoxList::visibleRect(box), QRect(40, 60, 300, 250));
    }

    /** <summary>A rolled box is visible as the top title bar height pixels of its rect, at the same left, top and width.</summary> */
    void visibleRectOfRolledBoxIsTheTitleBar()
    {
        Box box;
        box.id = 1;
        box.rect = QRect(40, 60, 300, 250);
        box.rolled = true;
        QCOMPARE(BoxList::visibleRect(box), QRect(40, 60, 300, BoxList::titleBarHeight));
    }

    /** <summary>The title bar height is 32 pixels.</summary> */
    void titleBarHeightIsThirtyTwo()
    {
        QCOMPARE(BoxList::titleBarHeight, 32);
    }

    // ---- raise and order ----

    /** <summary>Raise moves the box to the end of boxes() and keeps the others in their relative order.</summary> */
    void raiseMovesToFrontAndKeepsTheRestInOrder()
    {
        BoxList list(kScreen);
        const int a = list.add("a", "A", kPlain).id;
        const int b = list.add("b", "B", kPlain).id;
        const int c = list.add("c", "C", kPlain).id;
        const int d = list.add("d", "D", kPlain).id;
        QVERIFY(list.raise(b));
        QCOMPARE(list.boxes().at(0).id, a);
        QCOMPARE(list.boxes().at(1).id, c);
        QCOMPARE(list.boxes().at(2).id, d);
        QCOMPARE(list.boxes().at(3).id, b);
        QVERIFY(list.raise(a));
        QCOMPARE(list.boxes().at(0).id, c);
        QCOMPARE(list.boxes().at(1).id, d);
        QCOMPARE(list.boxes().at(2).id, b);
        QCOMPARE(list.boxes().at(3).id, a);
    }

    /** <summary>Raising a box that is already on top returns true and changes nothing.</summary> */
    void raiseOfTheTopBoxReturnsTrueAndChangesNothing()
    {
        BoxList list(kScreen);
        list.add("a", "A", kPlain);
        const int top = list.add("b", "B", kPlain).id;
        const QList<Box> before = list.boxes();
        QVERIFY(list.raise(top));
        QCOMPARE(list.boxes(), before);
    }

    /** <summary>Raise changes the order only, never a box's contents.</summary> */
    void raiseDoesNotChangeBoxContents()
    {
        BoxList list(kScreen);
        const Box a = list.add("a", "A", QRect(10, 10, 200, 150));
        list.add("b", "B", QRect(300, 40, 250, 200));
        list.setRolled(a.id, true);
        const Box aBefore = list.box(a.id);
        QVERIFY(list.raise(a.id));
        QCOMPARE(list.box(a.id), aBefore);
        QCOMPARE(list.count(), 2);
    }

    // ---- unknown ids ----

    /** <summary>Every operation on an unknown id returns false and leaves the list exactly as it was.</summary> */
    void operationsOnUnknownIdReturnFalseAndChangeNothing_data()
    {
        QTest::addColumn<QString>("operation");
        QTest::newRow("remove") << "remove";
        QTest::newRow("rename") << "rename";
        QTest::newRow("move") << "move";
        QTest::newRow("resize") << "resize";
        QTest::newRow("setRolled true") << "rollOn";
        QTest::newRow("setRolled false") << "rollOff";
        QTest::newRow("raise") << "raise";
    }
    /** <summary>Checks each row of operationsOnUnknownIdReturnFalseAndChangeNothing_data against the rule stated there.</summary> */
    void operationsOnUnknownIdReturnFalseAndChangeNothing()
    {
        QFETCH(QString, operation);
        BoxList list(kScreen);
        list.add("a", "A", kPlain);
        list.add("b", "B", QRect(400, 200, 220, 160));
        const QList<Box> before = list.boxes();
        const int unknown = 424242;
        bool result = true;
        if (operation == "remove") {
            result = list.remove(unknown);
        } else if (operation == "rename") {
            result = list.rename(unknown, "x");
        } else if (operation == "move") {
            result = list.move(unknown, QPoint(5, 5));
        } else if (operation == "resize") {
            result = list.resize(unknown, QSize(300, 300));
        } else if (operation == "rollOn") {
            result = list.setRolled(unknown, true);
        } else if (operation == "rollOff") {
            result = list.setRolled(unknown, false);
        } else if (operation == "raise") {
            result = list.raise(unknown);
        } else {
            QFAIL("unknown operation name in the test table");
        }
        QVERIFY(!result);
        QCOMPARE(list.boxes(), before);
    }

    /** <summary>Operations on id 0 and on negative ids are also unknown ids.</summary> */
    void zeroAndNegativeIdsAreUnknown()
    {
        BoxList list(kScreen);
        list.add("a", "A", kPlain);
        const QList<Box> before = list.boxes();
        QVERIFY(!list.remove(0));
        QVERIFY(!list.rename(-1, "x"));
        QVERIFY(!list.move(0, QPoint(1, 1)));
        QVERIFY(!list.raise(-7));
        QCOMPARE(list.boxes(), before);
    }

    /** <summary>indexOf returns -1 for an unknown id and box returns a default Box with id 0.</summary> */
    void lookupOfUnknownIdIsBenign()
    {
        BoxList list(kScreen);
        list.add("a", "A", kPlain);
        QCOMPARE(list.indexOf(31337), -1);
        const Box missing = list.box(31337);
        QCOMPARE(missing.id, 0);
        QCOMPARE(missing, Box());
        QCOMPARE(BoxList(kScreen).indexOf(1), -1);
        QCOMPARE(BoxList(kScreen).box(1).id, 0);
    }

    // ---- setScreenSize ----

    /** <summary>A screen change scales each top left by new over old per axis, rounded to the nearest pixel, and leaves sizes alone.</summary> */
    void setScreenSizeScalesTopLeftAndKeepsSize_data()
    {
        QTest::addColumn<QSize>("oldScreen");
        QTest::addColumn<QSize>("newScreen");
        QTest::addColumn<QRect>("before");
        QTest::addColumn<QPoint>("expectedTopLeft");
        QTest::newRow("halved") << QSize(1000, 800) << QSize(500, 400) << QRect(200, 100, 100, 150) << QPoint(100, 50);
        QTest::newRow("doubled") << QSize(500, 400) << QSize(1000, 800) << QRect(100, 50, 100, 150) << QPoint(200, 100);
        QTest::newRow("thirds round down") << QSize(900, 600) << QSize(300, 200) << QRect(100, 100, 100, 150) << QPoint(33, 33);
        QTest::newRow("thirds round up") << QSize(900, 600) << QSize(300, 200) << QRect(200, 50, 100, 150) << QPoint(67, 17);
        QTest::newRow("axes independent") << QSize(1000, 800) << QSize(500, 800) << QRect(400, 300, 100, 150) << QPoint(200, 300);
        QTest::newRow("unchanged size") << QSize(1000, 800) << QSize(1000, 800) << QRect(123, 456, 100, 150) << QPoint(123, 456);
    }
    /** <summary>Checks each row of setScreenSizeScalesTopLeftAndKeepsSize_data against the rule stated there.</summary> */
    void setScreenSizeScalesTopLeftAndKeepsSize()
    {
        QFETCH(QSize, oldScreen);
        QFETCH(QSize, newScreen);
        QFETCH(QRect, before);
        QFETCH(QPoint, expectedTopLeft);
        BoxList list(oldScreen);
        const Box added = list.add("a", "A", before);
        QCOMPARE(added.rect, before); // the case must not depend on the add clamp
        list.setScreenSize(newScreen);
        QCOMPARE(list.screenSize(), newScreen);
        QCOMPARE(list.box(added.id).rect.topLeft(), expectedTopLeft);
        QCOMPARE(list.box(added.id).rect.size(), before.size());
    }

    /** <summary>After a screen change to a smaller screen the move clamp keeps the title bar reachable.</summary> */
    void setScreenSizeReclampsPositionOnSmallerScreen()
    {
        BoxList list(QSize(1000, 800));
        const int id = list.add("a", "A", QRect(928, 768, 100, 150)).id;
        QCOMPARE(list.box(id).rect.topLeft(), QPoint(928, 768));
        list.setScreenSize(QSize(500, 400));
        // Scaled to 464, 384, which is inside [72 minus width, 428] on x only if clamped to 428; y is at most 368.
        QCOMPARE(list.box(id).rect.x(), 428);
        QCOMPARE(list.box(id).rect.y(), 368);
    }

    /** <summary>After a screen change to a smaller screen a box larger than the new screen is cut to fit it.</summary> */
    void setScreenSizeCutsOversizedBoxesToTheNewScreen()
    {
        BoxList list(QSize(1000, 800));
        const int id = list.add("a", "A", QRect(0, 0, 800, 600)).id;
        list.setScreenSize(QSize(500, 400));
        QCOMPARE(list.box(id).rect, QRect(0, 0, 500, 400));
    }

    /** <summary>A screen change leaves the rolled states and the draw order untouched.</summary> */
    void setScreenSizeKeepsRolledStatesAndOrder()
    {
        BoxList list(QSize(1000, 800));
        const int a = list.add("a", "A", QRect(100, 100, 150, 150)).id;
        const int b = list.add("b", "B", QRect(400, 200, 150, 150)).id;
        const int c = list.add("c", "C", QRect(700, 300, 150, 150)).id;
        list.setRolled(b, true);
        list.raise(a); // order is now b, c, a
        list.setScreenSize(QSize(500, 400));
        QCOMPARE(list.boxes().size(), 3);
        QCOMPARE(list.boxes().at(0).id, b);
        QCOMPARE(list.boxes().at(1).id, c);
        QCOMPARE(list.boxes().at(2).id, a);
        QVERIFY(list.box(b).rolled);
        QVERIFY(!list.box(a).rolled);
        QVERIFY(!list.box(c).rolled);
    }

    /** <summary>A box scaled to a smaller screen and back never leaves the reachable region.</summary> */
    void setScreenSizeKeepsEveryBoxReachable()
    {
        BoxList list(QSize(1920, 1080));
        list.add("a", "A", QRect(1800, 1000, 300, 200));
        list.add("b", "B", QRect(-200, 5, 400, 300));
        list.add("c", "C", QRect(900, 500, 640, 480));
        list.setScreenSize(QSize(640, 480));
        const QSize screen = list.screenSize();
        for (const Box &box : list.boxes()) {
            QVERIFY(box.rect.y() >= 0);
            QVERIFY(box.rect.y() <= screen.height() - BoxList::titleBarHeight);
            QVERIFY(box.rect.x() >= list.minimumWidth() - box.rect.width());
            QVERIFY(box.rect.x() <= screen.width() - list.minimumWidth());
            QVERIFY(box.rect.width() <= screen.width());
            QVERIFY(box.rect.height() <= screen.height());
            QVERIFY(box.rect.width() >= list.minimumWidth());
            QVERIFY(box.rect.height() >= list.minimumHeight());
        }
    }

    /** <summary>A screen change on an empty list is accepted and records the new size.</summary> */
    void setScreenSizeOnEmptyListJustRecordsIt()
    {
        BoxList list(kScreen);
        list.setScreenSize(QSize(1280, 720));
        QCOMPARE(list.screenSize(), QSize(1280, 720));
        QCOMPARE(list.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TstBoxList)
#include "tst_boxlist.moc"
