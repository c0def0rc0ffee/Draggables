/**
 * <summary>TrayClicks: a single shot timer that a second click cuts short; the contract is in TrayClicks.h.</summary>
 */
#include "TrayClicks.h"

#include <QGuiApplication>
#include <QStyleHints>

#include <algorithm>

TrayClicks::TrayClicks(QObject *parent)
    : QObject(parent)
{
    m_timer.setSingleShot(true);
    setInterval(QGuiApplication::styleHints()->mouseDoubleClickInterval());
    connect(&m_timer, &QTimer::timeout, this, &TrayClicks::singleClicked);
}

void TrayClicks::setInterval(int ms)
{
    m_timer.setInterval(std::max(1, ms));
}

void TrayClicks::click()
{
    if (m_timer.isActive()) {
        m_timer.stop();
        Q_EMIT doubleClicked();
        return;
    }
    m_timer.start();
}
