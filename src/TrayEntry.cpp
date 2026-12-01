/**
 * <summary>TrayEntry: the status notifier item set up as TrayEntry.h describes.</summary>
 * <remarks>
 * Category ApplicationStatus and status Active, so Plasma shows the entry in
 * the tray rather than tucking it into the hidden items. The menu is handed to
 * the item, which takes ownership of it (KStatusNotifierItem::setContextMenu).
 * Each left click is passed to TrayClicks, which reports a single or a double
 * click (PLAN.md section 14.2a).
 * </remarks>
 */
#include "TrayEntry.h"

#include "TrayClicks.h"
#include "TrayMenu.h"

#include <KStatusNotifierItem>

#include <QIcon>

TrayEntry::TrayEntry(const QString &id, const QString &title, QObject *parent)
    : QObject(parent)
    , m_item(new KStatusNotifierItem(id, this))
    , m_menu(new TrayMenu)
    , m_clicks(new TrayClicks(this))
{
    const QString icon = QIcon::hasThemeIcon(QStringLiteral("draggables")) ? QStringLiteral("draggables") : QStringLiteral("folder-open");
    m_item->setTitle(title);
    m_item->setToolTip(icon, title, QStringLiteral("Left click for settings, double click to hide or show everything, right click for the menu."));
    m_item->setCategory(KStatusNotifierItem::ApplicationStatus);
    m_item->setStatus(KStatusNotifierItem::Active);
    m_item->setIconByName(icon);
    m_item->setStandardActionsEnabled(false);
    m_item->setContextMenu(m_menu);
    // The library passes whether the entry is being activated or deactivated,
    // which only matters for an associated window; there is none, so every
    // left click counts as a click, and TrayClicks says whether it was one of
    // two.
    connect(m_item, &KStatusNotifierItem::activateRequested, m_clicks, [this](bool, const QPoint &) { m_clicks->click(); });
    connect(m_clicks, &TrayClicks::singleClicked, this, &TrayEntry::activated);
    connect(m_clicks, &TrayClicks::doubleClicked, this, &TrayEntry::doubleActivated);
}
