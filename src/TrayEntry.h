/**
 * <summary>
 * Draggables' entry in Plasma's system tray, for as long as the program runs:
 * the mark as its icon, a left click opens the settings window, a double
 * click hides or shows everything, a right click gives TrayMenu.
 * </summary>
 * <remarks>
 * PLAN.md section 13, phase 15. Built on KDE's status notifier library
 * (KStatusNotifierItem), which is how Plasma's tray expects a program to
 * appear. It is also the way back when everything is hidden, since no box is
 * left to right click. The icon is found by name, "draggables", in the icon
 * theme where the installers put it, with "folder-open" when it is missing (a
 * development run on a machine with nothing installed), the same for the
 * entry and its tooltip. The library's own
 * standard items (its Quit) are switched off so the menu holds exactly
 * TrayMenu's items. Left clicks go through TrayClicks, since the tray sends
 * one activate per click and no double click (PLAN.md section 14.2a). Not
 * unit tested: it needs a session bus and a tray; its
 * menu is tested through TrayMenu.
 * </remarks>
 */
#pragma once

#include <QObject>

class KStatusNotifierItem;
class TrayClicks;
class TrayMenu;

/**
 * <summary>Owns the tray item and its menu.</summary>
 */
class TrayEntry : public QObject
{
    Q_OBJECT

public:
    /**
     * <summary>Creates the tray item and shows it at once.</summary>
     * <param name="id">The item's id on the bus: "draggables", or "draggables-demo" for a demo run, so the two never share an entry.</param>
     * <param name="title">The name shown in the tray's list and tooltip: "Draggables", or "Draggables (demo)".</param>
     * <param name="parent">Usual QObject parent.</param>
     */
    TrayEntry(const QString &id, const QString &title, QObject *parent = nullptr);

    /** <summary>The right click menu, for main.cpp to connect and to keep its first item's text in step.</summary> */
    TrayMenu *menu() const { return m_menu; }

Q_SIGNALS:
    /** <summary>The entry was left clicked once, and the double click time has passed with no second click.</summary> */
    void activated();
    /** <summary>The entry was double clicked: the receiver hides or shows everything.</summary> */
    void doubleActivated();

private:
    KStatusNotifierItem *m_item = nullptr;
    TrayMenu *m_menu = nullptr;
    TrayClicks *m_clicks = nullptr;
};
