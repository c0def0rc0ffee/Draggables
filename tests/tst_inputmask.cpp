/**
 * <summary>Unit tests for InputMask: which region the window is given for a list of rectangles, an empty list above all.</summary>
 * <remarks>
 * Written with the fix of 15/12/2026. Runs on the offscreen platform and reads
 * the mask back from the window; what a compositor does with it is checked at
 * the desk. An empty mask on a window means the whole window takes input, so
 * the tests treat one as the failure.
 * </remarks>
 */
#include "InputMask.h"

#include <QQuickWindow>
#include <QtTest>

/** <summary>Test class for InputMask.</summary> */
class TstInputMask : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>With no boxes from the start, as after a settings file that could not be read, no part of the window takes input.</summary> */
    void noRectsFromTheStartTakesNoInput()
    {
        QQuickWindow window;
        window.resize(800, 600);
        InputMask mask;
        mask.setWindow(&window);
        mask.setRects({});
        QVERIFY(!window.mask().isEmpty());
        QVERIFY(!window.mask().intersects(QRect(0, 0, 800, 600)));
    }

    /** <summary>Removing the last box gives its place back to the desktop.</summary> */
    void lastRectRemovedTakesNoInput()
    {
        QQuickWindow window;
        window.resize(800, 600);
        InputMask mask;
        mask.setWindow(&window);
        mask.setRects({QRectF(10, 10, 100, 100)});
        QCOMPARE(window.mask(), QRegion(10, 10, 100, 100));
        mask.setRects({});
        QVERIFY(!window.mask().isEmpty());
        QVERIFY(!window.mask().intersects(QRect(0, 0, 800, 600)));
    }

    /** <summary>A box added after there were none takes input again, and only where it is.</summary> */
    void rectAfterNoneIsApplied()
    {
        QQuickWindow window;
        window.resize(800, 600);
        InputMask mask;
        mask.setWindow(&window);
        mask.setRects({});
        mask.setRects({QRectF(20, 30, 40, 50)});
        QCOMPARE(window.mask(), QRegion(20, 30, 40, 50));
    }
};

QTEST_MAIN(TstInputMask)
#include "tst_inputmask.moc"
