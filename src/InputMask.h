/**
 * <summary>
 * Cuts the surface's input region down to a list of rectangles, so the
 * transparent part of the full screen layer surface lets clicks through to
 * the desktop behind it.
 * </summary>
 * <remarks>
 * On Wayland a window's mask becomes the surface's input region. The
 * Draggables surface covers the whole screen (PLAN.md section 5.2), and
 * without this every click between the boxes would be swallowed and Plasma's
 * own desktop would be unreachable. The mask is only sent to the compositor
 * when the region really changes, and each send is counted and timed so its
 * cost is measured, not assumed (PLAN.md section 7: measured and logged,
 * never asserted). Phase 0 proved the pattern on this desktop; this is the
 * product's copy with the timing added.
 * </remarks>
 */
#pragma once

#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QRegion>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

/**
 * <summary>QML element that keeps one window's input region equal to a list of rectangles.</summary>
 * <remarks>
 * Rectangles are in window coordinates and are rounded outwards to whole
 * pixels. An empty list, or one with no usable rectangle, means no part of
 * the window takes input. It is sent as one pixel off screen, because an
 * empty mask would mean the whole window takes input; so the desktop stays
 * reachable with no boxes, at the start or once the last is removed. The timings are the
 * cost of the setMask call itself in this process; what the compositor does
 * afterwards is not visible from here.
 * </remarks>
 */
class InputMask : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>The window whose input region is managed.</summary> */
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY windowChanged)
    /** <summary>Rectangles, in window coordinates, that should take pointer input. Empty means none of the window does.</summary> */
    Q_PROPERTY(QVariantList rects READ rects WRITE setRects NOTIFY rectsChanged)
    /** <summary>How many times a mask has been sent to the compositor since start.</summary> */
    Q_PROPERTY(int applyCount READ applyCount NOTIFY applied)
    /** <summary>Microseconds the most recent send took.</summary> */
    Q_PROPERTY(qint64 lastApplyMicros READ lastApplyMicros NOTIFY applied)
    /** <summary>Microseconds the slowest send so far took.</summary> */
    Q_PROPERTY(qint64 maxApplyMicros READ maxApplyMicros NOTIFY applied)
    /** <summary>Microseconds all sends have taken together, for an average.</summary> */
    Q_PROPERTY(qint64 totalApplyMicros READ totalApplyMicros NOTIFY applied)

public:
    /**
     * <summary>Creates a mask that does nothing until it has a window; with a window and no rectangles, no part of it takes input.</summary>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit InputMask(QObject *parent = nullptr);

    QQuickWindow *window() const { return m_window; }
    /**
     * <summary>Changes the managed window and applies the current rectangles to it at once.</summary>
     * <param name="window">The new window, or null to stop managing one.</param>
     * <remarks>Forgets the last region sent, so the new window always gets a mask even if the rectangles are unchanged.</remarks>
     */
    void setWindow(QQuickWindow *window);

    QVariantList rects() const { return m_rects; }
    /**
     * <summary>Replaces the rectangles and applies them at once.</summary>
     * <param name="rects">QRectF values in window coordinates. Anything else in the list is ignored.</param>
     */
    void setRects(const QVariantList &rects);

    int applyCount() const { return m_applyCount; }
    qint64 lastApplyMicros() const { return m_lastMicros; }
    qint64 maxApplyMicros() const { return m_maxMicros; }
    qint64 totalApplyMicros() const { return m_totalMicros; }

Q_SIGNALS:
    /** <summary>The managed window was replaced.</summary> */
    void windowChanged();
    /** <summary>The list of rectangles was replaced. Not a sign that the compositor was told; see applied.</summary> */
    void rectsChanged();
    /** <summary>A mask really was sent to the compositor, and the counters and timings moved.</summary> */
    void applied();

private:
    /** <summary>Builds the region and sets it on the window if it differs from the last one sent.</summary> */
    void apply();

    QPointer<QQuickWindow> m_window;
    QVariantList m_rects;
    QRegion m_lastRegion;
    int m_applyCount = 0;
    qint64 m_lastMicros = 0;
    qint64 m_maxMicros = 0;
    qint64 m_totalMicros = 0;
};
