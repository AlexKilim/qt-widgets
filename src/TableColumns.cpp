#include <akwidgets/TableColumns.h>

#include <QHeaderView>
#include <QHelpEvent>
#include <QScopedValueRollback>
#include <QTableView>
#include <QToolTip>

#include <algorithm>

namespace akwidgets {

namespace {

int content_width(const QTableView& view, int section) {
    const auto* const model{view.model()};
    int width{0};
    for (int row{0}; model && row < model->rowCount(); ++row) {
        width = std::max(width, view.sizeHintForIndex(model->index(row, section)).width());
    }
    return width;
}

}  // namespace

TableColumns::TableColumns(QTableView* view) : QObject{view}, view_{view} {
    auto* const header{view_->horizontalHeader()};
    header->setSectionResizeMode(QHeaderView::Interactive);
    header->setStretchLastSection(false);
    connect(header, &QHeaderView::sectionResized, this, &TableColumns::on_section_resized_);
    // Connected after the view's own handler, so this one has the last word.
    connect(header, &QHeaderView::sectionHandleDoubleClicked, this, [this](int section) {
        manual_.remove(section);
        fit_section_(section);
    });
    view_->viewport()->installEventFilter(this);
}

void TableColumns::fit() {
    const int count{view_->horizontalHeader()->count()};
    for (int section{0}; section < count; ++section) {
        if (!manual_.contains(section)) fit_section_(section);
    }
}

void TableColumns::fit_section_(int section) {
    auto* const header{view_->horizontalHeader()};
    const int wanted{std::max(content_width(*view_, section), header->sectionSizeHint(section)) + padding};
    const QScopedValueRollback<bool> guard{is_fitting_, true};
    header->resizeSection(section, std::min(wanted, max_auto_width));
}

void TableColumns::on_section_resized_(int section, int, int) {
    if (!is_fitting_) manual_.insert(section);
}

bool TableColumns::eventFilter(QObject* watched, QEvent* event) {
    if (watched != view_->viewport() || event->type() != QEvent::ToolTip) return false;
    const auto* const help{static_cast<QHelpEvent*>(event)};
    const QModelIndex index{view_->indexAt(help->pos())};
    if (!index.isValid() || !index.data(Qt::ToolTipRole).toString().isEmpty()) return false;
    const QString text{index.data(Qt::DisplayRole).toString()};
    if (text.isEmpty() || view_->sizeHintForIndex(index).width() <= view_->columnWidth(index.column())) {
        return false;
    }
    QToolTip::showText(help->globalPos(), text, view_->viewport());
    return true;
}

}  // namespace akwidgets
