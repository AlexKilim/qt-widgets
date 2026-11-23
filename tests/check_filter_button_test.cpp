#include <akwidgets/CheckFilterButton.h>

#include <QAction>
#include <QMenu>
#include <QSignalSpy>
#include <QTest>

#include <algorithm>

namespace {

using akwidgets::CheckFilterButton;

QAction* option(CheckFilterButton& filter, const QString& key) {
    const auto actions{filter.menu()->actions()};
    const auto found{std::find_if(actions.begin(), actions.end(), [&key](const auto* action) {
        return action->data().isValid() && action->data().toString() == key;
    })};
    return found == actions.end() ? nullptr : *found;
}

class CheckFilterButtonTest final : public QObject {
    Q_OBJECT

private slots:
    void mouse_and_keyboard() {
        CheckFilterButton filter{"All modules", "Modules: %1", {{"control", "Control"}, {"data", "Data"}}};
        QSignalSpy changes{&filter, &CheckFilterButton::selection_changed};
        auto* const menu{filter.menu()};
        auto* const control{option(filter, "control")};
        auto* const data{option(filter, "data")};
        QVERIFY(control && data);
        QVERIFY(filter.all_selected());
        menu->popup(QPoint{20, 20});
        QTRY_VERIFY(menu->isVisible());

        QTest::mouseClick(menu, Qt::LeftButton, Qt::NoModifier, menu->actionGeometry(control).center());
        QVERIFY(menu->isVisible());
        QCOMPARE(filter.selected(), QSet<QString>{"data"});
        QCOMPARE(filter.text(), QString{"Modules: 1"});

        menu->setActiveAction(data);
        QTest::keyClick(menu, Qt::Key_Space);
        QVERIFY(menu->isVisible());
        QVERIFY(filter.selected().isEmpty());

        menu->setActiveAction(menu->actions().front());
        QTest::keyClick(menu, Qt::Key_Return);
        QVERIFY(menu->isVisible());
        QVERIFY(filter.all_selected());
        QCOMPARE(changes.size(), 3);
        QTest::keyClick(menu, Qt::Key_Escape);
        QVERIFY(!menu->isVisible());
    }

    void updating_options_preserves_selection() {
        CheckFilterButton filter{"All modules", "Modules: %1", {}};
        filter.set_options({{"control", "Control"}, {"data", "Data"}});
        QVERIFY(filter.all_selected());
        auto* const control{option(filter, "control")};
        QVERIFY(control);
        control->trigger();

        filter.set_options({{"control", "Control"}, {"data", "Data"}, {"engine", "Engine"}});
        QCOMPARE(filter.selected(), QSet<QString>{"data"});
        auto* const engine{option(filter, "engine")};
        QVERIFY(engine && !engine->isChecked());

        filter.set_option_visible("engine", false);
        QVERIFY(!engine->isVisible());
        filter.set_option_visible("engine", true);
        QVERIFY(engine->isVisible() && !engine->isChecked());

        filter.set_options({{"server", "Server"}, {"sync", "Sync"}});
        QVERIFY(filter.all_selected());
        filter.menu()->actions().front()->trigger();
        filter.set_options({{"server", "Server"}, {"sync", "Sync"}, {"net", "Network"}});
        QVERIFY(filter.selected().isEmpty());
    }
};

}  // namespace

QTEST_MAIN(CheckFilterButtonTest)
#include "check_filter_button_test.moc"
