/**
 * <summary>
 * Tells a double click on the tray entry from a single one, from the
 * activate messages Plasma's tray sends, one per left click.
 * </summary>
 * <remarks>
 * PLAN.md section 14.2a. The tray protocol has no double click of its own,
 * so two clicks within the double click time are taken as one double click.
 * A single click is only reported once that time has passed with no second
 * click, which is why the settings window opens a moment after a click. A
 * third click after a double click starts afresh. Kept apart from
 * TrayEntry, with no tray or bus, so tests/tst_trayclicks can drive it.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QTimer>

/**
 * <summary>Turns clicks into single and double clicks.</summary>
 */
class TrayClicks : public QObject
{
    Q_OBJECT

public:
    /**
     * <summary>Starts with the desktop's own double click time.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit TrayClicks(QObject *parent = nullptr);

    /**
     * <summary>Sets how long a second click may follow the first and still make a double click.</summary>
     * <param name="ms">Milliseconds; values below 1 are taken as 1. For the tests, which cannot wait on the desktop's setting.</param>
     */
    void setInterval(int ms);

    /** <summary>How long a second click may follow the first, in milliseconds.</summary> */
    int interval() const { return m_timer.interval(); }

public Q_SLOTS:
    /** <summary>One click arrived: the first of a pair waits, the second makes a double click at once.</summary> */
    void click();

Q_SIGNALS:
    /** <summary>A click that no second click followed within the interval.</summary> */
    void singleClicked();
    /** <summary>Two clicks within the interval.</summary> */
    void doubleClicked();

private:
    QTimer m_timer;
};
