#include <akwidgets/PageDump.h>

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QLayout>
#include <QPixmap>
#include <QTimer>
#include <QWidget>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <utility>

namespace akwidgets {

namespace {

const QString dump_option{QStringLiteral("dump")};
const QString page_option{QStringLiteral("dump-page")};
const QString timeout_option{QStringLiteral("dump-timeout")};

// Layout requests and deferred updates posted after the page became ready get this long to run before the grab.
constexpr std::chrono::milliseconds settle_time{100};

}  // namespace

void PageDump::Ready::operator()(QWidget* widget) const {
    if (dump_) dump_->page_ready_(serial_, widget);
}

void PageDump::Ready::fail(const QString& reason) const {
    if (dump_) dump_->page_failed_(serial_, reason);
}

bool PageDump::select_platform(int argc, const char* const* argv) {
    const bool is_dump{std::any_of(argv + std::min(argc, 1), argv + argc, [](const char* argument) {
        return std::strcmp(argument, "--dump") == 0 || std::strncmp(argument, "--dump=", 7) == 0;
    })};
    if (!is_dump) return false;
    qputenv("QT_QPA_PLATFORM", "offscreen");
#ifdef Q_OS_WIN
    // The offscreen platform renders text with FreeType, which finds no fonts on Windows unless told where they are.
    if (!qEnvironmentVariableIsSet("QT_QPA_FONTDIR")) {
        const QDir windows{qEnvironmentVariable("WINDIR", QStringLiteral("C:/Windows"))};
        qputenv("QT_QPA_FONTDIR", windows.filePath(QStringLiteral("Fonts")).toLocal8Bit());
    }
#endif
    return true;
}

PageDump::PageDump(QObject* parent) : QObject{parent} {}

void PageDump::add_options(QCommandLineParser& parser) {
    parser.addOptions({
        {dump_option, QStringLiteral("Save the pages as PNG files into <dir> offscreen and exit."), QStringLiteral("dir")},
        {page_option, QStringLiteral("Dump only this page (repeatable)."), QStringLiteral("name")},
        {timeout_option, QStringLiteral("Seconds a page has to become ready (30)."), QStringLiteral("seconds")},
    });
}

void PageDump::read_options(const QCommandLineParser& parser) {
    if (!parser.isSet(dump_option)) return;
    directory_ = parser.value(dump_option);
    selected_ = parser.values(page_option);
    if (parser.isSet(timeout_option)) {
        bool is_number{};
        const double seconds{parser.value(timeout_option).toDouble(&is_number)};
        if (is_number && seconds > 0) timeout_ = std::chrono::milliseconds{static_cast<long long>(seconds * 1000)};
    }
}

void PageDump::add_page(const QString& name, Prepare prepare) {
    pages_.append({name, std::move(prepare)});
}

void PageDump::add_page(const QString& name, std::function<QWidget*()> prepare) {
    add_page(name, Prepare{[prepare = std::move(prepare)](const Ready& ready) { ready(prepare()); }});
}

void PageDump::start() {
    queue_.clear();
    if (!is_enabled()) {
        finish_soon_(QStringLiteral("no directory is given"));
        return;
    }
    if (pages_.isEmpty()) {
        finish_soon_(QStringLiteral("no pages are registered"));
        return;
    }
    for (const auto& name : selected_) {
        const auto found{std::find_if(pages_.cbegin(), pages_.cend(), [&name](const Page& page) { return page.name == name; })};
        if (found == pages_.cend()) {
            QStringList known;
            for (const auto& page : pages_) known.append(page.name);
            finish_soon_(QStringLiteral("unknown page \"%1\"; pages: %2").arg(name, known.join(QStringLiteral(", "))));
            return;
        }
        queue_.append(*found);
    }
    if (selected_.isEmpty()) queue_ = pages_;
    if (!QDir{}.mkpath(directory_)) {
        finish_soon_(QStringLiteral("cannot create the directory \"%1\"").arg(QDir::toNativeSeparators(directory_)));
        return;
    }
    QTimer::singleShot(0, this, &PageDump::run_next_);
}

void PageDump::run_next_() {
    if (is_finished_) return;
    if (queue_.isEmpty()) {
        finish_({});
        return;
    }
    const auto page{queue_.takeFirst()};
    const int serial{++serial_};
    current_ = page.name;
    is_waiting_ = true;
    QTimer::singleShot(timeout_, this, [this, serial, name = page.name] {
        if (serial == serial_ && is_waiting_) {
            finish_(QStringLiteral("page \"%1\" did not become ready in %2 s").arg(name).arg(timeout_.count() / 1000.0));
        }
    });
    page.prepare(Ready{this, serial});
}

void PageDump::page_ready_(int serial, QWidget* widget) {
    if (serial != serial_ || !is_waiting_ || is_finished_) return;
    is_waiting_ = false;
    const auto name{current_};
    if (!widget) {
        finish_(QStringLiteral("page \"%1\" has no widget").arg(name));
        return;
    }
    if (!widget->window()->isVisible()) widget->window()->show();
    QTimer::singleShot(settle_time, this, [this, name, widget = QPointer<QWidget>{widget}] { grab_(name, widget); });
}

void PageDump::page_failed_(int serial, const QString& reason) {
    if (serial != serial_ || !is_waiting_ || is_finished_) return;
    is_waiting_ = false;
    finish_(QStringLiteral("page \"%1\" failed: %2").arg(current_, reason));
}

void PageDump::grab_(const QString& name, QPointer<QWidget> widget) {
    if (is_finished_) return;
    if (!widget) {
        finish_(QStringLiteral("the widget of page \"%1\" was destroyed").arg(name));
        return;
    }
    QCoreApplication::sendPostedEvents();
    if (auto* const layout{widget->window()->layout()}) layout->activate();
    const QPixmap pixmap{widget->grab()};
    const auto path{QDir{directory_}.filePath(name + QStringLiteral(".png"))};
    if (pixmap.isNull()) {
        finish_(QStringLiteral("page \"%1\" has an empty widget").arg(name));
        return;
    }
    if (!pixmap.save(path, "PNG")) {
        finish_(QStringLiteral("cannot write \"%1\"").arg(QDir::toNativeSeparators(path)));
        return;
    }
    run_next_();
}

void PageDump::finish_soon_(const QString& error) {
    // QCoreApplication::exit() has no effect before the event loop runs.
    QTimer::singleShot(0, this, [this, error] { finish_(error); });
}

void PageDump::finish_(const QString& error) {
    if (is_finished_) return;
    is_finished_ = true;
    is_waiting_ = false;
    error_ = error;
    const int exit_code{error.isEmpty() ? 0 : 1};
    if (!error.isEmpty()) {
        std::fprintf(stderr, "dump: %s\n", error.toLocal8Bit().constData());
        std::fflush(stderr);
    }
    emit finished(exit_code);
    QCoreApplication::exit(exit_code);
}

}  // namespace akwidgets
