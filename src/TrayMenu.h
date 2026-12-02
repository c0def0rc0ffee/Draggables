/**
 * <summary>
 * The tray entry's right click menu: Hide all or Show all, New box,
 * Settings, Quit, the same items as the Draggables submenu, and one more
 * while a newer version is on offer.
 * </summary>
 * <remarks>
 * PLAN.md section 13, phase 15. Split out from TrayEntry so the tests can
 * build it and trigger its items without a system tray or a session bus.
 * It owns no behaviour: each item emits a signal, and main.cpp connects them
 * to the settings and to the commands QML listens to. The first item's text
 * follows the hidden flag it is told about, so it always names what a click
 * will do. The update item (PLAN.md section 17.3) sits after Settings and
 * is hidden until setUpdateVersion is given a version; it knows nothing of
 * the updater, so the tests need none. Qt Widgets, because the tray library
 * takes a QMenu.
 * </remarks>
 */
#pragma once

#include <QMenu>

class QAction;

/**
 * <summary>The tray entry's context menu.</summary>
 */
class TrayMenu : public QMenu
{
    Q_OBJECT

public:
    /**
     * <summary>Builds the menu with its four items, the hidden update item after Settings, and a separator before Quit.</summary>
     * <param name="parent">Usual widget parent; may be null.</param>
     */
    explicit TrayMenu(QWidget *parent = nullptr);

    /**
     * <summary>Sets the first item's text from the hidden flag.</summary>
     * <param name="hidden">True when everything is hidden, so the item reads "Show all"; false gives "Hide all".</param>
     */
    void setHidden(bool hidden);

    /**
     * <summary>Shows or hides the update item.</summary>
     * <param name="version">The newer version on offer, such as "1.6.1", which shows the item as "Update to 1.6.1..."; empty hides it.</param>
     */
    void setUpdateVersion(const QString &version);

    /** <summary>The Hide all or Show all item.</summary> */
    QAction *toggleAction() const { return m_toggle; }
    /** <summary>The New box item.</summary> */
    QAction *newBoxAction() const { return m_newBox; }
    /** <summary>The Settings item.</summary> */
    QAction *settingsAction() const { return m_settings; }
    /** <summary>The update item, hidden unless a newer version is on offer.</summary> */
    QAction *updateAction() const { return m_update; }
    /** <summary>The Quit Draggables item.</summary> */
    QAction *quitAction() const { return m_quit; }

Q_SIGNALS:
    /** <summary>Hide all or Show all was chosen; the receiver flips the hidden flag.</summary> */
    void toggleRequested();
    /** <summary>New box was chosen.</summary> */
    void newBoxRequested();
    /** <summary>Settings was chosen.</summary> */
    void settingsRequested();
    /** <summary>The update item was chosen; the receiver opens About in the settings window, where the update is offered.</summary> */
    void updateRequested();
    /** <summary>Quit Draggables was chosen.</summary> */
    void quitRequested();

private:
    QAction *m_toggle = nullptr;
    QAction *m_newBox = nullptr;
    QAction *m_settings = nullptr;
    /** <summary>The update item.</summary> */
    QAction *m_update = nullptr;
    QAction *m_quit = nullptr;
};
