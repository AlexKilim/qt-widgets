#include <akwidgets/CheckFilterButton.h>

#include <QAction>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QStringList>

#include <algorithm>

namespace akwidgets {

namespace {

// A checkable action stays available for the next selection.
class CheckMenu final : public QMenu {
public:
    using QMenu::QMenu;

protected:
    void mouseReleaseEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton && toggle_(actionAt(event->position().toPoint()))) {
            event->accept();
            return;
        }
        QMenu::mouseReleaseEvent(event);
    }

    void keyPressEvent(QKeyEvent* event) override {
        if ((event->key() == Qt::Key_Space || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) &&
            toggle_(activeAction())) {
            event->accept();
            return;
        }
        QMenu::keyPressEvent(event);
    }

private:
    static bool toggle_(QAction* action) {
        if (!action || !action->isEnabled() || !action->isCheckable()) return false;
        action->trigger();
        return true;
    }
};

}  // namespace

CheckFilterButton::CheckFilterButton(const QString& all_title, const QString& selection_title,
    const QList<Option>& options, QWidget* parent)
    : QPushButton{parent}, selection_title_{selection_title} {
    auto* const popup{new CheckMenu{this}};
    setMenu(popup);
    all_ = popup->addAction(all_title);
    all_->setCheckable(true);
    popup->addSeparator();
    set_options(options);
    connect(popup, &QMenu::triggered, this, [this](QAction* action) {
        if (action == all_) {
            for (auto* option : options_) option->setChecked(all_->isChecked());
        }
        update_summary_();
        emit selection_changed();
    });
}

QSet<QString> CheckFilterButton::selected() const {
    QSet<QString> result;
    for (const auto* option : options_) {
        if (option->isChecked()) result.insert(option->data().toString());
    }
    return result;
}

bool CheckFilterButton::all_selected() const {
    return all_->isChecked();
}

void CheckFilterButton::set_options(const QList<Option>& options) {
    const auto previous{selected()};
    const bool select_all{options_.empty() || all_selected() ||
        (!previous.isEmpty() && std::none_of(options.begin(), options.end(), [&previous](const Option& option) {
            return previous.contains(option.key);
        }))};
    for (auto* option : options_) delete option;
    options_.clear();
    for (const auto& option : options) {
        auto* const action{menu()->addAction(option.title)};
        action->setData(option.key);
        action->setCheckable(true);
        action->setChecked(select_all || previous.contains(option.key));
        options_.append(action);
    }
    update_summary_();
    emit selection_changed();
}

void CheckFilterButton::set_option_visible(const QString& key, bool visible) {
    const auto found{std::find_if(options_.begin(), options_.end(), [&key](const auto* action) {
        return action->data().toString() == key;
    })};
    if (found == options_.end() || (*found)->isVisible() == visible) return;
    (*found)->setVisible(visible);
    update_summary_();
    emit selection_changed();
}

void CheckFilterButton::update_summary_() {
    const bool all_checked{std::all_of(options_.begin(), options_.end(), [](const auto* option) {
        return !option->isVisible() || option->isChecked();
    })};
    all_->setChecked(all_checked);
    QStringList names;
    for (const auto* option : options_) {
        if (option->isVisible() && option->isChecked()) names.append(option->text());
    }
    setText(all_checked ? all_->text() : selection_title_.arg(names.size()));
    setToolTip(names.join(QStringLiteral(", ")));
}

}  // namespace akwidgets
