/**
 * <summary>Implementation of the IconGrid layout functions.</summary>
 * <remarks>
 * Everything here is integer arithmetic on the three constants in the
 * header. Guards: an icon size below 1 is raised to 1, a negative index is
 * treated as 0, and a count at or below 0 gives no rows, so no caller can
 * produce a division by zero or a negative rect.
 * </remarks>
 */
#include "IconGrid.h"

#include <algorithm>

namespace IconGrid
{
namespace
{
int safeIcon(int iconSize)
{
    return std::max(1, iconSize);
}
} // namespace

int cellWidth(int iconSize)
{
    return safeIcon(iconSize) + 2 * padding;
}

int cellHeight(int iconSize)
{
    return safeIcon(iconSize) + labelHeight + padding;
}

int columns(int width, int iconSize)
{
    return std::max(1, width / cellWidth(iconSize));
}

QRect cellRect(int index, int width, int iconSize)
{
    const int i = std::max(0, index);
    const int cols = columns(width, iconSize);
    const int w = cellWidth(iconSize);
    const int h = cellHeight(iconSize);
    return QRect((i % cols) * w, (i / cols) * h, w, h);
}

int rows(int count, int width, int iconSize)
{
    if (count <= 0) {
        return 0;
    }
    const int cols = columns(width, iconSize);
    return (count + cols - 1) / cols;
}

int contentHeight(int count, int width, int iconSize)
{
    return rows(count, width, iconSize) * cellHeight(iconSize);
}
} // namespace IconGrid
