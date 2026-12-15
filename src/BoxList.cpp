/**
 * <summary>Implementation of BoxList and BoxListModel.</summary>
 * <remarks>
 * Three clamps, used in different mixes: a size clamp (minimum up, screen
 * size down), a position clamp that keeps minimumWidth by the box's title
 * bar height (its own, or the list's default: milestone 6) of the title bar on screen so every box has the same grab target however wide
 * it is (the top strip, or the bottom strip for a box with its title at the
 * bottom), and an edge cut that stops the far edges at the screen from the
 * box's own top left. add uses size then position, move position only,
 * resize size, cut, then position, setRect size then position, and a screen
 * change position then cut.
 * The model emits dataChanged without a role list for geometry changes,
 * which is cheaper for QML than working out which roles moved and costs
 * nothing measurable at the sizes a desktop holds; rename, set folder and
 * the look changes, which move no geometry, name their own roles (TitleRole,
 * FolderRole, the ten drawn look roles) so the input region is not rebuilt.
 * </remarks>
 */
#include "BoxList.h"

#include "IconGrid.h"

#include <QRegularExpression>

#include <algorithm>
#include <cmath>

// Appearance

bool Appearance::isEmpty() const
{
    return bodyColour.isEmpty() && bodyOpacity < 0 && titleColour.isEmpty() && titleOpacity < 0 && fontFamily.isEmpty() && fontSize <= 0
        && fontBold < 0 && borderColour.isEmpty() && borderOpacity < 0 && borderWidth < 0 && titleHeight <= 0;
}

Appearance Appearance::resolved(const Appearance &fallback) const
{
    Appearance r = *this;
    if (r.bodyColour.isEmpty()) {
        r.bodyColour = fallback.bodyColour;
    }
    if (r.bodyOpacity < 0) {
        r.bodyOpacity = fallback.bodyOpacity;
    }
    if (r.titleColour.isEmpty()) {
        r.titleColour = fallback.titleColour;
    }
    if (r.titleOpacity < 0) {
        r.titleOpacity = fallback.titleOpacity;
    }
    if (r.fontFamily.isEmpty()) {
        r.fontFamily = fallback.fontFamily;
    }
    if (r.fontFamily == systemFont()) {
        r.fontFamily.clear();
    }
    if (r.fontSize <= 0) {
        r.fontSize = fallback.fontSize;
    }
    if (r.fontBold < 0) {
        r.fontBold = fallback.fontBold;
    }
    if (r.borderColour.isEmpty()) {
        r.borderColour = fallback.borderColour;
    }
    if (r.borderOpacity < 0) {
        r.borderOpacity = fallback.borderOpacity;
    }
    if (r.borderWidth < 0) {
        r.borderWidth = fallback.borderWidth;
    }
    if (r.titleHeight <= 0) {
        r.titleHeight = fallback.titleHeight;
    }
    return r;
}

Appearance Appearance::systemDefaults()
{
    Appearance a;
    a.bodyColour = QStringLiteral("#14171f");
    a.bodyOpacity = 0.55;
    a.titleColour = QStringLiteral("#292e38");
    a.titleOpacity = 0.85;
    a.fontFamily = QString();
    a.fontSize = 10;
    a.fontBold = 1;
    a.borderColour = QStringLiteral("#ffffff");
    a.borderOpacity = 0.18;
    a.borderWidth = 1;
    a.titleHeight = 32;
    return a;
}

QVariantMap Appearance::toMap() const
{
    QVariantMap m;
    if (!bodyColour.isEmpty()) {
        m.insert(QStringLiteral("bodyColour"), bodyColour);
    }
    if (bodyOpacity >= 0) {
        m.insert(QStringLiteral("bodyOpacity"), bodyOpacity);
    }
    if (!titleColour.isEmpty()) {
        m.insert(QStringLiteral("titleColour"), titleColour);
    }
    if (titleOpacity >= 0) {
        m.insert(QStringLiteral("titleOpacity"), titleOpacity);
    }
    if (!fontFamily.isEmpty()) {
        m.insert(QStringLiteral("fontFamily"), fontFamily);
    }
    if (fontSize > 0) {
        m.insert(QStringLiteral("fontSize"), fontSize);
    }
    if (fontBold >= 0) {
        m.insert(QStringLiteral("fontBold"), fontBold == 1);
    }
    if (!borderColour.isEmpty()) {
        m.insert(QStringLiteral("borderColour"), borderColour);
    }
    if (borderOpacity >= 0) {
        m.insert(QStringLiteral("borderOpacity"), borderOpacity);
    }
    if (borderWidth >= 0) {
        m.insert(QStringLiteral("borderWidth"), borderWidth);
    }
    if (titleHeight > 0) {
        m.insert(QStringLiteral("titleHeight"), titleHeight);
    }
    return m;
}

Appearance Appearance::fromMap(const QVariantMap &map)
{
    Appearance a;
    static const QRegularExpression colourForm(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    const auto str = [&map](const QString &key) {
        const QVariant v = map.value(key);
        return v.typeId() == QMetaType::QString ? v.toString().trimmed() : QString();
    };
    const auto colour = [&str](const QString &key) {
        const QString t = str(key);
        return colourForm.match(t).hasMatch() ? t : QString();
    };
    const auto num = [&map](const QString &key, double &out) {
        const QVariant v = map.value(key);
        if (v.isValid() && v.canConvert<double>() && v.typeId() != QMetaType::QString && v.typeId() != QMetaType::Bool) {
            out = v.toDouble();
        }
    };
    const auto opacity = [&num](const QString &key, double &field) {
        double v = -1;
        num(key, v);
        if (v >= 0 && v <= 1) {
            field = v;
        }
    };
    a.bodyColour = colour(QStringLiteral("bodyColour"));
    a.titleColour = colour(QStringLiteral("titleColour"));
    a.borderColour = colour(QStringLiteral("borderColour"));
    opacity(QStringLiteral("borderOpacity"), a.borderOpacity);
    // A whole number within its range, or the field stays unset.
    const auto whole = [&num](const QString &key, int low, int high, int &field) {
        double v = -1;
        num(key, v);
        if (v >= low && v <= high && v == std::floor(v)) {
            field = int(v);
        }
    };
    whole(QStringLiteral("borderWidth"), 0, 8, a.borderWidth);
    whole(QStringLiteral("titleHeight"), 24, 96, a.titleHeight);
    a.fontFamily = str(QStringLiteral("fontFamily"));
    opacity(QStringLiteral("bodyOpacity"), a.bodyOpacity);
    opacity(QStringLiteral("titleOpacity"), a.titleOpacity);
    double size = 0;
    num(QStringLiteral("fontSize"), size);
    if (size >= 6 && size <= 72 && size == std::floor(size)) {
        a.fontSize = int(size);
    }
    const QVariant bold = map.value(QStringLiteral("fontBold"));
    if (bold.typeId() == QMetaType::Bool) {
        a.fontBold = bold.toBool() ? 1 : 0;
    }
    return a;
}

BoxList::BoxList(QSize screenSize, int iconSize)
    : m_screenSize(std::max(1, screenSize.width()), std::max(1, screenSize.height()))
    , m_iconSize(iconSize > 0 ? iconSize : IconGrid::defaultIconSize)
{
}

int BoxList::minimumWidth() const
{
    return IconGrid::cellWidth(m_iconSize);
}

int BoxList::minimumHeight() const
{
    return m_defaultTitleHeight + IconGrid::cellHeight(m_iconSize);
}

int BoxList::minimumHeightFor(const Box &box) const
{
    return titleHeight(box) + IconGrid::cellHeight(m_iconSize);
}

int BoxList::titleHeight(const Box &box) const
{
    // A look read from the file or a map is already within range; the clamp
    // keeps a hand built Box from breaking the geometry.
    return box.look.titleHeight > 0 ? std::clamp(box.look.titleHeight, int(minimumTitleHeight), int(maximumTitleHeight)) : m_defaultTitleHeight;
}

void BoxList::setDefaultTitleHeight(int px)
{
    m_defaultTitleHeight = std::clamp(px, int(minimumTitleHeight), int(maximumTitleHeight));
    for (Box &b : m_boxes) {
        if (b.look.titleHeight <= 0) {
            refit(b);
        }
    }
}

void BoxList::refit(Box &box)
{
    const int th = titleHeight(box);
    box.rect = clampedPosition(QRect(box.rect.topLeft(), clampedSize(box.rect.size(), th)), box.titleAtBottom, th);
}

int BoxList::indexOf(int id) const
{
    for (int i = 0; i < m_boxes.size(); ++i) {
        if (m_boxes.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

Box BoxList::box(int id) const
{
    const int i = indexOf(id);
    return i < 0 ? Box{} : m_boxes.at(i);
}

Box *BoxList::find(int id)
{
    const int i = indexOf(id);
    return i < 0 ? nullptr : &m_boxes[i];
}

QSize BoxList::clampedSize(QSize size, int th) const
{
    const int minH = th + IconGrid::cellHeight(m_iconSize);
    const int w = std::clamp(size.width(), minimumWidth(), std::max(minimumWidth(), m_screenSize.width()));
    // On a screen shorter than the minimum the screen wins (PLAN.md section 15.6).
    const int h = std::min(std::max(size.height(), minH), m_screenSize.height());
    return QSize(w, h);
}

/**
 * <summary>Clamps a value between two limits that may cross.</summary>
 * <param name="value">The value to clamp.</param>
 * <param name="low">The lower limit, which wins when the two cross.</param>
 * <param name="high">The upper limit.</param>
 * <returns>The value held within low and high, or low when high is below it.</returns>
 * <remarks>
 * std::clamp is undefined when its upper limit is below its lower one, and a
 * debug build stops on it. The limits in clampedPosition cross on a screen
 * narrower or shorter than the part of a box that must stay on it, so they
 * go through here instead.
 * </remarks>
 */
static int clampLowWins(int value, int low, int high)
{
    return std::clamp(value, low, std::max(low, high));
}

QRect BoxList::clampedPosition(QRect rect, bool titleAtBottom, int th) const
{
    // At least minimumWidth by th (the box's title bar height) stays on
    // screen, whatever the box's own size. With the title at the bottom it
    // is the bottom strip that must stay within the screen. On a screen too
    // small for that, the box goes to the top left (clampLowWins).
    const int x = clampLowWins(rect.x(), minimumWidth() - rect.width(), m_screenSize.width() - minimumWidth());
    const int y = titleAtBottom
        ? clampLowWins(rect.y(), th - rect.height(), m_screenSize.height() - rect.height())
        : clampLowWins(rect.y(), 0, m_screenSize.height() - th);
    return QRect(QPoint(x, y), rect.size());
}

QRect BoxList::cutToScreen(QRect rect, int th) const
{
    // The far edges stop at the screen, measured from the box's own top
    // left, but never below the minimum: a box dragged mostly off screen
    // keeps its minimum size and overhangs instead.
    const int w = std::max(minimumWidth(), std::min(rect.width(), m_screenSize.width() - rect.x()));
    // Never taller than the screen, which only bites on a screen shorter
    // than the minimum: clampedSize has already capped every box at it.
    const int h = std::min(m_screenSize.height(), std::max(th + IconGrid::cellHeight(m_iconSize), std::min(rect.height(), m_screenSize.height() - rect.y())));
    return QRect(rect.topLeft(), QSize(w, h));
}

Box BoxList::add(const QString &folder, const QString &title, const QRect &wanted)
{
    Box box;
    box.id = m_nextId++;
    box.folder = folder;
    box.title = title;
    box.rect = clampedPosition(QRect(wanted.topLeft(), clampedSize(wanted.size(), m_defaultTitleHeight)), false, m_defaultTitleHeight);
    m_boxes.append(box);
    return box;
}

bool BoxList::remove(int id)
{
    const int i = indexOf(id);
    if (i < 0) {
        return false;
    }
    m_boxes.removeAt(i);
    return true;
}

bool BoxList::rename(int id, const QString &title)
{
    Box *b = find(id);
    if (!b) {
        return false;
    }
    b->title = title;
    return true;
}

bool BoxList::setFolder(int id, const QString &folder)
{
    Box *b = find(id);
    if (!b) {
        return false;
    }
    b->folder = folder;
    return true;
}

void BoxList::replaceAll(const QList<Box> &boxes)
{
    // Clamped once, with the box's own title position, so a saved box that
    // overhangs the top edge with its title at the bottom is restored where
    // it was rather than pushed down by the top title rule first.
    m_boxes.clear();
    for (const Box &b : boxes) {
        Box box;
        box.id = m_nextId++;
        box.folder = b.folder;
        box.title = b.title;
        box.rolled = b.rolled;
        box.titleAtBottom = b.titleAtBottom;
        box.look = b.look;
        const int th = titleHeight(box);
        box.rect = clampedPosition(QRect(b.rect.topLeft(), clampedSize(b.rect.size(), th)), b.titleAtBottom, th);
        m_boxes.append(box);
    }
}

bool BoxList::setRect(int id, const QRect &wanted)
{
    Box *b = find(id);
    if (!b) {
        return false;
    }
    const int th = titleHeight(*b);
    b->rect = clampedPosition(QRect(wanted.topLeft(), clampedSize(wanted.size(), th)), b->titleAtBottom, th);
    return true;
}

bool BoxList::setLook(int id, const Appearance &look)
{
    Box *b = find(id);
    if (!b) {
        return false;
    }
    b->look = look;
    refit(*b);
    return true;
}

bool BoxList::setTitleAtBottom(int id, bool atBottom)
{
    Box *b = find(id);
    if (!b) {
        return false;
    }
    b->titleAtBottom = atBottom;
    b->rect = clampedPosition(b->rect, atBottom, titleHeight(*b));
    return true;
}

bool BoxList::move(int id, const QPoint &topLeft)
{
    Box *b = find(id);
    if (!b) {
        return false;
    }
    b->rect = clampedPosition(QRect(topLeft, b->rect.size()), b->titleAtBottom, titleHeight(*b));
    return true;
}

bool BoxList::resize(int id, const QSize &size)
{
    Box *b = find(id);
    if (!b) {
        return false;
    }
    const int th = titleHeight(*b);
    b->rect = clampedPosition(cutToScreen(QRect(b->rect.topLeft(), clampedSize(size, th)), th), b->titleAtBottom, th);
    return true;
}

bool BoxList::setRolled(int id, bool rolled)
{
    Box *b = find(id);
    if (!b) {
        return false;
    }
    b->rolled = rolled;
    return true;
}

bool BoxList::raise(int id)
{
    const int i = indexOf(id);
    if (i < 0) {
        return false;
    }
    if (i != m_boxes.size() - 1) {
        m_boxes.move(i, m_boxes.size() - 1);
    }
    return true;
}

void BoxList::setScreenSize(QSize screenSize)
{
    const QSize old = m_screenSize;
    m_screenSize = QSize(std::max(1, screenSize.width()), std::max(1, screenSize.height()));
    const double sx = double(m_screenSize.width()) / old.width();
    const double sy = double(m_screenSize.height()) / old.height();
    for (Box &b : m_boxes) {
        const QPoint scaled(int(std::lround(b.rect.x() * sx)), int(std::lround(b.rect.y() * sy)));
        // The size cap first: a box with its title at the bottom may overhang
        // the top, where cutToScreen (which trims from the top left) would
        // leave it taller than the new screen.
        const int th = titleHeight(b);
        b.rect = cutToScreen(clampedPosition(QRect(scaled, clampedSize(b.rect.size(), th)), b.titleAtBottom, th), th);
    }
}

QRect BoxList::visibleRect(const Box &box, int titleHeight)
{
    return box.rolled ? titleBarRect(box, titleHeight) : box.rect;
}

QRect BoxList::titleBarRect(const Box &box, int titleHeight)
{
    const int y = box.titleAtBottom ? box.rect.y() + box.rect.height() - titleHeight : box.rect.y();
    return QRect(box.rect.x(), y, box.rect.width(), titleHeight);
}

// BoxListModel

BoxListModel::BoxListModel(BoxList list, int iconSize, QObject *parent)
    : QAbstractListModel(parent)
    , m_list(std::move(list))
    , m_iconSize(iconSize)
{
}

int BoxListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_list.count();
}

QVariant BoxListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_list.count()) {
        return {};
    }
    const Box &b = m_list.boxes().at(index.row());
    switch (role) {
    case BoxIdRole:
        return b.id;
    case FolderRole:
        return b.folder;
    case TitleRole:
        return b.title;
    case XRole:
        return b.rect.x();
    case YRole:
        return b.rect.y();
    case WidthRole:
        return b.rect.width();
    case HeightRole:
        return b.rect.height();
    case RolledRole:
        return b.rolled;
    case VisibleHeightRole:
        return BoxList::visibleRect(b, m_list.titleHeight(b)).height();
    case TitleAtBottomRole:
        return b.titleAtBottom;
    case BodyColourRole:
        return b.look.resolved(m_defaults).bodyColour;
    case BodyOpacityRole:
        return b.look.resolved(m_defaults).bodyOpacity;
    case TitleColourRole:
        return b.look.resolved(m_defaults).titleColour;
    case TitleOpacityRole:
        return b.look.resolved(m_defaults).titleOpacity;
    case FontFamilyRole:
        return b.look.resolved(m_defaults).fontFamily;
    case FontSizeRole:
        return b.look.resolved(m_defaults).fontSize;
    case FontBoldRole:
        return b.look.resolved(m_defaults).fontBold == 1;
    case BorderColourRole:
        return b.look.resolved(m_defaults).borderColour;
    case BorderOpacityRole:
        return b.look.resolved(m_defaults).borderOpacity;
    case BorderWidthRole:
        return b.look.resolved(m_defaults).borderWidth;
    case TitleHeightRole:
        return m_list.titleHeight(b);
    case MinimumHeightRole:
        return m_list.minimumHeightFor(b);
    default:
        return {};
    }
}

QHash<int, QByteArray> BoxListModel::roleNames() const
{
    return {
        {BoxIdRole, "boxId"},
        {FolderRole, "folder"},
        {TitleRole, "title"},
        {XRole, "boxX"},
        {YRole, "boxY"},
        {WidthRole, "boxWidth"},
        {HeightRole, "boxHeight"},
        {RolledRole, "rolled"},
        {VisibleHeightRole, "visibleHeight"},
        {TitleAtBottomRole, "titleAtBottom"},
        {BodyColourRole, "bodyColour"},
        {BodyOpacityRole, "bodyOpacity"},
        {TitleColourRole, "titleColour"},
        {TitleOpacityRole, "titleOpacity"},
        {FontFamilyRole, "fontFamily"},
        {FontSizeRole, "fontSize"},
        {FontBoldRole, "fontBold"},
        {BorderColourRole, "borderColour"},
        {BorderOpacityRole, "borderOpacity"},
        {BorderWidthRole, "borderWidth"},
        {TitleHeightRole, "titleHeight"},
        {MinimumHeightRole, "minimumHeight"},
    };
}

int BoxListModel::add(const QString &folder, const QString &title, int x, int y, int width, int height)
{
    const int row = m_list.count();
    beginInsertRows(QModelIndex(), row, row);
    const Box b = m_list.add(folder, title, QRect(x, y, width, height));
    endInsertRows();
    Q_EMIT countChanged();
    Q_EMIT rectsChanged();
    return b.id;
}

bool BoxListModel::remove(int id)
{
    const int row = m_list.indexOf(id);
    if (row < 0) {
        return false;
    }
    beginRemoveRows(QModelIndex(), row, row);
    m_list.remove(id);
    endRemoveRows();
    Q_EMIT countChanged();
    Q_EMIT rectsChanged();
    return true;
}

bool BoxListModel::rename(int id, const QString &title)
{
    if (!m_list.rename(id, title)) {
        return false;
    }
    const int row = m_list.indexOf(id);
    Q_EMIT dataChanged(index(row), index(row), {TitleRole});
    Q_EMIT titlesChanged();
    return true;
}

bool BoxListModel::setFolder(int id, const QString &folder)
{
    if (!m_list.setFolder(id, folder)) {
        return false;
    }
    const int row = m_list.indexOf(id);
    Q_EMIT dataChanged(index(row), index(row), {FolderRole});
    Q_EMIT foldersChanged();
    return true;
}

void BoxListModel::replaceAll(const QList<Box> &boxes)
{
    beginResetModel();
    m_list.replaceAll(boxes);
    endResetModel();
    Q_EMIT countChanged();
    Q_EMIT rectsChanged();
}

bool BoxListModel::move(int id, int x, int y)
{
    if (!m_list.move(id, QPoint(x, y))) {
        return false;
    }
    rowChanged(id);
    return true;
}

bool BoxListModel::resize(int id, int width, int height)
{
    if (!m_list.resize(id, QSize(width, height))) {
        return false;
    }
    rowChanged(id);
    return true;
}

bool BoxListModel::setRect(int id, int x, int y, int width, int height)
{
    if (!m_list.setRect(id, QRect(x, y, width, height))) {
        return false;
    }
    rowChanged(id);
    return true;
}

/**
 * <summary>The roles a look change touches: the ten drawn look roles, colours, opacities, font and border.</summary>
 * <returns>The role numbers, for dataChanged.</returns>
 * <remarks>titleHeight and minimumHeight are left out on purpose: a change of bar height is geometry, and setDefaults and setLook send a change of every role for it.</remarks>
 */
static const QList<int> lookRoles()
{
    return {BoxListModel::BodyColourRole, BoxListModel::BodyOpacityRole, BoxListModel::TitleColourRole, BoxListModel::TitleOpacityRole,
            BoxListModel::FontFamilyRole, BoxListModel::FontSizeRole, BoxListModel::FontBoldRole, BoxListModel::BorderColourRole,
            BoxListModel::BorderOpacityRole, BoxListModel::BorderWidthRole};
}

void BoxListModel::setDefaults(const QVariantMap &map)
{
    m_defaults = Appearance::fromMap(map).resolved(Appearance::systemDefaults());
    // The bar height is geometry: a change refits the boxes that follow it,
    // so every role may have moved and the input region must be rebuilt.
    const bool heightChanged = m_defaults.titleHeight != m_list.defaultTitleHeight();
    m_list.setDefaultTitleHeight(m_defaults.titleHeight);
    Q_EMIT defaultsChanged();
    if (m_list.count() > 0) {
        if (heightChanged) {
            Q_EMIT dataChanged(index(0), index(m_list.count() - 1));
            // rectsChanged is what rebuilds the input region and saves.
            Q_EMIT rectsChanged();
        } else {
            Q_EMIT dataChanged(index(0), index(m_list.count() - 1), lookRoles());
        }
    }
    Q_EMIT looksChanged();
}

QVariantMap BoxListModel::look(int id) const
{
    const int row = m_list.indexOf(id);
    return row < 0 ? QVariantMap() : m_list.boxes().at(row).look.toMap();
}

bool BoxListModel::setLook(int id, const QVariantMap &map)
{
    const int row = m_list.indexOf(id);
    const Box before = row < 0 ? Box{} : m_list.boxes().at(row);
    if (!m_list.setLook(id, Appearance::fromMap(map))) {
        return false;
    }
    const Box &after = m_list.boxes().at(row);
    // A change of bar height is geometry, as in setDefaults; any other look
    // change names its roles so the input region is not rebuilt.
    if (m_list.titleHeight(before) != m_list.titleHeight(after) || before.rect != after.rect) {
        Q_EMIT dataChanged(index(row), index(row));
        // rectsChanged is what rebuilds the input region and saves.
        Q_EMIT rectsChanged();
    } else {
        Q_EMIT dataChanged(index(row), index(row), lookRoles());
    }
    Q_EMIT looksChanged();
    return true;
}

bool BoxListModel::setTitleAtBottom(int id, bool atBottom)
{
    if (!m_list.setTitleAtBottom(id, atBottom)) {
        return false;
    }
    rowChanged(id);
    return true;
}

bool BoxListModel::setRolled(int id, bool rolled)
{
    if (!m_list.setRolled(id, rolled)) {
        return false;
    }
    rowChanged(id);
    return true;
}

bool BoxListModel::toggleRolled(int id)
{
    const int row = m_list.indexOf(id);
    if (row < 0) {
        return false;
    }
    return setRolled(id, !m_list.boxes().at(row).rolled);
}

bool BoxListModel::raise(int id)
{
    const int from = m_list.indexOf(id);
    if (from < 0) {
        return false;
    }
    const int last = m_list.count() - 1;
    if (from == last) {
        return true;
    }
    // beginMoveRows takes the destination as the row the item would have
    // before the move, so moving to the end is "last plus one".
    beginMoveRows(QModelIndex(), from, from, QModelIndex(), last + 1);
    m_list.raise(id);
    endMoveRows();
    Q_EMIT orderChanged();
    return true;
}

void BoxListModel::setScreenSize(int width, int height)
{
    m_list.setScreenSize(QSize(width, height));
    if (m_list.count() > 0) {
        Q_EMIT dataChanged(index(0), index(m_list.count() - 1));
    }
    Q_EMIT rectsChanged();
}

QVariantList BoxListModel::inputRects() const
{
    QVariantList rects;
    for (const Box &b : m_list.boxes()) {
        rects.append(QRectF(BoxList::visibleRect(b, m_list.titleHeight(b))));
    }
    return rects;
}

QVariantList BoxListModel::cellRects(int count, int width) const
{
    QVariantList rects;
    for (int i = 0; i < count; ++i) {
        rects.append(QRectF(IconGrid::cellRect(i, width, m_iconSize)));
    }
    return rects;
}

void BoxListModel::rowChanged(int id)
{
    const int row = m_list.indexOf(id);
    Q_EMIT dataChanged(index(row), index(row));
    Q_EMIT rectsChanged();
}
