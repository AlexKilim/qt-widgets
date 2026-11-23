#pragma once

#include <QList>
#include <QPushButton>
#include <QSet>
#include <QString>

class QAction;

namespace akwidgets {

class CheckFilterButton final : public QPushButton {
    Q_OBJECT

public:
    struct Option {
        QString key;
        QString title;
    };

    CheckFilterButton(const QString& all_title, const QString& selection_title,
        const QList<Option>& options, QWidget* parent = nullptr);

    [[nodiscard]] QSet<QString> selected() const;
    [[nodiscard]] bool all_selected() const;
    void set_options(const QList<Option>& options);
    void set_option_visible(const QString& key, bool visible);

signals:
    void selection_changed();

private:
    void update_summary_();

    QString selection_title_;
    QAction* all_;
    QList<QAction*> options_;
};

}  // namespace akwidgets
