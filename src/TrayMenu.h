/**
 * <summary>
 * The tray entry's right click menu: Hide all or Show all, New box,
 * Settings, Quit, the same items as the Draggables submenu.
 * </summary>
 * <remarks>
 * PLAN.md section 13, phase 15. Split out from TrayEntry so the tests can
 * build it and trigger its items without a system tray or a session bus.
 * It owns no behaviour: each item emits a signal, and main.cpp connects them
 * to the settings and to the commands QML listens to. The first item's text
 * follows the hidden flag it is told about, so it always names what a click
 * will do. Qt Widgets, because the tray library takes a QMenu.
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
     * <summary>Builds the menu with its four items and a separator before Quit.</summary>
     * <param name="parent">Usual widget parent; may be null.</param>
     */
    explicit TrayMenu(QWidget *parent = nullptr);

    /**
     * <summary>Sets the first item's text from the hidden flag.</summary>
     * <param name="hidden">True when everything is hidden, so the item reads "Show all"; false gives "Hide all".</param>
     */
    void setHidden(bool hidden);

    /** <summary>The Hide all or Show all item.</summary> */
    QAction *toggleAction() const { return m_toggle; }
    /** <summary>The New box item.</summary> */
    QAction *newBoxAction() const { return m_newBox; }
    /** <summary>The Settings item.</summary> */
    QAction *settingsAction() const { return m_settings; }
    /** <summary>The Quit Draggables item.</summary> */
    QAction *quitAction() const { return m_quit; }

Q_SIGNALS:
    /** <summary>Hide all or Show all was chosen; the receiver flips the hidden flag.</summary> */
    void toggleRequested();
    /** <summary>New box was chosen.</summary> */
    void newBoxRequested();
    /** <summary>Settings was chosen.</summary> */
    void settingsRequested();
    /** <summary>Quit Draggables was chosen.</summary> */
    void quitRequested();

private:
    QAction *m_toggle = nullptr;
    QAction *m_newBox = nullptr;
    QAction *m_settings = nullptr;
    QAction *m_quit = nullptr;
};
