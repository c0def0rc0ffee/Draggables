/**
 * <summary>
 * Tests for the phase 7 geometry rules of BoxList: the title bar at the top or
 * the bottom of a box, setRect, setTitleAtBottom, titleBarRect, visibleRect
 * and replaceAll.
 * </summary>
 * <remarks>
 * Written from the specification (PLAN.md sections 5.3 and 11.3 and the doc
 * comments in BoxList.h) alone. Every case uses a 1000 by 800 screen and the
 * default icon size, so the minimum box is 72 by 128 and the title bar is 32
 * pixels high. Boxes are 200 wide and 300 high unless a case says otherwise,
 * which gives these position limits: left edge within [-128, 928]; top edge
 * within [0, 768] with the title at the top and within [-268, 500] with the
 * title at the bottom.
 * </remarks>
 */

#include "BoxList.h"

#include <QPoint>
#include <QRect>
#include <QSize>
#include <QtTest>

namespace {

/** <summary>Screen width used by every test.</summary> */
constexpr int kScreenWidth = 1000;
/** <summary>Screen height used by every test.</summary> */
constexpr int kScreenHeight = 800;
/** <summary>Smallest box width the specification gives for the default icon size.</summary> */
constexpr int kMinWidth = 72;
/** <summary>Smallest box height the specification gives for the default icon size.</summary> */
constexpr int kMinHeight = 128;
/** <summary>Title bar height the specification gives.</summary> */
constexpr int kBar = 32;
/** <summary>Width of the standard test box.</summary> */
constexpr int kBoxWidth = 200;
/** <summary>Height of the standard test box.</summary> */
constexpr int kBoxHeight = 300;

/**
 * <summary>Makes the list every test starts from.</summary>
 * <returns>An empty BoxList for a 1000 by 800 screen at the default icon size.</returns>
 */
BoxList makeList()
{
    return BoxList(QSize(kScreenWidth, kScreenHeight));
}

/**
 * <summary>Adds the standard 200 by 300 box at the given place.</summary>
 * <param name="list">The list to add to.</param>
 * <param name="x">Wanted left edge.</param>
 * <param name="y">Wanted top edge.</param>
 * <returns>The id of the new box.</returns>
 */
int addStandard(BoxList &list, int x, int y)
{
    return list.add(QStringLiteral("/placeholder/folder"), QStringLiteral("Title"),
                    QRect(x, y, kBoxWidth, kBoxHeight)).id;
}

} // namespace

/**
 * <summary>Qt Test class for the title position and rectangle rules of BoxList.</summary>
 * <remarks>One slot per stated requirement; slots that share a shape are data driven.</remarks>
 */
class TstBoxGeometry : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>A new box has its title at the top.</summary> */
    void newBoxHasTitleAtTop();

    /** <summary>setTitleAtBottom on an unknown id returns false.</summary> */
    void setTitleAtBottomUnknownIdReturnsFalse();

    /** <summary>setTitleAtBottom true sets the flag and false puts it back.</summary> */
    void setTitleAtBottomSetsAndClearsFlag();

    /** <summary>setRect on an unknown id returns false.</summary> */
    void setRectUnknownIdReturnsFalse();

    /** <summary>Unknown ids on setRect and setTitleAtBottom change nothing.</summary> */
    void unknownIdsChangeNothing();

    /** <summary>titleBarRect is the top or bottom 32 pixel strip of rect, by the flag.</summary> */
    void titleBarRectFollowsTitlePosition();
    /** <summary>Data for titleBarRectFollowsTitlePosition.</summary> */
    void titleBarRectFollowsTitlePosition_data();

    /** <summary>visibleRect is the full rect unrolled and the title bar strip rolled, in both positions.</summary> */
    void visibleRectFollowsRolledAndPosition();
    /** <summary>Data for visibleRectFollowsRolledAndPosition.</summary> */
    void visibleRectFollowsRolledAndPosition_data();

    /** <summary>With the title at the bottom, move keeps the bottom edge within [32, 800], so y within [-268, 500].</summary> */
    void moveClampsVerticallyWithTitleAtBottom();
    /** <summary>Data for moveClampsVerticallyWithTitleAtBottom.</summary> */
    void moveClampsVerticallyWithTitleAtBottom_data();

    /** <summary>The left edge rule is unchanged with the title at the bottom: x within [-128, 928].</summary> */
    void moveClampsHorizontallyWithTitleAtBottom();
    /** <summary>Data for moveClampsHorizontallyWithTitleAtBottom.</summary> */
    void moveClampsHorizontallyWithTitleAtBottom_data();

    /** <summary>With the title at the top, move still keeps y within [0, 768].</summary> */
    void moveClampsVerticallyWithTitleAtTop();
    /** <summary>Data for moveClampsVerticallyWithTitleAtTop.</summary> */
    void moveClampsVerticallyWithTitleAtTop_data();

    /** <summary>Moving the title to the bottom reapplies the clamp, which leaves a box at y 0 where it is: its bottom bar is already on screen.</summary> */
    void setTitleAtBottomLeavesTopEdgeBoxInPlace();
    /** <summary>A box overhanging the bottom edge is moved up by the flip so its new bottom bar is on screen.</summary> */
    void setTitleAtBottomMovesOverhangingBoxUp();
    /** <summary>A screen shrink caps a bottom title box at the new screen height, rather than leaving it overhanging the top at its old size.</summary> */
    void screenShrinkCapsBottomTitleBoxHeight();

    /** <summary>A box already well inside the screen does not move when its title goes to the bottom.</summary> */
    void setTitleAtBottomLeavesInsideBoxAlone();

    /** <summary>Moving the title back to the top reclamps y into [0, 768].</summary> */
    void setTitleAtTopReclampsPosition();
    /** <summary>Data for setTitleAtTopReclampsPosition.</summary> */
    void setTitleAtTopReclampsPosition_data();

    /** <summary>Moving the title changes only the position clamp, never the size or x.</summary> */
    void setTitleAtBottomKeepsSizeAndX();

    /** <summary>setRect raises, caps and clamps by the title rule, and cuts nothing at the far edges.</summary> */
    void setRectClampsSizeThenPosition();
    /** <summary>Data for setRectClampsSizeThenPosition.</summary> */
    void setRectClampsSizeThenPosition_data();

    /** <summary>setRect works while rolled, changes the full rect and leaves the rolled flag.</summary> */
    void setRectWhileRolledChangesFullRect();

    /** <summary>replaceAll copies titleAtBottom and rolled and reclamps for the title position.</summary> */
    void replaceAllCopiesFlagsAndReclamps();

    /** <summary>replaceAll leaves a title at the top box at y 0 and copies an unrolled flag.</summary> */
    void replaceAllKeepsTopTitleBoxAtZero();
};

void TstBoxGeometry::newBoxHasTitleAtTop()
{
    BoxList list = makeList();
    const Box added = list.add(QStringLiteral("/placeholder/folder"), QStringLiteral("Title"),
                               QRect(100, 100, kBoxWidth, kBoxHeight));
    QVERIFY(!added.titleAtBottom);
    QVERIFY(!list.box(added.id).titleAtBottom);
}

void TstBoxGeometry::setTitleAtBottomUnknownIdReturnsFalse()
{
    BoxList list = makeList();
    QVERIFY(!list.setTitleAtBottom(42, true));
    addStandard(list, 100, 100);
    QVERIFY(!list.setTitleAtBottom(9999, false));
}

void TstBoxGeometry::setTitleAtBottomSetsAndClearsFlag()
{
    BoxList list = makeList();
    const int id = addStandard(list, 100, 100);
    QVERIFY(list.setTitleAtBottom(id, true));
    QVERIFY(list.box(id).titleAtBottom);
    QVERIFY(list.setTitleAtBottom(id, false));
    QVERIFY(!list.box(id).titleAtBottom);
}

void TstBoxGeometry::setRectUnknownIdReturnsFalse()
{
    BoxList list = makeList();
    QVERIFY(!list.setRect(42, QRect(0, 0, 200, 300)));
    addStandard(list, 100, 100);
    QVERIFY(!list.setRect(9999, QRect(0, 0, 200, 300)));
}

void TstBoxGeometry::unknownIdsChangeNothing()
{
    BoxList list = makeList();
    addStandard(list, 100, 100);
    const int second = addStandard(list, 400, 200);
    list.setTitleAtBottom(second, true);
    const QList<Box> before = list.boxes();

    QVERIFY(!list.setRect(9999, QRect(5, 5, 500, 500)));
    QVERIFY(!list.setTitleAtBottom(9999, true));
    QVERIFY(!list.setTitleAtBottom(9999, false));

    QCOMPARE(list.count(), 2);
    QCOMPARE(list.boxes(), before);
}

void TstBoxGeometry::titleBarRectFollowsTitlePosition_data()
{
    QTest::addColumn<bool>("atBottom");
    QTest::addColumn<QRect>("expected");

    QTest::newRow("title at top") << false << QRect(100, 200, 250, kBar);
    QTest::newRow("title at bottom") << true << QRect(100, 200 + 400 - kBar, 250, kBar);
}

void TstBoxGeometry::titleBarRectFollowsTitlePosition()
{
    QFETCH(bool, atBottom);
    QFETCH(QRect, expected);

    Box box;
    box.id = 1;
    box.rect = QRect(100, 200, 250, 400);
    box.titleAtBottom = atBottom;

    QCOMPARE(BoxList::titleBarRect(box), expected);

    // The title bar is the same strip whether the box is rolled or not.
    box.rolled = true;
    QCOMPARE(BoxList::titleBarRect(box), expected);
}

void TstBoxGeometry::visibleRectFollowsRolledAndPosition_data()
{
    QTest::addColumn<bool>("atBottom");
    QTest::addColumn<bool>("rolled");
    QTest::addColumn<QRect>("expected");

    const QRect full(100, 200, 250, 400);
    QTest::newRow("unrolled, title at top") << false << false << full;
    QTest::newRow("unrolled, title at bottom") << true << false << full;
    QTest::newRow("rolled, title at top") << false << true << QRect(100, 200, 250, kBar);
    QTest::newRow("rolled, title at bottom") << true << true << QRect(100, 200 + 400 - kBar, 250, kBar);
}

void TstBoxGeometry::visibleRectFollowsRolledAndPosition()
{
    QFETCH(bool, atBottom);
    QFETCH(bool, rolled);
    QFETCH(QRect, expected);

    Box box;
    box.id = 1;
    box.rect = QRect(100, 200, 250, 400);
    box.titleAtBottom = atBottom;
    box.rolled = rolled;

    QCOMPARE(BoxList::visibleRect(box), expected);
}

void TstBoxGeometry::moveClampsVerticallyWithTitleAtBottom_data()
{
    QTest::addColumn<int>("wantedY");
    QTest::addColumn<int>("expectedY");

    const int lowest = kBar - kBoxHeight;          // -268
    const int highest = kScreenHeight - kBoxHeight; // 500

    QTest::newRow("far above") << -5000 << lowest;
    QTest::newRow("one past the upper limit") << lowest - 1 << lowest;
    QTest::newRow("at the upper limit") << lowest << lowest;
    QTest::newRow("just inside the upper limit") << lowest + 1 << lowest + 1;
    QTest::newRow("well inside") << 100 << 100;
    QTest::newRow("just inside the lower limit") << highest - 1 << highest - 1;
    QTest::newRow("at the lower limit") << highest << highest;
    QTest::newRow("one past the lower limit") << highest + 1 << highest;
    QTest::newRow("far below") << 5000 << highest;
}

void TstBoxGeometry::moveClampsVerticallyWithTitleAtBottom()
{
    QFETCH(int, wantedY);
    QFETCH(int, expectedY);

    BoxList list = makeList();
    const int id = addStandard(list, 100, 100);
    QVERIFY(list.setTitleAtBottom(id, true));

    QVERIFY(list.move(id, QPoint(100, wantedY)));
    QCOMPARE(list.box(id).rect.y(), expectedY);
    QCOMPARE(list.box(id).rect.x(), 100);
    QCOMPARE(list.box(id).rect.size(), QSize(kBoxWidth, kBoxHeight));
}

void TstBoxGeometry::moveClampsHorizontallyWithTitleAtBottom_data()
{
    QTest::addColumn<int>("wantedX");
    QTest::addColumn<int>("expectedX");

    const int lowest = kMinWidth - kBoxWidth;        // -128
    const int highest = kScreenWidth - kMinWidth;    // 928

    QTest::newRow("far left") << -5000 << lowest;
    QTest::newRow("one past the left limit") << lowest - 1 << lowest;
    QTest::newRow("at the left limit") << lowest << lowest;
    QTest::newRow("well inside") << 300 << 300;
    QTest::newRow("at the right limit") << highest << highest;
    QTest::newRow("one past the right limit") << highest + 1 << highest;
    QTest::newRow("far right") << 5000 << highest;
}

void TstBoxGeometry::moveClampsHorizontallyWithTitleAtBottom()
{
    QFETCH(int, wantedX);
    QFETCH(int, expectedX);

    BoxList list = makeList();
    const int id = addStandard(list, 100, 100);
    QVERIFY(list.setTitleAtBottom(id, true));

    QVERIFY(list.move(id, QPoint(wantedX, 100)));
    QCOMPARE(list.box(id).rect.x(), expectedX);
    QCOMPARE(list.box(id).rect.y(), 100);
}

void TstBoxGeometry::moveClampsVerticallyWithTitleAtTop_data()
{
    QTest::addColumn<int>("wantedY");
    QTest::addColumn<int>("expectedY");

    const int highest = kScreenHeight - kBar; // 768

    QTest::newRow("far above") << -5000 << 0;
    QTest::newRow("one above the top edge") << -1 << 0;
    QTest::newRow("at the top edge") << 0 << 0;
    QTest::newRow("at the lower limit") << highest << highest;
    QTest::newRow("one past the lower limit") << highest + 1 << highest;
    QTest::newRow("far below") << 5000 << highest;
}

void TstBoxGeometry::moveClampsVerticallyWithTitleAtTop()
{
    QFETCH(int, wantedY);
    QFETCH(int, expectedY);

    BoxList list = makeList();
    const int id = addStandard(list, 100, 100);

    QVERIFY(list.move(id, QPoint(100, wantedY)));
    QCOMPARE(list.box(id).rect.y(), expectedY);
}

void TstBoxGeometry::setTitleAtBottomLeavesTopEdgeBoxInPlace()
{
    BoxList list = makeList();
    const int id = addStandard(list, 100, 0);
    QCOMPARE(list.box(id).rect.y(), 0);

    // A box at the top edge keeps its bottom bar wholly on screen, so the
    // flip moves nothing. The rule is the range check, not a shift; a box
    // overhanging the bottom edge is the one the flip moves (next slot).
    QVERIFY(list.setTitleAtBottom(id, true));
    QCOMPARE(list.box(id).rect.y(), 0);
    QVERIFY(list.box(id).rect.bottom() + 1 >= kBar);
}

/** <summary>After the pass that found it: a 300 by 800 bottom title box on an 800 high screen that shrinks to 300 must become 300 high with its bar at the bottom edge.</summary> */
void TstBoxGeometry::screenShrinkCapsBottomTitleBoxHeight()
{
    BoxList list = makeList();
    const int id = list.add(QStringLiteral("/f"), QStringLiteral("t"), QRect(100, 0, 300, 800)).id;
    QVERIFY(list.setTitleAtBottom(id, true));
    QCOMPARE(list.box(id).rect.height(), 800);

    list.setScreenSize(QSize(1000, 300));
    const QRect r = list.box(id).rect;
    QCOMPARE(r.height(), 300);
    QVERIFY(r.bottom() + 1 <= 300);
    QVERIFY(r.bottom() + 1 >= kBar);
}

/** <summary>A box overhanging the bottom of the screen is moved up when its title goes to the bottom, so the new bar is on screen.</summary> */
void TstBoxGeometry::setTitleAtBottomMovesOverhangingBoxUp()
{
    BoxList list = makeList();
    const int id = addStandard(list, 100, 0);
    QVERIFY(list.move(id, QPoint(100, kScreenHeight - kBar)));
    QCOMPARE(list.box(id).rect.y(), kScreenHeight - kBar);

    QVERIFY(list.setTitleAtBottom(id, true));
    QCOMPARE(list.box(id).rect.y(), kScreenHeight - kBoxHeight);
    QCOMPARE(list.box(id).rect.bottom() + 1, kScreenHeight);
}

void TstBoxGeometry::setTitleAtBottomLeavesInsideBoxAlone()
{
    BoxList list = makeList();
    const int id = addStandard(list, 300, 250);
    const QRect before = list.box(id).rect;

    QVERIFY(list.setTitleAtBottom(id, true));
    QCOMPARE(list.box(id).rect, before);
}

void TstBoxGeometry::setTitleAtTopReclampsPosition_data()
{
    QTest::addColumn<int>("bottomY");
    QTest::addColumn<int>("expectedTopY");

    // With the title at the bottom y runs from -268 to 500; at the top it must be within [0, 768].
    QTest::newRow("lowest bottom position goes to the top edge") << kBar - kBoxHeight << 0;
    QTest::newRow("negative position goes to the top edge") << -100 << 0;
    QTest::newRow("position of 800 minus height is already valid") << kScreenHeight - kBoxHeight << kScreenHeight - kBoxHeight;
    QTest::newRow("position inside both ranges is untouched") << 250 << 250;
}

void TstBoxGeometry::setTitleAtTopReclampsPosition()
{
    QFETCH(int, bottomY);
    QFETCH(int, expectedTopY);

    BoxList list = makeList();
    const int id = addStandard(list, 100, 100);
    QVERIFY(list.setTitleAtBottom(id, true));
    QVERIFY(list.move(id, QPoint(100, bottomY)));
    QCOMPARE(list.box(id).rect.y(), bottomY);

    QVERIFY(list.setTitleAtBottom(id, false));
    QVERIFY(!list.box(id).titleAtBottom);
    QCOMPARE(list.box(id).rect.y(), expectedTopY);
    QVERIFY(list.box(id).rect.y() >= 0);
    QVERIFY(list.box(id).rect.y() <= kScreenHeight - kBar);
}

void TstBoxGeometry::setTitleAtBottomKeepsSizeAndX()
{
    BoxList list = makeList();
    const int id = addStandard(list, 640, 0);

    QVERIFY(list.setTitleAtBottom(id, true));
    QCOMPARE(list.box(id).rect.x(), 640);
    QCOMPARE(list.box(id).rect.size(), QSize(kBoxWidth, kBoxHeight));
}

void TstBoxGeometry::setRectClampsSizeThenPosition_data()
{
    QTest::addColumn<bool>("atBottom");
    QTest::addColumn<QRect>("wanted");
    QTest::addColumn<QRect>("expected");

    QTest::newRow("inside the screen is stored as given")
        << false << QRect(150, 120, 260, 340) << QRect(150, 120, 260, 340);
    QTest::newRow("inside the screen with title at bottom is stored as given")
        << true << QRect(150, 120, 260, 340) << QRect(150, 120, 260, 340);

    QTest::newRow("width below the minimum becomes 72")
        << false << QRect(50, 60, 10, 300) << QRect(50, 60, kMinWidth, 300);
    QTest::newRow("height below the minimum becomes 128")
        << false << QRect(50, 60, 200, 10) << QRect(50, 60, 200, kMinHeight);
    QTest::newRow("both below the minimum keep the top left")
        << false << QRect(50, 60, 1, 1) << QRect(50, 60, kMinWidth, kMinHeight);
    QTest::newRow("both below the minimum keep the top left, title at bottom")
        << true << QRect(50, 60, 1, 1) << QRect(50, 60, kMinWidth, kMinHeight);

    QTest::newRow("larger than the screen is capped at 1000 by 800")
        << false << QRect(0, 0, 2000, 2000) << QRect(0, 0, kScreenWidth, kScreenHeight);
    QTest::newRow("width alone capped at 1000")
        << false << QRect(0, 100, 5000, 300) << QRect(0, 100, kScreenWidth, 300);
    QTest::newRow("height alone capped at 800")
        << false << QRect(100, 0, 200, 5000) << QRect(100, 0, 200, kScreenHeight);

    QTest::newRow("title at top, negative y becomes 0")
        << false << QRect(100, -50, 200, 300) << QRect(100, 0, 200, 300);
    QTest::newRow("title at top, y too large becomes 768")
        << false << QRect(100, 2000, 200, 300) << QRect(100, kScreenHeight - kBar, 200, 300);
    QTest::newRow("title at bottom, y too large becomes 800 minus height")
        << true << QRect(100, 700, 200, 300) << QRect(100, kScreenHeight - 300, 200, 300);
    QTest::newRow("title at bottom, y far too small becomes 32 minus height")
        << true << QRect(100, -1000, 200, 300) << QRect(100, kBar - 300, 200, 300);
    QTest::newRow("title at bottom, y of 0 is valid and stays")
        << true << QRect(100, 0, 200, 300) << QRect(100, 0, 200, 300);

    QTest::newRow("position clamp uses the size after the size clamp, title at bottom")
        << true << QRect(0, 5000, 10, 10) << QRect(0, kScreenHeight - kMinHeight, kMinWidth, kMinHeight);
    QTest::newRow("position clamp uses the size after the cap, title at bottom")
        << true << QRect(0, -5000, 3000, 3000) << QRect(0, kBar - kScreenHeight, kScreenWidth, kScreenHeight);

    QTest::newRow("nothing is cut at the far edges")
        << false << QRect(900, 100, 200, 300) << QRect(900, 100, 200, 300);
    QTest::newRow("nothing is cut at the far bottom edge")
        << false << QRect(100, 700, 200, 300) << QRect(100, 700, 200, 300);
    QTest::newRow("x beyond the right limit becomes 928")
        << false << QRect(2000, 100, 200, 300) << QRect(kScreenWidth - kMinWidth, 100, 200, 300);
    QTest::newRow("x beyond the left limit becomes 72 minus width")
        << false << QRect(-2000, 100, 200, 300) << QRect(kMinWidth - 200, 100, 200, 300);
}

void TstBoxGeometry::setRectClampsSizeThenPosition()
{
    QFETCH(bool, atBottom);
    QFETCH(QRect, wanted);
    QFETCH(QRect, expected);

    BoxList list = makeList();
    const int id = addStandard(list, 400, 300);
    QVERIFY(list.setTitleAtBottom(id, atBottom));

    QVERIFY(list.setRect(id, wanted));
    QCOMPARE(list.box(id).rect, expected);
    QCOMPARE(list.box(id).titleAtBottom, atBottom);
}

void TstBoxGeometry::setRectWhileRolledChangesFullRect()
{
    BoxList list = makeList();
    const int id = addStandard(list, 400, 300);
    QVERIFY(list.setRolled(id, true));

    QVERIFY(list.setRect(id, QRect(150, 160, 250, 410)));
    const Box box = list.box(id);
    QVERIFY(box.rolled);
    QCOMPARE(box.rect, QRect(150, 160, 250, 410));
    QCOMPARE(BoxList::visibleRect(box), QRect(150, 160, 250, kBar));

    // The same while rolled with the title at the bottom.
    QVERIFY(list.setTitleAtBottom(id, true));
    QVERIFY(list.setRect(id, QRect(150, 160, 260, 420)));
    const Box bottom = list.box(id);
    QVERIFY(bottom.rolled);
    QCOMPARE(bottom.rect, QRect(150, 160, 260, 420));
    QCOMPARE(BoxList::visibleRect(bottom), QRect(150, 160 + 420 - kBar, 260, kBar));
}

void TstBoxGeometry::replaceAllCopiesFlagsAndReclamps()
{
    Box given;
    given.id = 77;
    given.folder = QStringLiteral("/placeholder/folder");
    given.title = QStringLiteral("Title");
    // Given above the screen, so the bottom title bar would be out of reach:
    // the reclamp brings its bottom edge down to the title bar height.
    given.rect = QRect(100, -600, kBoxWidth, kBoxHeight);
    given.titleAtBottom = true;
    given.rolled = true;

    BoxList list = makeList();
    list.replaceAll({given});

    QCOMPARE(list.count(), 1);
    const Box stored = list.boxes().first();
    QVERIFY(stored.titleAtBottom);
    QVERIFY(stored.rolled);
    QCOMPARE(stored.rect, QRect(100, kBar - kBoxHeight, kBoxWidth, kBoxHeight));
    QCOMPARE(stored.folder, given.folder);
    QCOMPARE(stored.title, given.title);
}

void TstBoxGeometry::replaceAllKeepsTopTitleBoxAtZero()
{
    Box top;
    top.folder = QStringLiteral("/placeholder/one");
    top.title = QStringLiteral("One");
    top.rect = QRect(100, 0, kBoxWidth, kBoxHeight);

    Box bottom;
    bottom.folder = QStringLiteral("/placeholder/two");
    bottom.title = QStringLiteral("Two");
    bottom.rect = QRect(400, 650, kBoxWidth, kBoxHeight);
    bottom.titleAtBottom = true;

    BoxList list = makeList();
    list.replaceAll({top, bottom});

    QCOMPARE(list.count(), 2);
    const Box first = list.boxes().at(0);
    const Box second = list.boxes().at(1);

    QVERIFY(!first.titleAtBottom);
    QVERIFY(!first.rolled);
    QCOMPARE(first.rect, QRect(100, 0, kBoxWidth, kBoxHeight));

    QVERIFY(second.titleAtBottom);
    QVERIFY(!second.rolled);
    // y 650 is beyond 800 minus the height, so the bottom title clamp pulls it up to 500.
    QCOMPARE(second.rect, QRect(400, kScreenHeight - kBoxHeight, kBoxWidth, kBoxHeight));
}

QTEST_GUILESS_MAIN(TstBoxGeometry)
#include "tst_boxgeometry.moc"
