#include <akwidgets/TableColumns.h>

#include <QApplication>
#include <QHeaderView>
#include <QHelpEvent>
#include <QTableWidget>
#include <QTest>
#include <QToolTip>

namespace {

using akwidgets::TableColumns;

const QString long_text{QString{"wide "}.repeated(120)};

void fill(QTableWidget& table, const QString& first, const QString& second) {
    table.setRowCount(2);
    table.setItem(0, 0, new QTableWidgetItem{first});
    table.setItem(1, 0, new QTableWidgetItem{"x"});
    table.setItem(0, 1, new QTableWidgetItem{second});
}

// A drag of the right border of a section, as the user does it.
void drag_border(QHeaderView& header, int section, int delta) {
    const int x{header.sectionViewportPosition(section) + header.sectionSize(section) - 1};
    const QPoint from{x, header.height() / 2};
    QTest::mousePress(header.viewport(), Qt::LeftButton, Qt::NoModifier, from);
    QTest::mouseMove(header.viewport(), from + QPoint{delta / 2, 0});
    QTest::mouseMove(header.viewport(), from + QPoint{delta, 0});
    QTest::mouseRelease(header.viewport(), Qt::LeftButton, Qt::NoModifier, from + QPoint{delta, 0});
}

class TableColumnsTest final : public QObject {
    Q_OBJECT

private slots:
    void interactive_columns_and_free_last_column() {
        QTableWidget table{0, 2};
        TableColumns columns{&table};
        for (const int section : {0, 1}) {
            QCOMPARE(table.horizontalHeader()->sectionResizeMode(section), QHeaderView::Interactive);
        }
        QVERIFY(!table.horizontalHeader()->stretchLastSection());
    }

    void fits_content_or_header_with_padding() {
        QTableWidget table{0, 2};
        table.setHorizontalHeaderLabels({"A", "A very long header title"});
        TableColumns columns{&table};
        fill(table, "short", "v");
        columns.fit();
        const auto* const header{table.horizontalHeader()};
        const int text{table.fontMetrics().horizontalAdvance("short")};
        QVERIFY(header->sectionSize(0) >= text + TableColumns::padding);
        QVERIFY(header->sectionSize(0) <= text + TableColumns::padding + 40);
        const int title{table.fontMetrics().horizontalAdvance("A very long header title")};
        QVERIFY(header->sectionSize(1) >= title + TableColumns::padding);
        QVERIFY(header->sectionSize(1) <= title + TableColumns::padding + 40);
    }

    void auto_fit_is_capped() {
        QTableWidget table{0, 2};
        TableColumns columns{&table};
        fill(table, long_text, "v");
        QVERIFY(table.fontMetrics().horizontalAdvance(long_text) > TableColumns::max_auto_width);
        columns.fit();
        QCOMPARE(table.horizontalHeader()->sectionSize(0), TableColumns::max_auto_width);
    }

    void elided_text_shows_in_tool_tip() {
        QTableWidget table{0, 2};
        TableColumns columns{&table};
        fill(table, long_text, "v");
        columns.fit();
        table.resize(600, 200);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        const QPoint at{table.columnViewportPosition(0) + 20, table.rowViewportPosition(0) + 5};
        QToolTip::hideText();
        QHelpEvent event{QEvent::ToolTip, at, table.viewport()->mapToGlobal(at)};
        QApplication::sendEvent(table.viewport(), &event);
        QVERIFY(QToolTip::isVisible());
        QCOMPARE(QToolTip::text(), long_text);

        QToolTip::hideText();
        const QPoint short_at{table.columnViewportPosition(1) + 3, table.rowViewportPosition(0) + 5};
        QHelpEvent short_event{QEvent::ToolTip, short_at, table.viewport()->mapToGlobal(short_at)};
        QApplication::sendEvent(table.viewport(), &short_event);
        QTRY_VERIFY(!QToolTip::isVisible());
    }

    void own_tool_tip_is_kept() {
        QTableWidget table{0, 2};
        TableColumns columns{&table};
        fill(table, long_text, "v");
        table.item(0, 0)->setToolTip("own");
        columns.fit();
        table.resize(600, 200);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        const QPoint at{table.columnViewportPosition(0) + 20, table.rowViewportPosition(0) + 5};
        QToolTip::hideText();
        QHelpEvent event{QEvent::ToolTip, at, table.viewport()->mapToGlobal(at)};
        QApplication::sendEvent(table.viewport(), &event);
        QCOMPARE(QToolTip::text(), QString{"own"});
    }

    void manual_width_survives_refill() {
        QTableWidget table{0, 2};
        TableColumns columns{&table};
        fill(table, "short", "v");
        table.resize(600, 200);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        columns.fit();
        auto* const header{table.horizontalHeader()};
        const int before{header->sectionSize(0)};
        const int other{header->sectionSize(1)};
        drag_border(*header, 0, 60);
        QCOMPARE(header->sectionSize(0), before + 60);

        table.clearContents();
        fill(table, long_text, "much longer value than before");
        columns.fit();
        QCOMPARE(header->sectionSize(0), before + 60);
        QVERIFY(header->sectionSize(1) > other);
    }

    void double_click_on_border_fits_again() {
        QTableWidget table{0, 2};
        TableColumns columns{&table};
        fill(table, "short", "v");
        table.resize(600, 200);
        table.show();
        QVERIFY(QTest::qWaitForWindowExposed(&table));
        columns.fit();
        auto* const header{table.horizontalHeader()};
        const int fitted{header->sectionSize(0)};
        drag_border(*header, 0, 80);
        QCOMPARE(header->sectionSize(0), fitted + 80);

        const QPoint border{header->sectionViewportPosition(0) + header->sectionSize(0) - 1, header->height() / 2};
        QTest::mouseDClick(header->viewport(), Qt::LeftButton, Qt::NoModifier, border);
        QCOMPARE(header->sectionSize(0), fitted);

        // The column follows the content again after the double click.
        fill(table, long_text, "v");
        columns.fit();
        QCOMPARE(header->sectionSize(0), TableColumns::max_auto_width);
    }
};

}  // namespace

QTEST_MAIN(TableColumnsTest)
#include "table_columns_test.moc"
