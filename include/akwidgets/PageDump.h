#pragma once

// Page snapshots for checking a GUI without a desktop. With `--dump <dir>` the application registers its pages, each
// page prepares itself (selects a tab, waits for its data) and reports readiness, and the widget it names is grabbed
// into <dir>/<name>.png after the layout has settled. The application then exits with 0, or with 1 and a message on
// stderr when a page is unknown, does not become ready in time, fails or cannot be written.

#include <QCommandLineOption>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

#include <chrono>
#include <functional>

class QCommandLineParser;
class QWidget;

namespace akwidgets {

class PageDump final : public QObject {
    Q_OBJECT

public:
    // The readiness of one page. Copies refer to the same page; calls after the page has finished are ignored.
    class Ready {
    public:
        // The page is ready: grab the widget, showing its window first if it is hidden.
        void operator()(QWidget* widget) const;
        // The page cannot be prepared: stop the dump with this reason.
        void fail(const QString& reason) const;

    private:
        friend class PageDump;
        Ready(PageDump* dump, int serial) : dump_{dump}, serial_{serial} {}

        QPointer<PageDump> dump_;
        int serial_;
    };

    using Prepare = std::function<void(Ready)>;

    // Call first in main(), before QApplication: when the arguments contain --dump, selects the offscreen platform
    // so that no window appears on the desktop. Returns whether the dump was requested.
    static bool select_platform(int argc, const char* const* argv);

    explicit PageDump(QObject* parent = nullptr);

    // --dump <dir>, --dump-page <name> (repeatable: only these pages) and --dump-timeout <seconds>.
    static void add_options(QCommandLineParser& parser);
    // Reads the options of a parser that has processed the arguments.
    void read_options(const QCommandLineParser& parser);

    [[nodiscard]] bool is_enabled() const { return !directory_.isEmpty(); }
    [[nodiscard]] QString directory() const { return directory_; }
    void set_directory(const QString& directory) { directory_ = directory; }
    void set_selected_pages(const QStringList& names) { selected_ = names; }
    // The time a page has to report readiness; 30 s by default.
    void set_timeout(std::chrono::milliseconds timeout) { timeout_ = timeout; }

    // A page whose preparation finishes later: it calls the Ready it receives, possibly from a slot.
    void add_page(const QString& name, Prepare prepare);
    // A page prepared synchronously: the function returns the widget to grab.
    void add_page(const QString& name, std::function<QWidget*()> prepare);

    // Starts dumping from the event loop: call before QApplication::exec(). The application exits when it finishes.
    void start();

    // The reason of the last failure, empty on success.
    [[nodiscard]] QString error() const { return error_; }

signals:
    void finished(int exit_code);

private:
    struct Page {
        QString name;
        Prepare prepare;
    };

    void run_next_();
    void page_ready_(int serial, QWidget* widget);
    void page_failed_(int serial, const QString& reason);
    void grab_(const QString& name, QPointer<QWidget> widget);
    void finish_soon_(const QString& error);
    void finish_(const QString& error);

    QString directory_;
    QStringList selected_;
    std::chrono::milliseconds timeout_{std::chrono::seconds{30}};
    QList<Page> pages_;
    QList<Page> queue_;
    QString current_;
    int serial_{};
    bool is_waiting_{};
    bool is_finished_{};
    QString error_;
};

}  // namespace akwidgets
