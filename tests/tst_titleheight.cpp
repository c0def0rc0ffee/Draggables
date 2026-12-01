/**
 * <summary>
 * Unit tests for the title bar height rules of milestone 6, phase 21: the
 * default and per box heights on BoxList, the minimum height, the title bar
 * and visible rectangles, the clamp at the screen edges, growth when the
 * height changes, small screens, and the roles and defaults of BoxListModel.
 * </summary>
 * <remarks>
 * Written from PLAN.md section 15.6 by a spec only test writer, without
 * reading the implementation. The screen is 1920 by 1080 with 48 pixel icons
 * unless a test says otherwise. Rectangles are in screen pixels, origin top
 * left. The one icon cell height is taken from IconGrid::cellHeight, as the
 * existing list tests do.
 * </remarks>
 */

#include "BoxList.h"
#include "IconGrid.h"

#include <QRect>
#include <QRectF>
#include <QSignalSpy>
#include <QTest>

namespace {

/** <summary>Icon size used throughout.</summary> */
constexpr int kIcon = 48;

/**
 * <summary>An empty list on a screen of the given size.</summary>
 * <param name="w">Screen width.</param>
 * <param name="h">Screen height.</param>
 * <returns>The list.</returns>
 */
BoxList makeList(int w = 1920, int h = 1080)
{
    return BoxList(QSize(w, h), kIcon);
}

/**
 * <summary>A look with only the title height set.</summary>
 * <param name="px">The height.</param>
 * <returns>The look.</returns>
 */
Appearance heightLook(int px)
{
    Appearance a;
    a.titleHeight = px;
    return a;
}

/**
 * <summary>Adds a box to a list.</summary>
 * <param name="list">The list.</param>
 * <param name="rect">Where and how big.</param>
 * <returns>The id of the new box.</returns>
 */
int addBox(BoxList &list, const QRect &rect)
{
    return list.add(QStringLiteral("/box/one"), QStringLiteral("Work"), rect).id;
}

/**
 * <summary>The role number for a role name of a model.</summary>
 * <param name="model">The model.</param>
 * <param name="name">The role name QML would use.</param>
 * <returns>The role, or -1 when the model has no such role.</returns>
 */
int roleOf(const BoxListModel &model, const char *name)
{
    return model.roleNames().key(QByteArray(name), -1);
}

} // namespace

/**
 * <summary>Test class for the title bar height rules.</summary>
 * <remarks>Each slot checks one stated rule of PLAN.md section 15.6.</remarks>
 */
class TstTitleHeight : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // Constants and the default

    /** <summary>The standard height stays 32 and the limits are 24 and 96.</summary> */
    void constants()
    {
        QCOMPARE(BoxList::titleBarHeight, 32);
        QCOMPARE(BoxList::minimumTitleHeight, 24);
        QCOMPARE(BoxList::maximumTitleHeight, 96);
    }

    /** <summary>A new list has a default title height of 32.</summary> */
    void newListDefaultIs32()
    {
        QCOMPARE(makeList().defaultTitleHeight(), 32);
    }

    /** <summary>setDefaultTitleHeight keeps a value inside 24 to 96, edges included.</summary> */
    void setDefaultInRange()
    {
        BoxList list = makeList();
        for (const int px : {24, 25, 50, 95, 96}) {
            list.setDefaultTitleHeight(px);
            QCOMPARE(list.defaultTitleHeight(), px);
        }
    }

    /** <summary>setDefaultTitleHeight holds a value below 24 at 24.</summary> */
    void setDefaultBelowRangeHeldAtMinimum()
    {
        BoxList list = makeList();
        for (const int px : {23, 0, -40}) {
            list.setDefaultTitleHeight(px);
            QCOMPARE(list.defaultTitleHeight(), 24);
        }
    }

    /** <summary>setDefaultTitleHeight holds a value above 96 at 96.</summary> */
    void setDefaultAboveRangeHeldAtMaximum()
    {
        BoxList list = makeList();
        for (const int px : {97, 500, 100000}) {
            list.setDefaultTitleHeight(px);
            QCOMPARE(list.defaultTitleHeight(), 96);
        }
    }

    // titleHeight per box

    /** <summary>A box with no own height uses the list default.</summary> */
    void titleHeightUnsetUsesDefault()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(100, 100, 400, 300));
        QCOMPARE(list.titleHeight(list.box(id)), 32);
        list.setDefaultTitleHeight(60);
        QCOMPARE(list.titleHeight(list.box(id)), 60);
    }

    /** <summary>A box with its own height uses it whatever the default is.</summary> */
    void titleHeightOwnWins()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(100, 100, 400, 300));
        QVERIFY(list.setLook(id, heightLook(48)));
        QCOMPARE(list.titleHeight(list.box(id)), 48);
        list.setDefaultTitleHeight(80);
        QCOMPARE(list.titleHeight(list.box(id)), 48);
    }

    /** <summary>titleHeight reads the Box it is given, so a Box value not in the list works too.</summary> */
    void titleHeightOfLooseBox()
    {
        const BoxList list = makeList();
        Box loose;
        loose.look.titleHeight = 70;
        QCOMPARE(list.titleHeight(loose), 70);
        loose.look.titleHeight = 0;
        QCOMPARE(list.titleHeight(loose), 32);
    }

    // Minimum height

    /** <summary>minimumHeightFor is the box's title height plus one icon cell.</summary> */
    void minimumHeightForOwnAndDefault()
    {
        BoxList list = makeList();
        const int cell = IconGrid::cellHeight(kIcon);
        const int id = addBox(list, QRect(100, 100, 400, 300));
        QCOMPARE(list.minimumHeightFor(list.box(id)), 32 + cell);
        list.setDefaultTitleHeight(50);
        QCOMPARE(list.minimumHeightFor(list.box(id)), 50 + cell);
        QVERIFY(list.setLook(id, heightLook(96)));
        QCOMPARE(list.minimumHeightFor(list.box(id)), 96 + cell);
        QVERIFY(list.setLook(id, heightLook(24)));
        QCOMPARE(list.minimumHeightFor(list.box(id)), 24 + cell);
    }

    /** <summary>minimumHeight is the same as minimumHeightFor for a box at the default height of a new list.</summary> */
    void minimumHeightMatchesForDefaultBox()
    {
        const BoxList list = makeList();
        Box loose;
        QCOMPARE(list.minimumHeight(), list.minimumHeightFor(loose));
        QCOMPARE(list.minimumHeight(), BoxList::titleBarHeight + IconGrid::cellHeight(kIcon));
    }

    // Rectangles

    /** <summary>titleBarRect at the top is the strip of the given height at the top of the box.</summary> */
    void titleBarRectTop()
    {
        Box box;
        box.rect = QRect(10, 20, 300, 200);
        QCOMPARE(BoxList::titleBarRect(box, 64), QRect(10, 20, 300, 64));
        QCOMPARE(BoxList::titleBarRect(box, 24), QRect(10, 20, 300, 24));
        QCOMPARE(BoxList::titleBarRect(box, 96), QRect(10, 20, 300, 96));
    }

    /** <summary>titleBarRect with titleAtBottom is the strip at the bottom of the box.</summary> */
    void titleBarRectBottom()
    {
        Box box;
        box.rect = QRect(10, 20, 300, 200);
        box.titleAtBottom = true;
        QCOMPARE(BoxList::titleBarRect(box, 64), QRect(10, 156, 300, 64));
        QCOMPARE(BoxList::titleBarRect(box, 24), QRect(10, 196, 300, 24));
    }

    /** <summary>titleBarRect without a height argument uses the standard 32.</summary> */
    void titleBarRectDefaultArgument()
    {
        Box box;
        box.rect = QRect(10, 20, 300, 200);
        QCOMPARE(BoxList::titleBarRect(box), QRect(10, 20, 300, 32));
        box.titleAtBottom = true;
        QCOMPARE(BoxList::titleBarRect(box), QRect(10, 188, 300, 32));
    }

    /** <summary>visibleRect of an unrolled box is the whole rectangle at any height.</summary> */
    void visibleRectUnrolled()
    {
        Box box;
        box.rect = QRect(10, 20, 300, 200);
        QCOMPARE(BoxList::visibleRect(box, 80), box.rect);
        box.titleAtBottom = true;
        QCOMPARE(BoxList::visibleRect(box, 80), box.rect);
        QCOMPARE(BoxList::visibleRect(box), box.rect);
    }

    /** <summary>visibleRect of a rolled box with the title at the top is the strip at the top.</summary> */
    void visibleRectRolledTop()
    {
        Box box;
        box.rect = QRect(10, 20, 300, 200);
        box.rolled = true;
        QCOMPARE(BoxList::visibleRect(box, 80), QRect(10, 20, 300, 80));
        QCOMPARE(BoxList::visibleRect(box, 24), QRect(10, 20, 300, 24));
        QCOMPARE(BoxList::visibleRect(box), QRect(10, 20, 300, 32));
    }

    /** <summary>visibleRect of a rolled box with the title at the bottom is the strip at the bottom.</summary> */
    void visibleRectRolledBottom()
    {
        Box box;
        box.rect = QRect(10, 20, 300, 200);
        box.rolled = true;
        box.titleAtBottom = true;
        QCOMPARE(BoxList::visibleRect(box, 80), QRect(10, 140, 300, 80));
        QCOMPARE(BoxList::visibleRect(box), QRect(10, 188, 300, 32));
    }

    // The clamp at the screen edges

    /** <summary>With the title at the top the top edge stays within 0 to the screen height minus the box's own title height.</summary> */
    void clampTopEdgeTitleAtTop()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(100, 100, 400, 300));
        for (const int th : {24, 32, 64, 96}) {
            QVERIFY(list.setLook(id, heightLook(th)));
            list.move(id, QPoint(100, 5000));
            QCOMPARE(list.box(id).rect.top(), 1080 - th);
            list.move(id, QPoint(100, -5000));
            QCOMPARE(list.box(id).rect.top(), 0);
        }
    }

    /** <summary>With the title at the bottom the bottom edge stays within the title height to the screen height.</summary> */
    void clampBottomEdgeTitleAtBottom()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(100, 400, 400, 300));
        QVERIFY(list.setTitleAtBottom(id, true));
        for (const int th : {24, 32, 64, 96}) {
            QVERIFY(list.setLook(id, heightLook(th)));
            const int height = list.box(id).rect.height();
            list.move(id, QPoint(100, -5000));
            QCOMPARE(list.box(id).rect.top(), th - height);
            QCOMPARE(list.box(id).rect.top() + list.box(id).rect.height(), th);
            list.move(id, QPoint(100, 5000));
            QCOMPARE(list.box(id).rect.top(), 1080 - height);
        }
    }

    /** <summary>The default title height sets the clamp for a box with no own height.</summary> */
    void clampUsesDefaultHeight()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(100, 100, 400, 300));
        list.setDefaultTitleHeight(90);
        list.move(id, QPoint(100, 5000));
        QCOMPARE(list.box(id).rect.top(), 1080 - 90);
    }

    /** <summary>Two boxes with different heights clamp each to its own height.</summary> */
    void clampIsPerBox()
    {
        BoxList list = makeList();
        const int a = addBox(list, QRect(100, 100, 400, 300));
        const int b = addBox(list, QRect(600, 100, 400, 300));
        QVERIFY(list.setLook(b, heightLook(80)));
        list.move(a, QPoint(100, 5000));
        list.move(b, QPoint(600, 5000));
        QCOMPARE(list.box(a).rect.top(), 1080 - 32);
        QCOMPARE(list.box(b).rect.top(), 1080 - 80);
    }

    /** <summary>The left edge keeps at least minimumWidth on screen whatever the title height.</summary> */
    void clampLeftAndRightUnchangedByHeight()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(100, 100, 400, 300));
        QVERIFY(list.setLook(id, heightLook(96)));
        list.move(id, QPoint(50000, 100));
        QCOMPARE(list.box(id).rect.left(), 1920 - list.minimumWidth());
        list.move(id, QPoint(-50000, 100));
        QCOMPARE(list.box(id).rect.left(), list.minimumWidth() - list.box(id).rect.width());
    }

    /** <summary>A rolled box with the title at the top is clamped by the same top edge rule at its own height.</summary> */
    void clampRolledTitleAtTop()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(100, 100, 400, 300));
        QVERIFY(list.setLook(id, heightLook(72)));
        QVERIFY(list.setRolled(id, true));
        list.move(id, QPoint(100, 5000));
        QCOMPARE(list.box(id).rect.top(), 1080 - 72);
    }

    // Minimum size

    /** <summary>add raises a small height to the box's minimum, which is the default title height plus a cell.</summary> */
    void addRaisesToMinimumAtDefault()
    {
        BoxList list = makeList();
        list.setDefaultTitleHeight(64);
        const int id = addBox(list, QRect(100, 100, 400, 10));
        QCOMPARE(list.box(id).rect.height(), 64 + IconGrid::cellHeight(kIcon));
    }

    /** <summary>resize and setRect never go below minimumHeightFor at the box's own height.</summary> */
    void resizeAndSetRectRespectOwnMinimum()
    {
        BoxList list = makeList();
        const int cell = IconGrid::cellHeight(kIcon);
        const int id = addBox(list, QRect(100, 100, 400, 400));
        QVERIFY(list.setLook(id, heightLook(80)));
        list.resize(id, QSize(400, 10));
        QCOMPARE(list.box(id).rect.height(), 80 + cell);
        list.setRect(id, QRect(100, 100, 400, 20));
        QCOMPARE(list.box(id).rect.height(), 80 + cell);
        QVERIFY(list.box(id).rect.height() >= list.minimumHeightFor(list.box(id)));
    }

    /** <summary>A height above the minimum is left alone.</summary> */
    void tallBoxKeepsHeight()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(100, 100, 400, 500));
        QVERIFY(list.setLook(id, heightLook(96)));
        QCOMPARE(list.box(id).rect.height(), 500);
    }

    // Growth on a change

    /** <summary>setLook with a taller title bar grows a short box to the new minimum from its top edge and changes nothing else.</summary> */
    void setLookGrowsFromTopEdge()
    {
        BoxList list = makeList();
        const int cell = IconGrid::cellHeight(kIcon);
        const int id = addBox(list, QRect(200, 150, 400, 32 + cell));
        const Box before = list.box(id);
        QVERIFY(list.setLook(id, heightLook(64)));
        const Box after = list.box(id);
        QCOMPARE(after.rect.top(), before.rect.top());
        QCOMPARE(after.rect.left(), before.rect.left());
        QCOMPARE(after.rect.width(), before.rect.width());
        QCOMPARE(after.rect.height(), 64 + cell);
        QCOMPARE(after.title, before.title);
        QCOMPARE(after.folder, before.folder);
        QCOMPARE(after.rolled, before.rolled);
        QCOMPARE(after.titleAtBottom, before.titleAtBottom);
        QCOMPARE(after.id, before.id);
    }

    /** <summary>setLook leaves a box already tall enough at its height.</summary> */
    void setLookDoesNotGrowTallBox()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(200, 150, 400, 400));
        QVERIFY(list.setLook(id, heightLook(64)));
        QCOMPARE(list.box(id).rect, QRect(200, 150, 400, 400));
    }

    /** <summary>A shorter title bar never shrinks a box, whether set by look or by default.</summary> */
    void shorterTitleBarDoesNotShrink()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(200, 150, 400, 32 + IconGrid::cellHeight(kIcon)));
        const QRect before = list.box(id).rect;
        QVERIFY(list.setLook(id, heightLook(24)));
        QCOMPARE(list.box(id).rect, before);
        list.setDefaultTitleHeight(24);
        QVERIFY(list.setLook(id, Appearance()));
        QCOMPARE(list.box(id).rect, before);
    }

    /** <summary>Clearing a box's own height back to unset does not shrink it.</summary> */
    void clearingOwnHeightDoesNotShrink()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(200, 150, 400, 300));
        QVERIFY(list.setLook(id, heightLook(96)));
        list.resize(id, QSize(400, 96 + IconGrid::cellHeight(kIcon)));
        const QRect before = list.box(id).rect;
        QVERIFY(list.setLook(id, Appearance()));
        QCOMPARE(list.box(id).rect, before);
    }

    /** <summary>setDefaultTitleHeight grows every box that follows the default and now is too short, from its top edge.</summary> */
    void setDefaultGrowsFollowers()
    {
        BoxList list = makeList();
        const int cell = IconGrid::cellHeight(kIcon);
        const int a = addBox(list, QRect(100, 100, 400, 32 + cell));
        const int b = addBox(list, QRect(600, 300, 400, 32 + cell));
        list.setDefaultTitleHeight(70);
        QCOMPARE(list.box(a).rect, QRect(100, 100, 400, 70 + cell));
        QCOMPARE(list.box(b).rect, QRect(600, 300, 400, 70 + cell));
    }

    /** <summary>setDefaultTitleHeight leaves a box with its own height untouched.</summary> */
    void setDefaultLeavesOwnHeightBoxAlone()
    {
        BoxList list = makeList();
        const int cell = IconGrid::cellHeight(kIcon);
        const int own = addBox(list, QRect(100, 100, 400, 24 + cell));
        QVERIFY(list.setLook(own, heightLook(24)));
        const QRect before = list.box(own).rect;
        list.setDefaultTitleHeight(90);
        QCOMPARE(list.box(own).rect, before);
    }

    /** <summary>Lowering the default does not shrink any box.</summary> */
    void setDefaultLowerDoesNotShrink()
    {
        BoxList list = makeList();
        list.setDefaultTitleHeight(80);
        const int id = addBox(list, QRect(100, 100, 400, 80 + IconGrid::cellHeight(kIcon)));
        const QRect before = list.box(id).rect;
        list.setDefaultTitleHeight(30);
        QCOMPARE(list.box(id).rect, before);
    }

    /** <summary>Growth moves nothing else: other boxes' rectangles and the order stay the same.</summary> */
    void growthChangesNoOtherBox()
    {
        BoxList list = makeList();
        const int cell = IconGrid::cellHeight(kIcon);
        const int a = addBox(list, QRect(100, 100, 400, 32 + cell));
        const int b = addBox(list, QRect(600, 100, 400, 500));
        const QRect bBefore = list.box(b).rect;
        QVERIFY(list.setLook(a, heightLook(64)));
        QCOMPARE(list.box(b).rect, bBefore);
        QCOMPARE(list.boxes().at(0).id, a);
        QCOMPARE(list.boxes().at(1).id, b);
    }

    /** <summary>A box that grows near the bottom edge with the title at the top is clamped to a reachable position.</summary> */
    void growthClampsPositionTitleAtTop()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(100, 1048, 400, 32 + IconGrid::cellHeight(kIcon)));
        QCOMPARE(list.box(id).rect.top(), 1048);
        QVERIFY(list.setLook(id, heightLook(64)));
        QCOMPARE(list.box(id).rect.top(), 1080 - 64);
        list.setDefaultTitleHeight(96);
        QVERIFY(list.setLook(id, Appearance()));
        QCOMPARE(list.box(id).rect.top(), 1080 - 96);
    }

    /** <summary>A box with the title at the bottom that grows keeps its bottom edge on screen and its title bar reachable.</summary> */
    void growthClampsPositionTitleAtBottom()
    {
        BoxList list = makeList();
        const int cell = IconGrid::cellHeight(kIcon);
        const int id = addBox(list, QRect(100, 1080 - 32 - cell, 400, 32 + cell));
        QVERIFY(list.setTitleAtBottom(id, true));
        QVERIFY(list.setLook(id, heightLook(64)));
        const QRect r = list.box(id).rect;
        QCOMPARE(r.height(), 64 + cell);
        QVERIFY(r.top() + r.height() <= 1080);
        QVERIFY(r.top() + r.height() >= 64);
    }

    /** <summary>A box with the title at the bottom in mid screen grows from its top edge without moving.</summary> */
    void growthTitleAtBottomMidScreen()
    {
        BoxList list = makeList();
        const int cell = IconGrid::cellHeight(kIcon);
        const int id = addBox(list, QRect(100, 300, 400, 32 + cell));
        QVERIFY(list.setTitleAtBottom(id, true));
        list.setDefaultTitleHeight(60);
        QCOMPARE(list.box(id).rect, QRect(100, 300, 400, 60 + cell));
    }

    /** <summary>A rolled box that is shorter than the new minimum also grows to it and stays rolled.</summary> */
    void rolledBoxGrows()
    {
        BoxList list = makeList();
        const int cell = IconGrid::cellHeight(kIcon);
        const int id = addBox(list, QRect(100, 100, 400, 32 + cell));
        QVERIFY(list.setRolled(id, true));
        list.setDefaultTitleHeight(80);
        QVERIFY(list.box(id).rolled);
        QCOMPARE(list.box(id).rect.height(), 80 + cell);
        QCOMPARE(list.box(id).rect.top(), 100);
    }

    // Small screens

    /** <summary>On a screen shorter than a box's minimum the box is the screen height, never more.</summary> */
    void smallScreenCapsHeight()
    {
        BoxList list = makeList(600, 100);
        const int id = addBox(list, QRect(0, 0, 400, 50));
        QVERIFY(list.setLook(id, heightLook(96)));
        const int minimum = list.minimumHeightFor(list.box(id));
        QCOMPARE(list.box(id).rect.height(), qMin(100, minimum));
        QVERIFY(list.box(id).rect.height() <= 100);
    }

    /** <summary>On a small screen the top edge limit is the screen height minus the title height, and is never negative in effect.</summary> */
    void smallScreenClamp()
    {
        BoxList list = makeList(600, 100);
        const int id = addBox(list, QRect(0, 0, 400, 50));
        QVERIFY(list.setLook(id, heightLook(96)));
        list.move(id, QPoint(0, 5000));
        QCOMPARE(list.box(id).rect.top(), 100 - 96);
        list.move(id, QPoint(0, -5000));
        QCOMPARE(list.box(id).rect.top(), 0);
    }

    /** <summary>Shrinking the screen cuts a box to the screen height even when that is below the minimum.</summary> */
    void shrinkingScreenCapsHeight()
    {
        BoxList list = makeList();
        const int id = addBox(list, QRect(0, 0, 400, 400));
        QVERIFY(list.setLook(id, heightLook(96)));
        list.setScreenSize(QSize(1000, 120));
        QVERIFY(list.box(id).rect.height() <= 120);
        QVERIFY(list.box(id).rect.top() <= 120 - 96);
        QVERIFY(list.box(id).rect.top() >= 0);
    }

    // BoxListModel

    /** <summary>The model has the roles borderColour, borderOpacity, borderWidth, titleHeight and minimumHeight.</summary> */
    void modelHasNewRoles()
    {
        const BoxListModel model(makeList(), kIcon);
        for (const char *name : {"borderColour", "borderOpacity", "borderWidth", "titleHeight", "minimumHeight"})
            QVERIFY2(roleOf(model, name) >= 0, name);
    }

    /** <summary>For a box with an unset look the roles hold the resolved system defaults, never unset values.</summary> */
    void modelRolesResolvedForUnsetBox()
    {
        BoxListModel model(makeList(), kIcon);
        model.add(QStringLiteral("/box/one"), QStringLiteral("Work"), 100, 100, 400, 300);
        const QModelIndex row = model.index(0);
        QCOMPARE(model.data(row, roleOf(model, "borderColour")).toString().toLower(), QStringLiteral("#ffffff"));
        QCOMPARE(model.data(row, roleOf(model, "borderOpacity")).toDouble(), 0.18);
        QCOMPARE(model.data(row, roleOf(model, "borderWidth")).toInt(), 1);
        QCOMPARE(model.data(row, roleOf(model, "titleHeight")).toInt(), 32);
        QCOMPARE(model.data(row, roleOf(model, "minimumHeight")).toInt(), 32 + IconGrid::cellHeight(kIcon));
    }

    /** <summary>A box's own look shows in its roles, resolved over the defaults for fields it leaves unset.</summary> */
    void modelRolesFollowOwnLook()
    {
        BoxListModel model(makeList(), kIcon);
        const int id = model.add(QStringLiteral("/box/one"), QStringLiteral("Work"), 100, 100, 400, 300);
        QVariantMap look;
        look.insert(QStringLiteral("borderWidth"), 4);
        look.insert(QStringLiteral("titleHeight"), 64);
        QVERIFY(model.setLook(id, look));
        const QModelIndex row = model.index(0);
        QCOMPARE(model.data(row, roleOf(model, "borderWidth")).toInt(), 4);
        QCOMPARE(model.data(row, roleOf(model, "titleHeight")).toInt(), 64);
        QCOMPARE(model.data(row, roleOf(model, "borderOpacity")).toDouble(), 0.18);
        QCOMPARE(model.data(row, roleOf(model, "minimumHeight")).toInt(), 64 + IconGrid::cellHeight(kIcon));
    }

    /** <summary>The minimumHeight role is that box's own, so two boxes with different heights differ.</summary> */
    void modelMinimumHeightPerBox()
    {
        BoxListModel model(makeList(), kIcon);
        const int a = model.add(QStringLiteral("/box/one"), QStringLiteral("A"), 100, 100, 400, 300);
        const int b = model.add(QStringLiteral("/box/two"), QStringLiteral("B"), 600, 100, 400, 300);
        QVariantMap look;
        look.insert(QStringLiteral("titleHeight"), 90);
        QVERIFY(model.setLook(b, look));
        Q_UNUSED(a);
        const int cell = IconGrid::cellHeight(kIcon);
        QCOMPARE(model.data(model.index(0), roleOf(model, "minimumHeight")).toInt(), 32 + cell);
        QCOMPARE(model.data(model.index(1), roleOf(model, "minimumHeight")).toInt(), 90 + cell);
    }

    /** <summary>Setting defaults with a titleHeight sets the list's default title height.</summary> */
    void modelDefaultsSetListDefault()
    {
        BoxListModel model(makeList(), kIcon);
        QVariantMap map = Appearance::systemDefaults().toMap();
        map.insert(QStringLiteral("titleHeight"), 50);
        model.setDefaults(map);
        QCOMPARE(model.list().defaultTitleHeight(), 50);
        QCOMPARE(model.defaultsLook().titleHeight, 50);
    }

    /** <summary>A new default title height shows in the titleHeight and minimumHeight roles of a box that follows it, and grows that box.</summary> */
    void modelDefaultsReachRolesAndGrowBoxes()
    {
        BoxListModel model(makeList(), kIcon);
        const int cell = IconGrid::cellHeight(kIcon);
        model.add(QStringLiteral("/box/one"), QStringLiteral("Work"), 100, 100, 400, 32 + cell);
        QVariantMap map = Appearance::systemDefaults().toMap();
        map.insert(QStringLiteral("titleHeight"), 70);
        model.setDefaults(map);
        const QModelIndex row = model.index(0);
        QCOMPARE(model.data(row, roleOf(model, "titleHeight")).toInt(), 70);
        QCOMPARE(model.data(row, roleOf(model, "minimumHeight")).toInt(), 70 + cell);
        QCOMPARE(model.data(row, BoxListModel::HeightRole).toInt(), 70 + cell);
        QCOMPARE(model.data(row, BoxListModel::YRole).toInt(), 100);
    }

    /** <summary>A partial defaults map without a titleHeight leaves the list default at the standard 32.</summary> */
    void modelDefaultsWithoutTitleHeight()
    {
        BoxListModel model(makeList(), kIcon);
        QVariantMap map;
        map.insert(QStringLiteral("borderWidth"), 3);
        model.setDefaults(map);
        QCOMPARE(model.list().defaultTitleHeight(), 32);
    }

    /** <summary>The input region holds each unrolled box's whole rectangle.</summary> */
    void inputRectsUnrolled()
    {
        BoxListModel model(makeList(), kIcon);
        const int id = model.add(QStringLiteral("/box/one"), QStringLiteral("Work"), 100, 100, 400, 300);
        const QVariantList rects = model.inputRects();
        QCOMPARE(rects.size(), 1);
        QCOMPARE(rects.first().toRectF(), QRectF(model.list().box(id).rect));
    }

    /** <summary>The input region holds a rolled box's title strip at that box's own height, at the top.</summary> */
    void inputRectsRolledOwnHeightTop()
    {
        BoxListModel model(makeList(), kIcon);
        const int id = model.add(QStringLiteral("/box/one"), QStringLiteral("Work"), 100, 100, 400, 300);
        QVariantMap look;
        look.insert(QStringLiteral("titleHeight"), 64);
        QVERIFY(model.setLook(id, look));
        QVERIFY(model.setRolled(id, true));
        const QVariantList rects = model.inputRects();
        QCOMPARE(rects.size(), 1);
        const QRect r = model.list().box(id).rect;
        QCOMPARE(rects.first().toRectF(), QRectF(r.x(), r.y(), r.width(), 64));
    }

    /** <summary>The input region holds a rolled box's strip at the bottom when the title is at the bottom.</summary> */
    void inputRectsRolledOwnHeightBottom()
    {
        BoxListModel model(makeList(), kIcon);
        const int id = model.add(QStringLiteral("/box/one"), QStringLiteral("Work"), 100, 100, 400, 300);
        QVariantMap look;
        look.insert(QStringLiteral("titleHeight"), 64);
        QVERIFY(model.setLook(id, look));
        QVERIFY(model.setTitleAtBottom(id, true));
        QVERIFY(model.setRolled(id, true));
        const QVariantList rects = model.inputRects();
        QCOMPARE(rects.size(), 1);
        const QRect r = model.list().box(id).rect;
        QCOMPARE(rects.first().toRectF(), QRectF(r.x(), r.y() + r.height() - 64, r.width(), 64));
    }

    /** <summary>With two rolled boxes of different heights each rectangle in the input region has its own box's height.</summary> */
    void inputRectsMixedHeights()
    {
        BoxListModel model(makeList(), kIcon);
        const int a = model.add(QStringLiteral("/box/one"), QStringLiteral("A"), 100, 100, 400, 300);
        const int b = model.add(QStringLiteral("/box/two"), QStringLiteral("B"), 700, 100, 400, 300);
        QVariantMap look;
        look.insert(QStringLiteral("titleHeight"), 90);
        QVERIFY(model.setLook(b, look));
        QVERIFY(model.setRolled(a, true));
        QVERIFY(model.setRolled(b, true));
        const QVariantList rects = model.inputRects();
        QCOMPARE(rects.size(), 2);
        QList<qreal> heights;
        for (const QVariant &v : rects)
            heights.append(v.toRectF().height());
        QVERIFY(heights.contains(32));
        QVERIFY(heights.contains(90));
    }

    // The three cases below were added by the implementer after the devil's
    // advocate found the input region not rebuilt on a change of bar height
    // (JOURNAL.md, milestone 6); they are not from the spec alone.

    /** <summary>A change of the default bar height sends rectsChanged, which rebuilds the input region.</summary> */
    void defaultHeightChangeSendsRectsChanged()
    {
        BoxListModel model(makeList(), kIcon);
        const int a = model.add(QStringLiteral("/box/one"), QStringLiteral("A"), 100, 100, 400, 300);
        QVERIFY(model.setRolled(a, true));
        QSignalSpy rects(&model, &BoxListModel::rectsChanged);
        QVariantMap defaults = model.defaults();
        defaults.insert(QStringLiteral("titleHeight"), 80);
        model.setDefaults(defaults);
        QVERIFY(rects.count() >= 1);
        QCOMPARE(model.inputRects().at(0).toRectF().height(), qreal(80));
    }

    /** <summary>A change of one box's own bar height sends rectsChanged.</summary> */
    void ownHeightChangeSendsRectsChanged()
    {
        BoxListModel model(makeList(), kIcon);
        const int a = model.add(QStringLiteral("/box/one"), QStringLiteral("A"), 100, 100, 400, 300);
        QSignalSpy rects(&model, &BoxListModel::rectsChanged);
        QVariantMap look;
        look.insert(QStringLiteral("titleHeight"), 64);
        QVERIFY(model.setLook(a, look));
        QCOMPARE(rects.count(), 1);
    }

    /** <summary>A look change that leaves the bar height and rect alone sends no rectsChanged, so the input region is not rebuilt for a colour.</summary> */
    void colourChangeSendsNoRectsChanged()
    {
        BoxListModel model(makeList(), kIcon);
        const int a = model.add(QStringLiteral("/box/one"), QStringLiteral("A"), 100, 100, 400, 300);
        QSignalSpy rects(&model, &BoxListModel::rectsChanged);
        QVariantMap look;
        look.insert(QStringLiteral("borderColour"), QStringLiteral("#ff0000"));
        QVERIFY(model.setLook(a, look));
        QCOMPARE(rects.count(), 0);
    }
};

QTEST_GUILESS_MAIN(TstTitleHeight)
#include "tst_titleheight.moc"
