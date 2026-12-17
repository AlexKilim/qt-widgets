#pragma once

#include <QAbstractItemModel>
#include <QObject>
#include <QPointer>
#include <QSet>

class QTableView;

namespace akwidgets {

// Column widths of a QTableView: every column is interactive, fit() sizes the columns the user has not resized,
// a double click on a header border fits that column again, and elided text is shown in a tool tip.
// Manual widths are forgotten when the columns of the model change: inserted, removed, moved, or a reset that leaves
// another number of columns (a reset that refills the same columns keeps them).
// The object is a child of the view and is deleted with it.
class TableColumns final : public QObject {
    Q_OBJECT

public:
    static constexpr int padding{12};
    static constexpr int max_auto_width{400};
    // The rows measured to fit a column, counted from the top (like Qt's resizeContentsPrecision).
    static constexpr int max_scanned_rows{1000};

    explicit TableColumns(QTableView* view);

    // Call after the table is filled. Manual widths are kept until the column is fit by a double click.
    void fit();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void fit_section_(int section);
    void watch_model_();
    void on_section_resized_(int section, int old_size, int new_size);

    QTableView* view_;
    QPointer<QAbstractItemModel> model_;
    int column_count_{0};
    QSet<int> manual_;
    bool is_fitting_{false};
};

}  // namespace akwidgets
