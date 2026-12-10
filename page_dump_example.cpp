// Page snapshots: `page_dump_example --dump <dir>` writes summary.png and data.png offscreen and exits.
// The data page shows how a page waits for data that arrives later, here from a simulated worker.

#include <akwidgets/PageDump.h>
#include <akwidgets/StatusChip.h>
#include <akwidgets/Theme.h>

#include <QApplication>
#include <QCommandLineParser>
#include <QFormLayout>
#include <QLabel>
#include <QListWidget>
#include <QTabWidget>
#include <QTimer>

#include <memory>

using namespace akwidgets;

// Delivers its rows some time after a request, like a worker process.
class Worker final : public QObject {
    Q_OBJECT

public:
    void request() {
        QTimer::singleShot(300, this, [this] { emit rows_ready({"Session 1", "Session 2", "Session 3"}); });
    }

signals:
    void rows_ready(const QStringList& rows);
};

int main(int argc, char** argv) {
    PageDump::select_platform(argc, argv);
    QApplication app{argc, argv};
    theme::apply();

    QCommandLineParser parser;
    parser.addHelpOption();
    PageDump::add_options(parser);
    parser.process(app);
    PageDump dump;
    dump.read_options(parser);

    QTabWidget tabs;
    tabs.setWindowTitle("Page dump example");
    auto* summary = new QWidget;
    auto* form = new QFormLayout{summary};
    auto* state = new StatusChip{"Ready"};
    state->set_colours(theme::connected_background(), theme::socket_text());
    form->addRow("State", state);
    form->addRow("Language", new QLabel{"Текст на кириллице"});
    tabs.addTab(summary, "Summary");
    auto* list = new QListWidget;
    tabs.addTab(list, "Data");
    tabs.resize(420, 260);

    Worker worker;
    QObject::connect(&worker, &Worker::rows_ready, list, [list](const QStringList& rows) {
        list->clear();
        list->addItems(rows);
    });

    if (dump.is_enabled()) {
        dump.add_page("summary", [&tabs, summary]() -> QWidget* {
            tabs.setCurrentWidget(summary);
            return &tabs;
        });
        dump.add_page("data", [&tabs, &worker, list](const PageDump::Ready& ready) {
            tabs.setCurrentWidget(list);
            // A single-shot connection: the page is ready when the rows arrive.
            auto connection = std::make_shared<QMetaObject::Connection>();
            *connection = QObject::connect(&worker, &Worker::rows_ready, &tabs, [&tabs, ready, connection] {
                QObject::disconnect(*connection);
                ready(&tabs);
            });
            worker.request();
        });
        dump.start();
    } else {
        tabs.show();
        worker.request();
    }
    return app.exec();
}

#include "page_dump_example.moc"
