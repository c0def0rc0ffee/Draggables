/**
 * <summary>Implementation of the input region helper.</summary>
 * <remarks>See InputMask.h for why the region matters and why an empty list is ignored.</remarks>
 */
#include "InputMask.h"

#include <QElapsedTimer>
#include <QRectF>

InputMask::InputMask(QObject *parent)
    : QObject(parent)
{
}

void InputMask::setWindow(QQuickWindow *window)
{
    if (m_window == window) {
        return;
    }
    m_window = window;
    m_lastRegion = QRegion();
    Q_EMIT windowChanged();
    apply();
}

void InputMask::setRects(const QVariantList &rects)
{
    if (m_rects == rects) {
        return;
    }
    m_rects = rects;
    Q_EMIT rectsChanged();
    apply();
}

void InputMask::apply()
{
    if (!m_window || m_rects.isEmpty()) {
        return;
    }

    QRegion region;
    for (const QVariant &value : std::as_const(m_rects)) {
        const QRect rect = value.toRectF().toAlignedRect();
        if (rect.isValid()) {
            region += rect;
        }
    }
    if (region.isEmpty() || region == m_lastRegion) {
        return;
    }

    QElapsedTimer timer;
    timer.start();
    m_lastRegion = region;
    m_window->setMask(region);
    m_lastMicros = timer.nsecsElapsed() / 1000;
    m_maxMicros = std::max(m_maxMicros, m_lastMicros);
    m_totalMicros += m_lastMicros;
    ++m_applyCount;
    Q_EMIT applied();
}
