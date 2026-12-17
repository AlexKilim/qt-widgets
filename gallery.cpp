#include <akwidgets/CheckFilterButton.h>
#include <akwidgets/Icons.h>
#include <akwidgets/PageDump.h>
#include <akwidgets/StatusChip.h>

#include <QCommandLineParser>
#include <QFormLayout>
#include <QListWidget>
#include <QPushButton>
#include <QMetaEnum>
#include <QScrollArea>
#include <QTabWidget>
#include <QToolButton>

#include <utility>

using namespace akwidgets;

enum class Symbol { Antenna, BlockedAntenna, Satellite, Ethernet, Joined, Broken };

QIcon instrument_icon(Symbol symbol, const QColor& colour) {
    QIcon result;
    for (const int scale : {1, 2}) {
        QPixmap pixmap{24 * scale, 24 * scale};
        pixmap.setDevicePixelRatio(scale);
        pixmap.fill(Qt::transparent);
        QPainter painter{&pixmap};
        painter.translate(3, 3);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen{colour, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin});
        switch (symbol) {
        case Symbol::Antenna:
        case Symbol::BlockedAntenna:
            draw_antenna(painter, symbol == Symbol::BlockedAntenna, QApplication::palette().window().color(), colour);
            break;
        case Symbol::Satellite: draw_satellite(painter); break;
        case Symbol::Ethernet: draw_ethernet(painter); break;
        case Symbol::Joined:
        case Symbol::Broken: draw_links(painter, {0, 0, 18, 18}, colour, symbol == Symbol::Joined); break;
        }
        painter.end();
        result.addPixmap(pixmap);
    }
    return result;
}

QFormLayout* add_page(QTabWidget& tabs, const QString& title) {
    auto* page = new QWidget;
    auto* scroll = new QScrollArea;
    scroll->setWidget(page);
    scroll->setWidgetResizable(true);
    tabs.addTab(scroll, title);
    return new QFormLayout{page};
}

int main(int argc, char** argv) {
    PageDump::select_platform(argc, argv);
    QApplication app{argc, argv};
    theme::apply();
    QTabWidget tabs;
    tabs.setWindowTitle("Qt Widgets Gallery");
    auto* states = add_page(tabs, "Status and icons");
    states->addRow("Plain", new StatusChip{"Ready"});
    auto* connected = new StatusChip{"Connected"};
    connected->set_colours(theme::connected_background(), theme::socket_text());
    states->addRow("StatusChip", connected);
    const auto show = [states](const QString& label, const QIcon& icon) {
        auto* sample = new QLabel;
        sample->setPixmap(icon.pixmap(QSize{24, 24}, sample->devicePixelRatioF()));
        states->addRow(label, sample);
    };
    show("Warning", issue_icon(theme::warning()));
    show("Error", issue_icon(theme::bad()));
    show("Information", journal_level_icon(theme::info(), false));
    show("Debug", journal_level_icon(theme::muted(), true));
    show("Expand", expand_icon(theme::muted()));
    show("Collapse", collapse_icon(theme::muted()));
    show("Recording / visible", recording_indicator(true));
    show("Recording / blink", recording_indicator(false));
    show("Transmission allowed", instrument_icon(Symbol::Antenna, theme::ok()));
    show("Transmission blocked", instrument_icon(Symbol::BlockedAntenna, theme::bad()));
    show("Interlock unknown", instrument_icon(Symbol::Antenna, theme::muted()));
    show("Satellites / valid", instrument_icon(Symbol::Satellite, theme::ok()));
    show("Satellites / acquiring", instrument_icon(Symbol::Satellite, theme::warning()));
    show("Satellites / unavailable", instrument_icon(Symbol::Satellite, theme::muted()));
    show("Satellite antenna fault", instrument_icon(Symbol::Satellite, theme::bad()));
    show("Ethernet / gigabit", instrument_icon(Symbol::Ethernet, theme::ok()));
    show("Ethernet / 100 Mbps", instrument_icon(Symbol::Ethernet, theme::warning()));
    show("Ethernet / other", instrument_icon(Symbol::Ethernet, theme::muted()));
    show("Connected", instrument_icon(Symbol::Joined, theme::socket_text()));
    show("Disconnected", instrument_icon(Symbol::Broken, theme::socket_text()));
    auto* disclosure = new QToolButton;
    disclosure->setCheckable(true);
    disclosure->setArrowType(Qt::RightArrow);
    QObject::connect(disclosure, &QToolButton::toggled, disclosure, [disclosure](bool open) {
        disclosure->setArrowType(open ? Qt::DownArrow : Qt::RightArrow);
    });
    states->addRow("Disclosure", disclosure);

    auto* const filters{add_page(tabs, "Filters")};
    const QList<CheckFilterButton::Option> modules{{"control", "Control"}, {"data", "Data"}, {"engine", "Engine"}};
    auto* const module_filter{new CheckFilterButton{"All modules", "Modules: %1", modules}};
    auto* const records{new QListWidget};
    for (const auto& module : modules) {
        auto* const item{new QListWidgetItem{module.title, records}};
        item->setData(Qt::UserRole, module.key);
    }
    QObject::connect(module_filter, &CheckFilterButton::selection_changed, records, [module_filter, records] {
        const auto selected{module_filter->selected()};
        for (int row{}; row < records->count(); ++row) {
            auto* const item{records->item(row)};
            item->setHidden(!selected.contains(item->data(Qt::UserRole).toString()));
        }
    });
    filters->addRow("Module", module_filter);
    filters->addRow(records);

    auto* colours = add_page(tabs, "Colours");
    const auto swatch = [colours](const QString& name, const QColor& colour) {
        auto* chip = new StatusChip{colour.name()};
        chip->set_colours(colour, colour.lightness() > 135 ? Qt::black : Qt::white);
        colours->addRow(name, chip);
    };
    const auto roles = QMetaEnum::fromType<QPalette::ColorRole>();
    const auto palette = app.palette();
    for (int i{}; i < QPalette::NColorRoles; ++i) {
        const auto role = static_cast<QPalette::ColorRole>(i);
        if (role == QPalette::NoRole) continue;
        const QString name = QString::fromLatin1(roles.valueToKey(i));
        swatch(name, palette.color(QPalette::Active, role));
        if (palette.color(QPalette::Disabled, role) != palette.color(QPalette::Active, role))
            swatch(name + " (disabled)", palette.color(QPalette::Disabled, role));
    }
    swatch("ok", theme::ok());
    swatch("warning", theme::warning());
    swatch("bad", theme::bad());
    swatch("muted", theme::muted());
    swatch("info", theme::info());
    swatch("tx", theme::tx());
    swatch("rx", theme::rx());
    swatch("connected_background", theme::connected_background());
    swatch("clock_not_set_background", theme::clock_not_set_background());
    swatch("clock_synced_background", theme::clock_synced_background());
    swatch("clock_warning_background", theme::clock_warning_background());
    swatch("clock_manual_background", theme::clock_manual_background());
    swatch("clock_warning_text", theme::clock_warning_text());
    swatch("socket_off_background", theme::socket_off_background());
    swatch("socket_connecting_background", theme::socket_connecting_background());
    swatch("socket_failed_background", theme::socket_failed_background());
    swatch("socket_busy_background", theme::socket_busy_background());
    swatch("socket_text", theme::socket_text());
    swatch("trace_i", theme::trace_i());
    swatch("trace_q", theme::trace_q());
    auto* primary = new QPushButton{"Apply"};
    auto* danger = new QPushButton{"Delete"};
    theme::mark_primary(primary);
    theme::mark_danger(danger);
    colours->addRow("Primary action", primary);
    colours->addRow("Destructive action", danger);
    tabs.resize(520, 680);

    QCommandLineParser parser;
    parser.addHelpOption();
    PageDump::add_options(parser);
    parser.process(app);
    PageDump dump;
    dump.read_options(parser);
    if (dump.is_enabled()) {
        for (const auto& [name, index] : {std::pair{"status", 0}, std::pair{"filter", 1}, std::pair{"colours", 2}}) {
            dump.add_page(name, [&tabs, index = index]() -> QWidget* {
                tabs.setCurrentIndex(index);
                return &tabs;
            });
        }
        dump.start();
    } else {
        tabs.show();
    }
    return app.exec();
}
