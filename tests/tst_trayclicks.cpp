/**
 * <summary>Tests for TrayClicks: single and double clicks told apart by time.</summary>
 * <remarks>PLAN.md section 14.2a. Written by the implementer, not from the spec alone. Runs on the offscreen platform with a short interval, so no tray, bus or desktop setting is needed.</remarks>
 */
#include "TrayClicks.h"

#include <QSignalSpy>
#include <QTest>

/**
 * <summary>The test class.</summary>
 */
class TestTrayClicks : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>One click is reported as single only after the interval, never as double.</summary> */
    void oneClickIsSingleAfterTheInterval()
    {
        TrayClicks clicks;
        clicks.setInterval(50);
        QSignalSpy single(&clicks, &TrayClicks::singleClicked);
        QSignalSpy twice(&clicks, &TrayClicks::doubleClicked);
        clicks.click();
        QCOMPARE(single.count(), 0);
        QTRY_COMPARE(single.count(), 1);
        QTest::qWait(100);
        QCOMPARE(single.count(), 1);
        QCOMPARE(twice.count(), 0);
    }

    /** <summary>Two clicks within the interval make one double click at once and no single click.</summary> */
    void twoQuickClicksAreDouble()
    {
        TrayClicks clicks;
        clicks.setInterval(200);
        QSignalSpy single(&clicks, &TrayClicks::singleClicked);
        QSignalSpy twice(&clicks, &TrayClicks::doubleClicked);
        clicks.click();
        clicks.click();
        QCOMPARE(twice.count(), 1);
        QTest::qWait(300);
        QCOMPARE(single.count(), 0);
        QCOMPARE(twice.count(), 1);
    }

    /** <summary>Two clicks further apart than the interval are two single clicks.</summary> */
    void slowClicksAreTwoSingles()
    {
        TrayClicks clicks;
        clicks.setInterval(30);
        QSignalSpy single(&clicks, &TrayClicks::singleClicked);
        QSignalSpy twice(&clicks, &TrayClicks::doubleClicked);
        clicks.click();
        QTRY_COMPARE(single.count(), 1);
        clicks.click();
        QTRY_COMPARE(single.count(), 2);
        QCOMPARE(twice.count(), 0);
    }

    /** <summary>A third quick click after a double click starts afresh: it waits, then is single.</summary> */
    void thirdClickStartsAfresh()
    {
        TrayClicks clicks;
        clicks.setInterval(100);
        QSignalSpy single(&clicks, &TrayClicks::singleClicked);
        QSignalSpy twice(&clicks, &TrayClicks::doubleClicked);
        clicks.click();
        clicks.click();
        clicks.click();
        QCOMPARE(twice.count(), 1);
        QCOMPARE(single.count(), 0);
        QTRY_COMPARE(single.count(), 1);
        QCOMPARE(twice.count(), 1);
    }

    /** <summary>An interval below 1 is taken as 1, and a default instance takes a positive interval from the desktop.</summary> */
    void intervalIsAtLeastOne()
    {
        TrayClicks clicks;
        QVERIFY(clicks.interval() > 0);
        clicks.setInterval(0);
        QCOMPARE(clicks.interval(), 1);
        clicks.setInterval(-5);
        QCOMPARE(clicks.interval(), 1);
    }
};

QTEST_MAIN(TestTrayClicks)
#include "tst_trayclicks.moc"
