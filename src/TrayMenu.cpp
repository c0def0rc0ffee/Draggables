/**
 * <summary>TrayMenu: four items and the update item, each turned into a signal.</summary>
 * <remarks>The texts match DesktopMenu.qml so both menus read the same; the contract is in TrayMenu.h.</remarks>
 */
#include "TrayMenu.h"

#include <QAction>

TrayMenu::TrayMenu(QWidget *parent)
    : QMenu(parent)
{
    m_toggle = addAction(QStringLiteral("Hide all"));
    m_newBox = addAction(QStringLiteral("New box"));
    m_settings = addAction(QStringLiteral("Settings..."));
    m_update = addAction(QString());
    m_update->setVisible(false);
    addSeparator();
    m_quit = addAction(QStringLiteral("Quit Draggables"));
    connect(m_toggle, &QAction::triggered, this, &TrayMenu::toggleRequested);
    connect(m_newBox, &QAction::triggered, this, &TrayMenu::newBoxRequested);
    connect(m_settings, &QAction::triggered, this, &TrayMenu::settingsRequested);
    connect(m_update, &QAction::triggered, this, &TrayMenu::updateRequested);
    connect(m_quit, &QAction::triggered, this, &TrayMenu::quitRequested);
}

void TrayMenu::setUpdateVersion(const QString &version)
{
    m_update->setText(version.isEmpty() ? QString() : QStringLiteral("Update to %1...").arg(version));
    m_update->setVisible(!version.isEmpty());
}

void TrayMenu::setHidden(bool hidden)
{
    m_toggle->setText(hidden ? QStringLiteral("Show all") : QStringLiteral("Hide all"));
}
