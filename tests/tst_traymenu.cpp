/**
 * <summary>
 * Unit tests for TrayMenu, the tray entry's right click menu: its items in
 * order, the first item's text following the hidden flag, the update item
 * showing only while a version is on offer, and each item emitting its own
 * signal and no other.
 * </summary>
 * <remarks>
 * Written by the implementer from TrayMenu.h and PLAN.md section 13, phase 15,
 * with the update item added for section 17, phase 24.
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
    /** <summary>The menu holds Hide all, New box, Settings, the hidden update item, a separator and Quit Draggables, in that order; the visible ones match the Draggables submenu.</summary> */
    void itemsInOrder()
    {
        TrayMenu menu;
        const QList<QAction *> actions = menu.actions();
        QCOMPARE(actions.size(), 6);
        QCOMPARE(actions.at(0)->text(), QStringLiteral("Hide all"));
        QCOMPARE(actions.at(1)->text(), QStringLiteral("New box"));
        QCOMPARE(actions.at(2)->text(), QStringLiteral("Settings..."));
        QVERIFY(!actions.at(3)->isVisible());
        QVERIFY(actions.at(4)->isSeparator());
        QCOMPARE(actions.at(5)->text(), QStringLiteral("Quit Draggables"));
        QCOMPARE(menu.toggleAction(), actions.at(0));
        QCOMPARE(menu.newBoxAction(), actions.at(1));
        QCOMPARE(menu.settingsAction(), actions.at(2));
        QCOMPARE(menu.updateAction(), actions.at(3));
        QCOMPARE(menu.quitAction(), actions.at(5));
    }

    /** <summary>The update item shows with the version in its text while one is on offer, and hides again for an empty version.</summary> */
    void updateItemFollowsVersion()
    {
        TrayMenu menu;
        QVERIFY(!menu.updateAction()->isVisible());
        menu.setUpdateVersion(QStringLiteral("1.6.1"));
        QVERIFY(menu.updateAction()->isVisible());
        QCOMPARE(menu.updateAction()->text(), QStringLiteral("Update to 1.6.1..."));
        menu.setUpdateVersion(QStringLiteral("1.7.0"));
        QCOMPARE(menu.updateAction()->text(), QStringLiteral("Update to 1.7.0..."));
        menu.setUpdateVersion(QString());
        QVERIFY(!menu.updateAction()->isVisible());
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
        QSignalSpy update(&menu, &TrayMenu::updateRequested);
        QSignalSpy quit(&menu, &TrayMenu::quitRequested);
        menu.setUpdateVersion(QStringLiteral("1.6.1"));
        const QList<QSignalSpy *> spies{&toggle, &newBox, &settings, &update, &quit};
        const QList<QAction *> items{menu.toggleAction(), menu.newBoxAction(), menu.settingsAction(), menu.updateAction(), menu.quitAction()};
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
