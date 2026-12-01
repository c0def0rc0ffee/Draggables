/**
 * <summary>
 * Lays out file icons in a box body: box width and icon size in, cell
 * positions out. Pure functions with no state, so the layout can be tested
 * without a window and the QML only draws what it is told.
 * </summary>
 * <remarks>
 * A cell is the icon plus its label, with padding around both. Cells are
 * laid left to right, then top to bottom, left aligned, so a box that is
 * widened simply fits more cells per row and reflows. There is always at
 * least one column, even in a box narrower than one cell, so a file is never
 * unreachable; that cell then overflows the box and is clipped by the body.
 * Sizes are whole pixels throughout. PLAN.md section 5.3 names the cell
 * size as the smallest a box body may be.
 * </remarks>
 */
#pragma once

#include <QRect>

namespace IconGrid
{
/** <summary>Space around the icon on each side, and between the label and the next row, in pixels.</summary> */
inline constexpr int padding = 12;
/** <summary>Height reserved under the icon for its name, two lines of text, in pixels.</summary> */
inline constexpr int labelHeight = 36;
/** <summary>Icon size used until the settings file carries one (PLAN.md phase 4).</summary> */
inline constexpr int defaultIconSize = 48;

/**
 * <summary>Width of one cell: the icon plus padding on both sides.</summary>
 * <param name="iconSize">Icon size in pixels, treated as at least 1.</param>
 * <returns>iconSize plus twice the padding.</returns>
 */
int cellWidth(int iconSize);

/**
 * <summary>Height of one cell: the icon, the label under it, and one padding below.</summary>
 * <param name="iconSize">Icon size in pixels, treated as at least 1.</param>
 * <returns>iconSize plus labelHeight plus padding.</returns>
 */
int cellHeight(int iconSize);

/**
 * <summary>How many cells fit across a body of the given width.</summary>
 * <param name="width">Inner width of the box body in pixels.</param>
 * <param name="iconSize">Icon size in pixels.</param>
 * <returns>width divided by cellWidth, rounded down, and never less than 1.</returns>
 */
int columns(int width, int iconSize);

/**
 * <summary>Where the cell for one file sits, in body coordinates.</summary>
 * <param name="index">Zero based position of the file in the folder's sorted list. Negative is treated as 0.</param>
 * <param name="width">Inner width of the box body in pixels.</param>
 * <param name="iconSize">Icon size in pixels.</param>
 * <returns>
 * A rect of cellWidth by cellHeight whose column is index modulo columns and
 * whose row is index divided by columns, each multiplied by the cell size.
 * The origin is the body's top left; no margin is added at the edges.
 * </returns>
 */
QRect cellRect(int index, int width, int iconSize);

/**
 * <summary>How many rows a given number of files needs at this width.</summary>
 * <param name="count">Number of files. Zero or negative gives zero rows.</param>
 * <param name="width">Inner width of the box body in pixels.</param>
 * <param name="iconSize">Icon size in pixels.</param>
 * <returns>count divided by columns, rounded up.</returns>
 */
int rows(int count, int width, int iconSize);

/**
 * <summary>Total height the cells occupy, for a scrolling body.</summary>
 * <param name="count">Number of files.</param>
 * <param name="width">Inner width of the box body in pixels.</param>
 * <param name="iconSize">Icon size in pixels.</param>
 * <returns>rows multiplied by cellHeight; zero when there are no files.</returns>
 */
int contentHeight(int count, int width, int iconSize);
} // namespace IconGrid
