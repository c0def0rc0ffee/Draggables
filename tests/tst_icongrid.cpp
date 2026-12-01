/**
 * <summary>
 * Unit tests for the IconGrid layout functions, written from the doc comments
 * in src/IconGrid.h and PLAN.md section 5.3 and not from the implementation.
 * </summary>
 * <remarks>
 * Every function is pure, so no GUI is needed. With the documented constants
 * (padding 12, labelHeight 36) an icon size of 48 gives a cell of 72 by 96,
 * and most expected values below are worked out from those numbers by hand.
 * </remarks>
 */
#include "IconGrid.h"

#include <QtTest>

/**
 * <summary>Test class holding one slot per stated IconGrid rule.</summary>
 * <remarks>Data driven slots share a table where several cases have the same shape.</remarks>
 */
class TstIconGrid : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>The default icon size is 48 pixels.</summary> */
    void defaultIconSizeIsFortyEight()
    {
        QCOMPARE(IconGrid::defaultIconSize, 48);
    }

    /** <summary>Cell width is the icon size plus padding on both sides, with a floor of 1 on the icon size.</summary> */
    void cellWidthIsIconPlusTwicePadding_data()
    {
        QTest::addColumn<int>("iconSize");
        QTest::addColumn<int>("expected");
        QTest::newRow("default") << 48 << 72;
        QTest::newRow("small") << 16 << 40;
        QTest::newRow("large") << 128 << 152;
        QTest::newRow("one") << 1 << 25;
        QTest::newRow("zero treated as one") << 0 << 25;
        QTest::newRow("negative treated as one") << -40 << 25;
    }
    /** <summary>Checks each row of cellWidthIsIconPlusTwicePadding_data against the rule stated there.</summary> */
    void cellWidthIsIconPlusTwicePadding()
    {
        QFETCH(int, iconSize);
        QFETCH(int, expected);
        QCOMPARE(IconGrid::cellWidth(iconSize), expected);
    }

    /** <summary>Cell height is the icon size plus the label height plus one padding, with a floor of 1 on the icon size.</summary> */
    void cellHeightIsIconPlusLabelPlusPadding_data()
    {
        QTest::addColumn<int>("iconSize");
        QTest::addColumn<int>("expected");
        QTest::newRow("default") << 48 << 96;
        QTest::newRow("small") << 16 << 64;
        QTest::newRow("large") << 128 << 176;
        QTest::newRow("one") << 1 << 49;
        QTest::newRow("zero treated as one") << 0 << 49;
        QTest::newRow("negative treated as one") << -7 << 49;
    }
    /** <summary>Checks each row of cellHeightIsIconPlusLabelPlusPadding_data against the rule stated there.</summary> */
    void cellHeightIsIconPlusLabelPlusPadding()
    {
        QFETCH(int, iconSize);
        QFETCH(int, expected);
        QCOMPARE(IconGrid::cellHeight(iconSize), expected);
    }

    /** <summary>Columns is width divided by cell width, rounded down, and never below 1.</summary> */
    void columnsRoundDownWithFloorOfOne_data()
    {
        QTest::addColumn<int>("width");
        QTest::addColumn<int>("iconSize");
        QTest::addColumn<int>("expected");
        QTest::newRow("exactly one cell") << 72 << 48 << 1;
        QTest::newRow("just under two cells") << 143 << 48 << 1;
        QTest::newRow("exactly two cells") << 144 << 48 << 2;
        QTest::newRow("ten cells") << 720 << 48 << 10;
        QTest::newRow("rounds down") << 719 << 48 << 9;
        QTest::newRow("narrower than a cell") << 40 << 48 << 1;
        QTest::newRow("zero width") << 0 << 48 << 1;
        QTest::newRow("negative width") << -300 << 48 << 1;
        QTest::newRow("small icons") << 200 << 16 << 5;
        QTest::newRow("zero icon size treated as one") << 250 << 0 << 10;
    }
    /** <summary>Checks each row of columnsRoundDownWithFloorOfOne_data against the rule stated there.</summary> */
    void columnsRoundDownWithFloorOfOne()
    {
        QFETCH(int, width);
        QFETCH(int, iconSize);
        QFETCH(int, expected);
        QCOMPARE(IconGrid::columns(width, iconSize), expected);
    }

    /** <summary>Cells fill left to right then top to bottom, each at index modulo or divided by columns times the cell size.</summary> */
    void cellRectPlacesLeftToRightThenTopToBottom_data()
    {
        QTest::addColumn<int>("index");
        QTest::addColumn<int>("width");
        QTest::addColumn<QRect>("expected");
        // Width 216 holds three columns of 72 pixels.
        QTest::newRow("first cell") << 0 << 216 << QRect(0, 0, 72, 96);
        QTest::newRow("second cell") << 1 << 216 << QRect(72, 0, 72, 96);
        QTest::newRow("last of row one") << 2 << 216 << QRect(144, 0, 72, 96);
        QTest::newRow("first of row two") << 3 << 216 << QRect(0, 96, 72, 96);
        QTest::newRow("column two row one") << 5 << 216 << QRect(144, 96, 72, 96);
        QTest::newRow("row three") << 7 << 216 << QRect(72, 192, 72, 96);
    }
    /** <summary>Checks each row of cellRectPlacesLeftToRightThenTopToBottom_data against the rule stated there.</summary> */
    void cellRectPlacesLeftToRightThenTopToBottom()
    {
        QFETCH(int, index);
        QFETCH(int, width);
        QFETCH(QRect, expected);
        QCOMPARE(IconGrid::cellRect(index, width, 48), expected);
    }

    /** <summary>A negative index is treated as 0.</summary> */
    void cellRectNegativeIndexIsZero()
    {
        QCOMPARE(IconGrid::cellRect(-1, 216, 48), IconGrid::cellRect(0, 216, 48));
        QCOMPARE(IconGrid::cellRect(-500, 216, 48), QRect(0, 0, 72, 96));
    }

    /** <summary>In a box narrower than one cell there is one column, so every cell sits at x of 0 and stacks down.</summary> */
    void cellRectNarrowBodyStillHasOneColumn()
    {
        QCOMPARE(IconGrid::cellRect(0, 10, 48), QRect(0, 0, 72, 96));
        QCOMPARE(IconGrid::cellRect(1, 10, 48), QRect(0, 96, 72, 96));
        QCOMPARE(IconGrid::cellRect(4, 10, 48), QRect(0, 384, 72, 96));
    }

    /** <summary>Widening the body reflows the same index onto an earlier row and a later column.</summary> */
    void cellRectReflowsWhenWidthChanges()
    {
        // Index 3 wraps to row two at three columns but sits at column four of row one at four columns.
        QCOMPARE(IconGrid::cellRect(3, 216, 48), QRect(0, 96, 72, 96));
        QCOMPARE(IconGrid::cellRect(3, 288, 48), QRect(216, 0, 72, 96));
        // Narrowing again moves it back.
        QCOMPARE(IconGrid::cellRect(3, 150, 48), QRect(72, 96, 72, 96));
    }

    /** <summary>The cell rect takes its size from the icon size and carries no edge margin.</summary> */
    void cellRectUsesIconSizeAndHasNoMargin()
    {
        const QRect first = IconGrid::cellRect(0, 500, 16);
        QCOMPARE(first.topLeft(), QPoint(0, 0));
        QCOMPARE(first.size(), QSize(IconGrid::cellWidth(16), IconGrid::cellHeight(16)));
        // Width 200 at icon size 16 gives five columns of 40, so index 6 is column one of row two.
        QCOMPARE(IconGrid::cellRect(6, 200, 16), QRect(40, 64, 40, 64));
    }

    /** <summary>The icon size is treated as at least 1 in the cell rect.</summary> */
    void cellRectTreatsIconSizeAsAtLeastOne()
    {
        QCOMPARE(IconGrid::cellRect(0, 100, 0), QRect(0, 0, 25, 49));
        QCOMPARE(IconGrid::cellRect(1, 100, -9), IconGrid::cellRect(1, 100, 1));
    }

    /** <summary>Rows is the count divided by columns, rounded up, and zero for a zero or negative count.</summary> */
    void rowsRoundUpAndZeroForNoFiles_data()
    {
        QTest::addColumn<int>("count");
        QTest::addColumn<int>("width");
        QTest::addColumn<int>("expected");
        // Width 216 is three columns.
        QTest::newRow("zero files") << 0 << 216 << 0;
        QTest::newRow("negative count") << -4 << 216 << 0;
        QTest::newRow("one file") << 1 << 216 << 1;
        QTest::newRow("full row") << 3 << 216 << 1;
        QTest::newRow("one over a row") << 4 << 216 << 2;
        QTest::newRow("exact multiple") << 9 << 216 << 3;
        QTest::newRow("rounds up") << 10 << 216 << 4;
        QTest::newRow("narrow body one column") << 5 << 10 << 5;
        QTest::newRow("wide body one row") << 5 << 2000 << 1;
        QTest::newRow("zero count narrow body") << 0 << 10 << 0;
    }
    /** <summary>Checks each row of rowsRoundUpAndZeroForNoFiles_data against the rule stated there.</summary> */
    void rowsRoundUpAndZeroForNoFiles()
    {
        QFETCH(int, count);
        QFETCH(int, width);
        QFETCH(int, expected);
        QCOMPARE(IconGrid::rows(count, width, 48), expected);
    }

    /** <summary>Content height is rows times the cell height, and zero with no files.</summary> */
    void contentHeightIsRowsTimesCellHeight_data()
    {
        QTest::addColumn<int>("count");
        QTest::addColumn<int>("width");
        QTest::addColumn<int>("iconSize");
        QTest::addColumn<int>("expected");
        QTest::newRow("no files") << 0 << 216 << 48 << 0;
        QTest::newRow("negative count") << -3 << 216 << 48 << 0;
        QTest::newRow("one row") << 3 << 216 << 48 << 96;
        QTest::newRow("two rows") << 4 << 216 << 48 << 192;
        QTest::newRow("narrow body stacks") << 4 << 10 << 48 << 384;
        QTest::newRow("small icons") << 11 << 200 << 16 << 192;
    }
    /** <summary>Checks each row of contentHeightIsRowsTimesCellHeight_data against the rule stated there.</summary> */
    void contentHeightIsRowsTimesCellHeight()
    {
        QFETCH(int, count);
        QFETCH(int, width);
        QFETCH(int, iconSize);
        QFETCH(int, expected);
        QCOMPARE(IconGrid::contentHeight(count, width, iconSize), expected);
    }

    /** <summary>Content height always agrees with rows times cell height across a range of widths.</summary> */
    void contentHeightAgreesWithRowsAcrossWidths()
    {
        for (int width = 0; width <= 800; width += 37) {
            for (int count = 0; count <= 25; ++count) {
                QCOMPARE(IconGrid::contentHeight(count, width, 48),
                         IconGrid::rows(count, width, 48) * IconGrid::cellHeight(48));
            }
        }
    }

    /** <summary>Every cell of a folder lies on or below its predecessor in reading order and inside the content height.</summary> */
    void cellsFitInsideContentHeight()
    {
        const int width = 300;
        const int count = 23;
        const int total = IconGrid::contentHeight(count, width, 48);
        for (int i = 0; i < count; ++i) {
            const QRect cell = IconGrid::cellRect(i, width, 48);
            QVERIFY(cell.bottom() + 1 <= total);
            if (i > 0) {
                const QRect previous = IconGrid::cellRect(i - 1, width, 48);
                QVERIFY(cell.y() > previous.y() || (cell.y() == previous.y() && cell.x() > previous.x()));
            }
        }
    }
};

QTEST_GUILESS_MAIN(TstIconGrid)
#include "tst_icongrid.moc"
