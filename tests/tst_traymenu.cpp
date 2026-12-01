/**
 * <summary>
 * Unit tests for TrayMenu, the tray entry's right click menu: its items in
 * order, the first item's text following the hidden flag, and each item
 * emitting its own signal and no other.
 * </summary>
 * <remarks>
 * Written by the implementer from TrayMenu.h and PLAN.md section 13, phase 15.
 * The menu is built and its actions triggered directly; no tray, no session
 * bus and no display (ctest runs it on the offscreen platform).
 * </remarks>
 */
#include "TrayMenu.h"

#include <QAction>
#include <QSignalSpy>
#include <QTest>

/** <summary>The TrayMenu tests.</summary> */
class TstTrayMenu : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    /** <summary>The menu holds Hide all, New box, Settings, a separator and Quit Draggables, in that order, matching the Draggables submenu.</summary> */
    void itemsInOrder()
    {
        TrayMenu menu;
        const QList<QAction *> actions = menu.actions();
        QCOMPARE(actions.size(), 5);
        QCOMPARE(actions.at(0)->text(), QStringLiteral("Hide all"));
        QCOMPARE(actions.at(1)->text(), QStringLiteral("New box"));
        QCOMPARE(actions.at(2)->text(), QStringLiteral("Settings..."));
        QVERIFY(actions.at(3)->isSeparator());
        QCOMPARE(actions.at(4)->text(), QStringLiteral("Quit Draggables"));
        QCOMPARE(menu.toggleAction(), actions.at(0));
        QCOMPARE(menu.newBoxAction(), actions.at(1));
        QCOMPARE(menu.settingsAction(), actions.at(2));
        QCOMPARE(menu.quitAction(), actions.at(4));
    }

    /** <summary>The first item reads Show all while hidden and Hide all otherwise, back and forth.</summary> */
    void toggleTextFollowsHidden()
    {
        TrayMenu menu;
        menu.setHidden(true);
        QCOMPARE(menu.toggleAction()->text(), QStringLiteral("Show all"));
        menu.setHidden(false);
        QCOMPARE(menu.toggleAction()->text(), QStringLiteral("Hide all"));
        menu.setHidden(true);
        QCOMPARE(menu.toggleAction()->text(), QStringLiteral("Show all"));
    }

    /** <summary>Triggering each item emits exactly its own signal once and none of the others.</summary> */
    void eachItemEmitsOnlyItsSignal()
    {
        TrayMenu menu;
        QSignalSpy toggle(&menu, &TrayMenu::toggleRequested);
        QSignalSpy newBox(&menu, &TrayMenu::newBoxRequested);
        QSignalSpy settings(&menu, &TrayMenu::settingsRequested);
        QSignalSpy quit(&menu, &TrayMenu::quitRequested);
        const QList<QSignalSpy *> spies{&toggle, &newBox, &settings, &quit};
        const QList<QAction *> items{menu.toggleAction(), menu.newBoxAction(), menu.settingsAction(), menu.quitAction()};
        for (int i = 0; i < items.size(); ++i) {
            items.at(i)->trigger();
            for (int j = 0; j < spies.size(); ++j) {
                QCOMPARE(spies.at(j)->count(), j <= i ? 1 : 0);
            }
        }
    }
};

QTEST_MAIN(TstTrayMenu)
#include "tst_traymenu.moc"
