/**
 * <summary>
 * Cuts a window's input region down to a list of rectangles, so the
 * transparent part of the full screen surface lets clicks through to the
 * desktop behind it.
 * </summary>
 * <remarks>
 * On Wayland a window's mask becomes the surface's input region. The
 * Draggables surface covers the whole screen (PLAN.md section 5.2), and
 * without this every click between the boxes would be swallowed and Plasma's
 * own desktop would be unreachable. The mask is only sent to the compositor
 * when the region really changes, and the number of times that happened is
 * counted so its cost can be measured, not assumed. Phase 0 copy of the
 * pattern proven in Wobbledock; the product's own version lands in src/ with
 * phase 1.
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
 * pixels. An empty list is treated as "not ready yet" and changes nothing:
 * an empty mask would mean the whole window takes input, the opposite of
 * what an empty list suggests. Hiding every box therefore needs a one pixel
 * rectangle off screen, not an empty list; phase 1 decides how to do that.
 * </remarks>
 */
class InputMask : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    /** <summary>The window whose input region is managed.</summary> */
    Q_PROPERTY(QQuickWindow *window READ window WRITE setWindow NOTIFY windowChanged)
    /** <summary>Rectangles, in window coordinates, that should take pointer input.</summary> */
    Q_PROPERTY(QVariantList rects READ rects WRITE setRects NOTIFY rectsChanged)
    /** <summary>How many times a mask has been sent to the compositor since start, for the report.</summary> */
    Q_PROPERTY(int applyCount READ applyCount NOTIFY applied)

public:
    /**
     * <summary>Creates a mask that does nothing until it has a window and at least one rectangle.</summary>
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

    /**
     * <summary>How many masks this object has sent to the compositor.</summary>
     * <returns>A running total since construction.</returns>
     */
    int applyCount() const { return m_applyCount; }

Q_SIGNALS:
    /** <summary>The managed window was replaced.</summary> */
    void windowChanged();
    /** <summary>The list of rectangles was replaced. Not a sign that the compositor was told; see applied.</summary> */
    void rectsChanged();
    /** <summary>A mask really was sent to the compositor.</summary> */
    void applied();

private:
    /** <summary>Builds the region and sets it on the window if it differs from the last one sent.</summary> */
    void apply();

    QPointer<QQuickWindow> m_window;
    QVariantList m_rects;
    QRegion m_lastRegion;
    int m_applyCount = 0;
};
