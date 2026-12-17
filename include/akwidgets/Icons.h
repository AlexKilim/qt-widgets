#pragma once

#include "Theme.h"
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>

namespace akwidgets {

inline void paint_issue_icon(QPainter& painter, const QRectF& box, const QColor& colour) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(box.topLeft());
    painter.scale(box.width() / 18.0, box.height() / 18.0);

    QPainterPath triangle;
    triangle.moveTo(9, 2);
    triangle.lineTo(17, 16);
    triangle.lineTo(1, 16);
    triangle.closeSubpath();
    painter.setPen(QPen{colour, 1.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin});
    painter.setBrush(colour.darker(225));
    painter.drawPath(triangle);

    painter.setPen(QPen{QColor{Qt::white}, 2.25, Qt::SolidLine, Qt::RoundCap});
    painter.drawLine(QPointF{9, 7}, QPointF{9, 10.5});
    painter.drawPoint(QPointF{9, 13.4});
    painter.restore();
}

[[nodiscard]] inline QIcon issue_icon(const QColor& colour) {
    QIcon icon;
    for (const int scale : {1, 2}) {
        QPixmap image{16 * scale, 16 * scale};
        image.setDevicePixelRatio(scale);
        image.fill(Qt::transparent);
        QPainter painter{&image};
        paint_issue_icon(painter, QRectF{0, 0, 16, 16}, colour);
        painter.end();
        icon.addPixmap(image);
    }
    return icon;
}

inline QIcon journal_level_icon(const QColor& colour, bool debug) {
    const QColor glyph_colour{debug ? colour.lighter(130) : QColor{Qt::white}};
    QIcon icon;
    for (const int scale : {1, 2}) {
        QPixmap pixmap{16 * scale, 16 * scale};
        pixmap.setDevicePixelRatio(scale);
        pixmap.fill(Qt::transparent);
        QPainter painter{&pixmap};
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen{colour, 1.4, Qt::SolidLine, Qt::RoundCap});
        painter.drawEllipse(QRectF{1.5, 1.5, 13, 13});
        painter.setPen(QPen{glyph_colour, 1.8, Qt::SolidLine, Qt::RoundCap});
        if (debug) {
            painter.drawEllipse(QRectF{5.3, 7, 4.9, 4.5});
            painter.drawLine(QPointF{10.2, 4.6}, QPointF{10.2, 11.5});
        } else {
            painter.drawPoint(QPointF{8, 5});
            painter.drawLine(QPointF{8, 8}, QPointF{8, 11.5});
        }
        painter.end();
        icon.addPixmap(pixmap);
    }
    return icon;
}

// Two arrows on a 16-unit square along its anti-diagonal: pointing to the corners to expand, to the centre to
// collapse.
inline void paint_expand_icon(QPainter& painter, const QRectF& box, const QColor& colour, bool expanded) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(box.topLeft());
    painter.scale(box.width() / 16.0, box.height() / 16.0);
    painter.setPen(QPen{colour, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin});
    const auto arrow = [&painter](const QPointF& from, const QPointF& to) {
        const QLineF shaft{from, to};
        painter.drawLine(shaft);
        const QPointF direction{(to - from) / shaft.length()};
        const QPointF normal{-direction.y(), direction.x()};
        constexpr qreal head = 3.2;
        painter.drawLine(to, to - direction * head + normal * head);
        painter.drawLine(to, to - direction * head - normal * head);
    };
    const QPointF top_right{13.5, 2.5};
    const QPointF bottom_left{2.5, 13.5};
    const QPointF inner{1.5, -1.5};
    const QPointF centre{8, 8};
    if (expanded) {
        arrow(top_right, centre + inner);
        arrow(bottom_left, centre - inner);
    } else {
        arrow(centre + inner, top_right);
        arrow(centre - inner, bottom_left);
    }
    painter.restore();
}

[[nodiscard]] inline QIcon expand_icon_for(const QColor& colour, bool expanded) {
    QIcon icon;
    for (const int scale : {1, 2}) {
        QPixmap image{16 * scale, 16 * scale};
        image.setDevicePixelRatio(scale);
        image.fill(Qt::transparent);
        QPainter painter{&image};
        paint_expand_icon(painter, QRectF{0, 0, 16, 16}, colour, expanded);
        painter.end();
        icon.addPixmap(image);
    }
    return icon;
}

// «Expand»: a panel or graph can be enlarged.
[[nodiscard]] inline QIcon expand_icon(const QColor& colour) { return expand_icon_for(colour, false); }

// «Collapse»: the enlarged panel or graph returns to its place.
[[nodiscard]] inline QIcon collapse_icon(const QColor& colour) { return expand_icon_for(colour, true); }

inline QIcon recording_indicator(bool visible) {
    QPixmap dot{12, 12};
    dot.fill(Qt::transparent);
    if (visible) {
        QPainter painter{&dot};
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(theme::bad());
        painter.drawEllipse(QRectF{1, 1, 10, 10});
    }
    return QIcon{dot};
}

// Two links of a chain on a 64-unit square, turned by 45 degrees: they overlap when joined, a gap and two sparks
// part them otherwise.
inline void draw_links(QPainter& painter, const QRectF& box, const QColor& colour, bool joined) {
    painter.save();
    painter.translate(box.center());
    painter.scale(box.width() / 64.0, box.height() / 64.0);
    painter.rotate(-45.0);
    painter.setPen(QPen{colour, 7.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin});
    painter.setBrush(Qt::NoBrush);
    if (joined) {
        painter.drawRoundedRect(QRectF{-29, -9, 36, 18}, 9, 9);
        painter.drawRoundedRect(QRectF{-7, -9, 36, 18}, 9, 9);
    } else {
        painter.drawRoundedRect(QRectF{-31, -9, 25, 18}, 9, 9);
        painter.drawRoundedRect(QRectF{6, -9, 25, 18}, 9, 9);
        painter.setPen(QPen{colour, 5.0, Qt::SolidLine, Qt::RoundCap});
        painter.drawLine(QPointF{-2, -15}, QPointF{-4, -24});
        painter.drawLine(QPointF{2, 15}, QPointF{4, 24});
    }
    painter.restore();
}

inline void draw_ethernet(QPainter& painter) {
    QPainterPath jack;
    jack.moveTo(2.5, 3.5);
    jack.lineTo(15.5, 3.5);
    jack.lineTo(15.5, 11.5);
    jack.lineTo(12.5, 11.5);
    jack.lineTo(12.5, 14.5);
    jack.lineTo(5.5, 14.5);
    jack.lineTo(5.5, 11.5);
    jack.lineTo(2.5, 11.5);
    jack.closeSubpath();
    painter.drawPath(jack);
    painter.drawLine(QLineF{6, 4, 6, 7});
    painter.drawLine(QLineF{9, 4, 9, 7});
    painter.drawLine(QLineF{12, 4, 12, 7});
}

inline void draw_satellite(QPainter& painter) {
    painter.translate(9, 9);
    painter.rotate(40);
    painter.drawRect(QRectF{-2.25, -3, 4.5, 6});
    painter.drawRect(QRectF{-10, -2.25, 5, 4.5});
    painter.drawRect(QRectF{5, -2.25, 5, 4.5});
    painter.drawLine(QLineF{-5, 0, -2.25, 0});
    painter.drawLine(QLineF{2.25, 0, 5, 0});
    painter.drawLine(QLineF{0, 3, 0, 5});
    painter.drawArc(QRectF{-4, -2, 8, 8}, 225 * 16, 90 * 16);
}

inline void draw_antenna(QPainter& painter, bool crossed_out, const QColor& background, const QColor& colour) {
    painter.drawEllipse(QRectF{7.5, 6, 3, 3});
    painter.drawLine(QLineF{9, 9, 9, 16});
    painter.drawLine(QLineF{6, 16, 12, 16});
    const QRectF waves{2, 0.5, 14, 14};
    painter.drawArc(waves, -45 * 16, 90 * 16);
    painter.drawArc(waves, 135 * 16, 90 * 16);
    if (crossed_out) {
        const QLineF slash{2.5, 16, 15.5, 2};
        painter.setPen(QPen{background, 4, Qt::SolidLine, Qt::RoundCap});
        painter.drawLine(slash);
        painter.setPen(QPen{colour, 1.8, Qt::SolidLine, Qt::RoundCap});
        painter.drawLine(slash);
    }
}

}  // namespace akwidgets
