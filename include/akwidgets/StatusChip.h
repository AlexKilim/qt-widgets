#pragma once

// A field of the status bar: a label on a rounded, antialiased plate with a margin around it. Without colours it is
// plain text. It paints the plate itself: a border-radius of a style sheet clips the background without antialiasing.

#include <QApplication>
#include <QColor>
#include <QLabel>
#include <QPainter>
#include <QPalette>

namespace akwidgets {

class StatusChip : public QLabel {
public:
    explicit StatusChip(const QString& text = {}, QWidget* parent = nullptr, int vertical_margin = 2)
        : QLabel{text, parent}, vertical_margin_{vertical_margin} {
        setContentsMargins(margin_x + padding_x, vertical_margin_ + padding_y, margin_x + padding_x, vertical_margin_ + padding_y);
    }

    void set_colours(const QColor& background, const QColor& text) {
        background_ = background;
        QPalette palette{QApplication::palette()};
        palette.setColor(QPalette::WindowText, text);
        setPalette(palette);
        update();
    }

    void clear_colours() {
        background_ = QColor{};
        setPalette(QApplication::palette());
        update();
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        if (background_.isValid()) {
            QPainter painter{this};
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setPen(Qt::NoPen);
            painter.setBrush(background_);
            painter.drawRoundedRect(QRectF{rect()}.adjusted(margin_x, vertical_margin_, -margin_x, -vertical_margin_), radius, radius);
        }
        QLabel::paintEvent(event);
    }

private:
    static constexpr int margin_x{3};
    const int vertical_margin_;
    static constexpr int padding_x{10};
    static constexpr int padding_y{4};
    static constexpr double radius{6.0};

    QColor background_;
};

}  // namespace akwidgets
