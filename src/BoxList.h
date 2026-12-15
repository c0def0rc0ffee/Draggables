/**
 * <summary>
 * The boxes on the desktop: an ordered list with add, remove, rename, set
 * folder, set look, title position, move, resize, roll, raise and replace
 * all, each keeping every box reachable on screen. This
 * is the one place box geometry rules live; QML draws what it is given and
 * asks for every change through here.
 * </summary>
 * <remarks>
 * Two classes. BoxList is plain C++ over Qt value types, with no QObject and
 * no Qt Quick, so the unit tests in tests/tst_boxlist.cpp run it bare.
 * BoxListModel is the QAbstractListModel that QML binds to; it owns a
 * BoxList, forwards every call and emits the right change signals. The
 * model adds no rules of its own. All rectangles are in screen pixels of the
 * one screen Draggables draws on, origin top left. PLAN.md section 5.3 is
 * the specification these rules follow and the tests are written from.
 * </remarks>
 */
#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QRect>
#include <QSize>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

/**
 * <summary>How a box looks: colours, opacities, the title font, the border and the title bar height, each one either set or left to the defaults.</summary>
 * <remarks>
 * One Appearance holds the global defaults (every field set) and each box
 * holds its own, usually with every field unset so the box follows the
 * defaults. An unset field is: an empty colour string, an opacity below
 * zero, an empty font family, a font size of zero or less, and bold of -1
 * (0 is false, 1 is true). resolved() fills each unset field from another
 * Appearance. Colours are stored as "#rrggbb" text, which is what the
 * settings file carries and what QML's color type reads; opacities are 0 to
 * 1; the font size is in points. systemDefaults() is the look the program
 * ships with and the fallback for a General section that lacks a key.
 * PLAN.md section 11, phase 8. The border (colour, opacity, width) and the
 * title bar height came in milestone 6 (PLAN.md section 15.6): a border
 * width below zero is unset, since 0 means no border, and a title height of
 * zero or less is unset.
 * </remarks>
 */
struct Appearance
{
    QString bodyColour;
    double bodyOpacity = -1;
    QString titleColour;
    double titleOpacity = -1;
    /** <summary>The title font's family: empty when unset, or systemFont for the system's own font whatever the defaults say.</summary> */
    QString fontFamily;
    int fontSize = 0;
    int fontBold = -1;
    /** <summary>The border's colour, "#rrggbb"; empty when unset.</summary> */
    QString borderColour;
    /** <summary>The border's opacity, 0 to 1; below zero when unset.</summary> */
    double borderOpacity = -1;
    /** <summary>The border's width in whole pixels, 0 (no border) to 8; below zero when unset.</summary> */
    int borderWidth = -1;
    /** <summary>The title bar's height in whole pixels, 24 to 96; zero or less when unset.</summary> */
    int titleHeight = 0;

    /**
     * <summary>The fontFamily that asks for the system font by choice, which an empty one cannot: that is unset, and follows the defaults.</summary>
     * <returns>"(system)", also as it stands in the settings file. The brackets keep it clear of any real family's name.</returns>
     */
    static QString systemFont() { return QStringLiteral("(system)"); }

    /** <summary>True when every field is unset, so the box follows the defaults entirely.</summary> */
    bool isEmpty() const;
    /**
     * <summary>This appearance with each unset field taken from another.</summary>
     * <param name="fallback">The defaults; a field unset in both stays unset.</param>
     * <returns>A new Appearance, for drawing: its fontFamily is empty for the system font, whether neither sets one or systemFont was asked for.</returns>
     */
    Appearance resolved(const Appearance &fallback) const;
    /** <summary>The look the program ships with: a dark translucent body, a slightly lighter and more opaque bar, the system font at 10 points, bold, a 1 pixel white border at 18 percent, and a 32 pixel title bar.</summary> */
    static Appearance systemDefaults();
    /**
     * <summary>The appearance as a map for QML, with the keys bodyColour, bodyOpacity, titleColour, titleOpacity, fontFamily, fontSize, fontBold, borderColour, borderOpacity, borderWidth, titleHeight; unset fields are left out.</summary>
     */
    QVariantMap toMap() const;
    /**
     * <summary>An appearance from such a map; keys that are missing, hold the wrong kind of value, or hold a value outside the file's rules leave the field unset.</summary>
     * <param name="map">The map, as toMap makes or QML builds.</param>
     * <returns>The appearance; empty for an empty map.</returns>
     * <remarks>The rules are the settings file's (BoxSettings.h): a colour is "#rrggbb", an opacity 0 to 1, a font size a whole number from 6 to 72, a border width a whole number from 0 to 8, a title height a whole number from 24 to 96, so nothing the model holds can make the file unreadable.</remarks>
     */
    static Appearance fromMap(const QVariantMap &map);

    bool operator==(const Appearance &) const = default;
};

/**
 * <summary>One box: a view of one folder with a title, a place on screen and a rolled state.</summary>
 * <remarks>
 * rect is always the box's full size, rolled or not, so unrolling restores
 * it exactly. What is drawn and what takes input while rolled is the title
 * bar strip alone; BoxList::visibleRect gives that, at the top of rect or,
 * when titleAtBottom is set, at the bottom. id is unique within a BoxList
 * for its lifetime and survives renames, moves and reorders; it is never
 * reused after a remove.
 * </remarks>
 */
struct Box
{
    int id = 0;
    QString folder;
    QString title;
    QRect rect;
    bool rolled = false;
    /** <summary>True when the title bar is drawn along the bottom edge of rect instead of the top (PLAN.md section 11, phase 7, milestone 2).</summary> */
    bool titleAtBottom = false;
    /** <summary>This box's own look; fields left unset follow the global defaults (phase 8).</summary> */
    Appearance look;

    bool operator==(const Box &) const = default;
};

/**
 * <summary>The ordered list of boxes and the geometry rules that keep them usable.</summary>
 * <remarks>
 * Order is draw order: the first box is at the back, the last is on top.
 * Every geometry change clamps so that at least minimumWidth by the box's
 * title bar height (titleHeight) of the title bar stays on screen, which is
 * what makes a box always draggable back. With the title at the top, the
 * top edge stays within [0, screen height minus that height]; with the
 * title at the bottom, the bottom edge stays within [that height, screen
 * height], so the top edge is within [that height minus box height, screen
 * height minus box height]. The left edge stays within [minimumWidth minus
 * width, screen width minus minimumWidth] either way. A box is never
 * smaller than one icon cell plus its title bar (minimumHeightFor), and
 * never larger than the screen; on a screen shorter than that minimum the
 * screen wins (since milestone 6; before, the minimum did). The title bar height is each box's own
 * look.titleHeight where set, else the list's default (milestone 6,
 * PLAN.md section 15.6); before milestone 6 it was a fixed 32.
 * Operations on an unknown id return false and change nothing.
 * </remarks>
 */
class BoxList
{
public:
    /** <summary>The standard title bar height in pixels: the default for a new list, and the only height before milestone 6.</summary> */
    static constexpr int titleBarHeight = 32;
    /** <summary>The lowest title bar height a box may have, in pixels.</summary> */
    static constexpr int minimumTitleHeight = 24;
    /** <summary>The highest title bar height a box may have, in pixels.</summary> */
    static constexpr int maximumTitleHeight = 96;

    /**
     * <summary>Creates an empty list for a screen of the given size.</summary>
     * <param name="screenSize">The screen in pixels. Each side is treated as at least 1.</param>
     * <param name="iconSize">Icon size the minimum box size is derived from; IconGrid::defaultIconSize if omitted.</param>
     */
    explicit BoxList(QSize screenSize, int iconSize = -1);

    /** <summary>The screen size boxes are clamped to.</summary> */
    QSize screenSize() const { return m_screenSize; }

    /**
     * <summary>Smallest width a box may have: one icon cell wide.</summary>
     * <returns>IconGrid::cellWidth for the list's icon size.</returns>
     */
    int minimumWidth() const;

    /**
     * <summary>Smallest height a box with the default title bar height may have: the title bar plus one icon cell.</summary>
     * <returns>defaultTitleHeight plus IconGrid::cellHeight for the list's icon size.</returns>
     */
    int minimumHeight() const;

    /**
     * <summary>Smallest height this box may have: its own title bar plus one icon cell.</summary>
     * <param name="box">Any box; its look decides the title bar height.</param>
     * <returns>titleHeight(box) plus IconGrid::cellHeight for the list's icon size.</returns>
     */
    int minimumHeightFor(const Box &box) const;

    /** <summary>The title bar height of every box without its own, in pixels; titleBarHeight for a new list.</summary> */
    int defaultTitleHeight() const { return m_defaultTitleHeight; }

    /**
     * <summary>Sets the title bar height of every box without its own, and applies the geometry rules again to each of those boxes.</summary>
     * <param name="px">The height in pixels; held within minimumTitleHeight to maximumTitleHeight.</param>
     * <remarks>A box now shorter than its minimum grows to it from its top edge, capped at the screen, and its position is clamped; nothing else about it changes.</remarks>
     */
    void setDefaultTitleHeight(int px);

    /**
     * <summary>A box's title bar height: its own look.titleHeight when set, else the default.</summary>
     * <param name="box">Any box.</param>
     * <returns>The height in pixels.</returns>
     */
    int titleHeight(const Box &box) const;

    /** <summary>Boxes in draw order, back to front.</summary> */
    const QList<Box> &boxes() const { return m_boxes; }
    /** <summary>Number of boxes.</summary> */
    int count() const { return m_boxes.size(); }
    /**
     * <summary>Position of a box in draw order.</summary>
     * <param name="id">Box identifier.</param>
     * <returns>Index from 0, or -1 if no box has that id.</returns>
     */
    int indexOf(int id) const;
    /**
     * <summary>One box by id.</summary>
     * <param name="id">Box identifier.</param>
     * <returns>A copy of the box, or a default Box with id 0 if none has that id.</returns>
     */
    Box box(int id) const;

    /**
     * <summary>Adds a box on top of the others.</summary>
     * <param name="folder">Folder the box shows. Stored as given, not checked.</param>
     * <param name="title">Title shown in the title bar.</param>
     * <param name="wanted">Where the box should go and how big. The size is raised to the minimum and capped at the screen size, then the position is clamped so the title bar is reachable. The box may overhang an edge; add does not cut to the edges as resize and setScreenSize do.</param>
     * <returns>The box as stored, with an id greater than any id ever handed out by this list.</returns>
     */
    Box add(const QString &folder, const QString &title, const QRect &wanted);

    /**
     * <summary>Removes a box. The folder on disk is not touched; that is a rule, not an omission.</summary>
     * <param name="id">Box identifier.</param>
     * <returns>True if a box was removed. The others keep their order and geometry.</returns>
     */
    bool remove(int id);

    /**
     * <summary>Changes the title only. The folder and geometry are untouched.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="title">The new title, stored as given.</param>
     * <returns>True if the box exists.</returns>
     */
    bool rename(int id, const QString &title);

    /**
     * <summary>Points a box at another folder. Title and geometry are untouched.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="folder">The new folder path, stored as given, not checked.</param>
     * <returns>True if the box exists.</returns>
     */
    bool setFolder(int id, const QString &folder);

    /**
     * <summary>Replaces every box with the given list, as when the settings file is read.</summary>
     * <param name="boxes">Boxes in draw order. Their ids are ignored and fresh ones handed out; each rect is clamped as add would, size then position, but with the box's own title position, and rolled, titleAtBottom and look are copied over.</param>
     * <remarks>Ids already handed out are never reused, so a box that survives a reload still gets a new id.</remarks>
     */
    void replaceAll(const QList<Box> &boxes);

    /**
     * <summary>Moves a box so its top left is at the given point, clamped to keep the title bar reachable.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="topLeft">Wanted top left in screen pixels.</param>
     * <returns>True if the box exists, even when clamping left it where it was.</returns>
     */
    bool move(int id, const QPoint &topLeft);

    /**
     * <summary>Sets a box's whole rectangle, for a resize from any edge or corner.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="wanted">The rect asked for, in screen pixels.</param>
     * <returns>True if the box exists, even when clamping changed the rect.</returns>
     * <remarks>
     * The size is raised to minimumWidth and the box's own minimum height
     * (minimumHeightFor) and capped at the
     * screen size, keeping wanted's top left, and the position is then
     * clamped by the title bar rule in the class remarks. Nothing is cut to
     * the screen's far edges, since the caller drags one edge at a time and
     * the edge it is not dragging must stay put; the caller keeps the
     * untouched edge fixed when it raises the size to the minimum (the
     * model exposes minimumWidth, and each box's minimumHeight role, for
     * that). Applies to the
     * full rect while rolled.
     * </remarks>
     */
    bool setRect(int id, const QRect &wanted);

    /**
     * <summary>Sets a box's own look, and applies the geometry rules again at its title bar height.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="look">The look; unset fields follow the defaults. An empty look makes the box follow them entirely.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Only the title bar height bears on geometry: a box now shorter than its minimum grows to it from its top edge, capped at the screen, and its position is clamped. Otherwise nothing moves.</remarks>
     */
    bool setLook(int id, const Appearance &look);

    /**
     * <summary>Puts a box's title bar at the bottom or back at the top.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="atBottom">True for the bottom.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>
     * rect is unchanged except for the position clamp, which is reapplied
     * because the edge that must stay on screen has changed. A box that
     * overhangs the bottom of the screen is moved up when its title goes to
     * the bottom, so the new bar is on screen; one that overhangs the top is
     * moved down when its title goes back to the top. A box wholly on screen
     * does not move.
     * </remarks>
     */
    bool setTitleAtBottom(int id, bool atBottom);

    /**
     * <summary>Resizes a box, keeping its top left, clamped to the minimum size and to the screen.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="size">Wanted size. Raised to minimumWidth and the box's own minimum height (minimumHeightFor), then cut so the box does not extend past the screen's right or bottom edge from its top left, never below the minimum.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Applies to the full rect even while the box is rolled; the new height shows when it unrolls.</remarks>
     */
    bool resize(int id, const QSize &size);

    /**
     * <summary>Rolls a box up to its title bar or opens it again.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="rolled">True to roll up.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Only the flag changes; rect keeps the full height so unrolling restores it.</remarks>
     */
    bool setRolled(int id, bool rolled);

    /**
     * <summary>Brings a box to the front of the draw order.</summary>
     * <param name="id">Box identifier.</param>
     * <returns>True if the box exists, even if it was already on top.</returns>
     */
    bool raise(int id);

    /**
     * <summary>Tells the list the screen has changed size.</summary>
     * <param name="screenSize">The new size. Each side is treated as at least 1.</param>
     * <remarks>
     * Each box's top left is scaled by the ratio of new to old size on each
     * axis, rounded to the nearest pixel, its size is capped at the new
     * screen, and then the move and resize clamps are applied in that order,
     * so a box near the edge of a large screen is still reachable on a
     * smaller one and never taller or wider than it. Rolled states, title
     * positions and order are untouched.
     * </remarks>
     */
    void setScreenSize(QSize screenSize);

    /**
     * <summary>The part of a box that is drawn and takes input.</summary>
     * <param name="box">Any box, from this list or not.</param>
     * <param name="titleHeight">The box's title bar height; a list gives titleHeight(box). The standard height if left out.</param>
     * <returns>The full rect, or when rolled the titleHeight pixels of it at the top, or at the bottom when titleAtBottom is set.</returns>
     */
    static QRect visibleRect(const Box &box, int titleHeight = titleBarHeight);

    /**
     * <summary>The title bar's rectangle, rolled or not.</summary>
     * <param name="box">Any box.</param>
     * <param name="titleHeight">The box's title bar height; a list gives titleHeight(box). The standard height if left out.</param>
     * <returns>The top titleHeight pixels of rect, or the bottom ones when titleAtBottom is set.</returns>
     */
    static QRect titleBarRect(const Box &box, int titleHeight = titleBarHeight);

private:
    /** <summary>Raises a size to the minimum for a title bar of height th and caps it at the screen size, the screen winning where the two cross.</summary> */
    QSize clampedSize(QSize size, int th) const;
    /**
     * <summary>Moves a rect so the title bar grab area, th pixels high, stays on screen, for a title at the top or the bottom; the size is untouched.</summary>
     * <remarks>On a screen narrower or shorter than the grab area it cannot fit, so the box goes to the top left instead.</remarks>
     */
    QRect clampedPosition(QRect rect, bool titleAtBottom, int th) const;
    /** <summary>Cuts a rect's far edges at the screen, from its own top left, never below the minimum for a title bar of height th, and never taller than the screen.</summary> */
    QRect cutToScreen(QRect rect, int th) const;
    /** <summary>Applies the size and position rules to one box again after its title bar height may have changed: grows it from its top edge to its minimum, then clamps its position.</summary> */
    void refit(Box &box);
    Box *find(int id);

    QSize m_screenSize;
    int m_iconSize;
    int m_nextId = 1;
    int m_defaultTitleHeight = titleBarHeight;
    QList<Box> m_boxes;
};

/**
 * <summary>List model over a BoxList for QML, one row per box in draw order.</summary>
 * <remarks>
 * Roles are named for QML: boxId, folder, title, boxX, boxY, boxWidth, boxHeight,
 * rolled, titleAtBottom and visibleHeight (the height actually drawn), plus the
 * resolved look as bodyColour, bodyOpacity, titleColour, titleOpacity,
 * fontFamily, fontSize, fontBold, borderColour, borderOpacity and borderWidth
 * (milestone 6), and titleHeight and minimumHeight, the box's own title bar
 * height and the least height it may be resized to: each box's own value where set, else
 * the model's defaults, so QML never resolves anything itself. Changing
 * the defaults emits dataChanged for every row. A change of title bar
 * height, from the defaults or a box's own look, is geometry. Every geometry
 * change emits dataChanged for the row and then rectsChanged once, which is
 * what Main.qml listens to before asking for inputRects, so the input
 * region follows every move, resize, roll, add and remove. Changes that move
 * no geometry have their own signals (titlesChanged, foldersChanged,
 * orderChanged, looksChanged) so the settings file can save on them without
 * the input region being rebuilt. raise uses beginMoveRows so delegates keep their
 * identity. The model never changes geometry itself; it hands every
 * request to the BoxList and reports what that decided.
 * </remarks>
 */
class BoxListModel : public QAbstractListModel
{
    Q_OBJECT
    /** <summary>Number of boxes, for QML bindings that need it.</summary> */
    Q_PROPERTY(int count READ rowCount NOTIFY countChanged)
    /** <summary>BoxList::titleBarHeight, the standard bar height. Each box draws its own from the titleHeight role (milestone 6).</summary> */
    Q_PROPERTY(int titleBarHeight READ titleBarHeight CONSTANT)
    /** <summary>Icon size the body grid is laid out for; fixed until the settings file carries one.</summary> */
    Q_PROPERTY(int iconSize READ iconSize CONSTANT)
    /** <summary>BoxList::minimumWidth, so a resize from the left or right edge can keep the far edge fixed when it hits the minimum.</summary> */
    Q_PROPERTY(int minimumWidth READ minimumWidth CONSTANT)
    /** <summary>BoxList::minimumHeight, for a box with the default bar height; each box's own is its minimumHeight role. Changes with the defaults.</summary> */
    Q_PROPERTY(int minimumHeight READ minimumHeight NOTIFY defaultsChanged)
    /** <summary>The global defaults every box's unset fields fall back to, as a map (Appearance::toMap). Set by BoxSettings from the file's General section; always fully set.</summary> */
    Q_PROPERTY(QVariantMap defaults READ defaults WRITE setDefaults NOTIFY defaultsChanged)
    /** <summary>Appearance::systemFont, for the settings window to give a box the system font over a default of another.</summary> */
    Q_PROPERTY(QString systemFont READ systemFont CONSTANT)

public:
    /** <summary>Role numbers behind the QML role names listed in the class remarks.</summary> */
    enum Roles {
        BoxIdRole = Qt::UserRole + 1,
        FolderRole,
        TitleRole,
        XRole,
        YRole,
        WidthRole,
        HeightRole,
        RolledRole,
        VisibleHeightRole,
        TitleAtBottomRole,
        BodyColourRole,
        BodyOpacityRole,
        TitleColourRole,
        TitleOpacityRole,
        FontFamilyRole,
        FontSizeRole,
        FontBoldRole,
        BorderColourRole,
        BorderOpacityRole,
        BorderWidthRole,
        TitleHeightRole,
        MinimumHeightRole,
    };

    /**
     * <summary>Wraps a list the model then owns.</summary>
     * <param name="list">The list; moved in. Its contents become the model's rows.</param>
     * <param name="iconSize">Icon size handed to QML for the body grid.</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    explicit BoxListModel(BoxList list, int iconSize, QObject *parent = nullptr);

    /** <summary>Number of boxes for the root; zero for any child index, as a flat list has none.</summary> */
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    /**
     * <summary>One role of one box.</summary>
     * <returns>The value, or an invalid QVariant for a row outside the list or a role not in Roles. visibleHeight is computed from the rolled flag, not stored.</returns>
     */
    QVariant data(const QModelIndex &index, int role) const override;
    /** <summary>Maps each Roles value to the name QML uses, as listed in the class remarks.</summary> */
    QHash<int, QByteArray> roleNames() const override;

    int titleBarHeight() const { return BoxList::titleBarHeight; }
    int iconSize() const { return m_iconSize; }
    int minimumWidth() const { return m_list.minimumWidth(); }
    int minimumHeight() const { return m_list.minimumHeight(); }
    QVariantMap defaults() const { return m_defaults.toMap(); }
    /** <summary>Backs the systemFont property.</summary> <returns>Appearance::systemFont.</returns> */
    QString systemFont() const { return Appearance::systemFont(); }
    /**
     * <summary>Replaces the global defaults.</summary>
     * <param name="map">A full appearance as a map; a field missing from it is filled from systemDefaults so the defaults are always complete.</param>
     * <remarks>Emits defaultsChanged, dataChanged for every row's look roles, and looksChanged. When the default title bar height changes, the boxes that follow it are refitted (BoxList::setDefaultTitleHeight), dataChanged names no roles, and rectsChanged follows so the input region is rebuilt.</remarks>
     */
    void setDefaults(const QVariantMap &map);
    /** <summary>The defaults as an Appearance, for BoxSettings to save.</summary> */
    Appearance defaultsLook() const { return m_defaults; }
    /** <summary>Read access to the wrapped list, for the report and the tests.</summary> */
    const BoxList &list() const { return m_list; }

    /**
     * <summary>Adds a box on top, from the four numbers QML has rather than a QRect.</summary>
     * <param name="folder">Folder the box shows, stored as given.</param>
     * <param name="title">Title bar text.</param>
     * <param name="x">Wanted left edge in screen pixels.</param>
     * <param name="y">Wanted top edge in screen pixels.</param>
     * <param name="width">Wanted width; clamped as the list decides.</param>
     * <param name="height">Wanted height; clamped as the list decides.</param>
     * <returns>The new box's id.</returns>
     * <remarks>Emits rowsInserted, countChanged and rectsChanged.</remarks>
     * <see cref="BoxList::add"/>
     */
    Q_INVOKABLE int add(const QString &folder, const QString &title, int x, int y, int width, int height);
    /**
     * <summary>Removes a box; the folder on disk is untouched.</summary>
     * <param name="id">Box identifier.</param>
     * <returns>True if a box was removed.</returns>
     * <remarks>Emits rowsRemoved, countChanged and rectsChanged. Nothing is emitted for an unknown id.</remarks>
     * <see cref="BoxList::remove"/>
     */
    Q_INVOKABLE bool remove(int id);
    /**
     * <summary>Changes the title only.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="title">New title, stored as given.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Emits dataChanged for TitleRole alone and not rectsChanged, since no geometry moved.</remarks>
     * <see cref="BoxList::rename"/>
     */
    Q_INVOKABLE bool rename(int id, const QString &title);
    /**
     * <summary>Asks for a box's top left to be at x, y; the list clamps it.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="x">Wanted left edge in screen pixels.</param>
     * <param name="y">Wanted top edge in screen pixels.</param>
     * <returns>True if the box exists, even when clamping left it in place.</returns>
     * <remarks>Emits dataChanged for the row, then rectsChanged, on every call that finds the box.</remarks>
     * <see cref="BoxList::move"/>
     */
    Q_INVOKABLE bool move(int id, int x, int y);
    /**
     * <summary>Asks for a box to be width by height, keeping its top left; the list clamps it.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="width">Wanted width.</param>
     * <param name="height">Wanted height, applied to the full rect even while rolled.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Emits dataChanged for the row, then rectsChanged.</remarks>
     * <see cref="BoxList::resize"/>
     */
    Q_INVOKABLE bool resize(int id, int width, int height);
    /**
     * <summary>Sets a box's whole rectangle from four numbers, for QML's edge and corner handles.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="x">Wanted left edge.</param>
     * <param name="y">Wanted top edge.</param>
     * <param name="width">Wanted width.</param>
     * <param name="height">Wanted height.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Emits dataChanged for the row, then rectsChanged.</remarks>
     * <see cref="BoxList::setRect"/>
     */
    Q_INVOKABLE bool setRect(int id, int x, int y, int width, int height);

    /**
     * <summary>Whether a box with this id exists, for the settings window, whose page can outlive its box when a reload renumbers them.</summary>
     * <param name="id">Box identifier.</param>
     * <returns>True if a row has that id.</returns>
     */
    Q_INVOKABLE bool hasBox(int id) const { return m_list.indexOf(id) >= 0; }

    /**
     * <summary>A box's own look, unresolved, for the settings window to edit.</summary>
     * <param name="id">Box identifier.</param>
     * <returns>Appearance::toMap of the box's look: only the fields it sets itself; an empty map for a box that follows the defaults or an unknown id.</returns>
     */
    Q_INVOKABLE QVariantMap look(int id) const;

    /**
     * <summary>Sets a box's own look from a map.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="map">As Appearance::fromMap reads it; an empty map makes the box follow the defaults.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Emits dataChanged for the row's look roles, then looksChanged. When the box's title bar height or rect changes, dataChanged names no roles and rectsChanged follows, so the input region is rebuilt (milestone 6).</remarks>
     * <see cref="BoxList::setLook"/>
     */
    Q_INVOKABLE bool setLook(int id, const QVariantMap &map);

    /**
     * <summary>Puts a box's title bar at the bottom or the top.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="atBottom">True for the bottom.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Emits dataChanged for the row, then rectsChanged, since the visible rect while rolled and possibly the position changed.</remarks>
     * <see cref="BoxList::setTitleAtBottom"/>
     */
    Q_INVOKABLE bool setTitleAtBottom(int id, bool atBottom);

    /**
     * <summary>Rolls a box up to its title bar or opens it.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="rolled">True to roll up.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Emits dataChanged for the row, then rectsChanged, because the visible rect changed height.</remarks>
     * <see cref="BoxList::setRolled"/>
     */
    Q_INVOKABLE bool setRolled(int id, bool rolled);
    /**
     * <summary>Flips the rolled state. Convenience for the title bar double click.</summary>
     * <param name="id">Box identifier.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Same signals as setRolled.</remarks>
     */
    Q_INVOKABLE bool toggleRolled(int id);
    /**
     * <summary>Brings a box to the front of the draw order.</summary>
     * <param name="id">Box identifier.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Emits rowsMoved through beginMoveRows and endMoveRows so delegates keep their identity. A box already on top returns true and emits nothing. The input region does not change, so rectsChanged is not emitted.</remarks>
     * <see cref="BoxList::raise"/>
     */
    Q_INVOKABLE bool raise(int id);
    /**
     * <summary>Points a box at another folder.</summary>
     * <param name="id">Box identifier.</param>
     * <param name="folder">Absolute path of the folder.</param>
     * <returns>True if the box exists.</returns>
     * <remarks>Emits dataChanged for FolderRole and then foldersChanged, not rectsChanged.</remarks>
     * <see cref="BoxList::setFolder"/>
     */
    Q_INVOKABLE bool setFolder(int id, const QString &folder);

    /**
     * <summary>Replaces every row with the given boxes, as a model reset.</summary>
     * <param name="boxes">Boxes in draw order; ids are reassigned.</param>
     * <remarks>Emits modelReset, countChanged and rectsChanged, and deliberately not titlesChanged, foldersChanged or orderChanged: BoxSettings relies on that, with its own flag, to avoid writing back the file it has just read. Every delegate is recreated.</remarks>
     * <see cref="BoxList::replaceAll"/>
     */
    void replaceAll(const QList<Box> &boxes);

    /**
     * <summary>Tells the list the screen is now width by height.</summary>
     * <param name="width">New screen width in pixels.</param>
     * <param name="height">New screen height in pixels.</param>
     * <remarks>Emits one dataChanged over every row, then rectsChanged. Connected to the primary screen's geometryChanged in main.cpp.</remarks>
     * <see cref="BoxList::setScreenSize"/>
     */
    Q_INVOKABLE void setScreenSize(int width, int height);

    /**
     * <summary>The rectangles that should take pointer input: every box's visible rect.</summary>
     * <returns>A list of QRectF values for InputMask::rects, in draw order.</returns>
     */
    Q_INVOKABLE QVariantList inputRects() const;

    /**
     * <summary>IconGrid::cellRect for each of count cells, for the body to place placeholders or icons.</summary>
     * <param name="count">How many cells.</param>
     * <param name="width">Inner width of the body.</param>
     * <returns>A list of QRectF values in body coordinates.</returns>
     */
    Q_INVOKABLE QVariantList cellRects(int count, int width) const;

Q_SIGNALS:
    /** <summary>The number of boxes changed.</summary> */
    void countChanged();
    /** <summary>Some visible rectangle changed; the input region should be rebuilt.</summary> */
    void rectsChanged();
    /** <summary>A title changed. Separate from rectsChanged because no geometry moved; BoxSettings saves on this, rectsChanged, foldersChanged, orderChanged and looksChanged.</summary> */
    void titlesChanged();
    /** <summary>A box now shows another folder. Separate from rectsChanged for the same reason; BoxSettings saves on it.</summary> */
    void foldersChanged();
    /** <summary>The draw order changed through raise. The input region is unchanged, so rectsChanged is not emitted; BoxSettings saves the new order.</summary> */
    void orderChanged();
    /** <summary>A box's own look or the defaults changed; BoxSettings saves on it.</summary> */
    void looksChanged();
    /** <summary>The defaults map was replaced.</summary> */
    void defaultsChanged();

private:
    /** <summary>Emits dataChanged for one id's row and then rectsChanged.</summary> */
    void rowChanged(int id);

    BoxList m_list;
    int m_iconSize;
    Appearance m_defaults = Appearance::systemDefaults();
};
