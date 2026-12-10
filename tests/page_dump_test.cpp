#include <akwidgets/PageDump.h>

#include <QCommandLineParser>
#include <QFile>
#include <QImage>
#include <QLabel>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

#include <chrono>
#include <optional>
#include <utility>

namespace {

using akwidgets::PageDump;
using namespace std::chrono_literals;

class PageDumpTest final : public QObject {
    Q_OBJECT

private slots:
    void detects_dump_argument() {
        const char* const dump[]{"app", "--dump", "out"};
        const char* const assigned[]{"app", "--dump=out"};
        const char* const plain[]{"app", "--dumper", "--dump-page", "x"};
        QVERIFY(PageDump::select_platform(3, dump));
        QVERIFY(PageDump::select_platform(2, assigned));
        QVERIFY(!PageDump::select_platform(4, plain));
    }

    void reads_options() {
        QCommandLineParser parser;
        PageDump::add_options(parser);
        parser.process(QStringList{"app", "--dump", "out", "--dump-page", "a", "--dump-page", "b", "--dump-timeout", "2"});
        PageDump dump;
        dump.read_options(parser);
        QVERIFY(dump.is_enabled());
        QCOMPARE(dump.directory(), QString{"out"});
    }

    void writes_sync_and_async_pages() {
        QTemporaryDir directory;
        QLabel sync_label{"Sync page"};
        QLabel async_label;
        sync_label.resize(160, 40);
        async_label.resize(200, 60);
        PageDump dump;
        dump.set_directory(directory.filePath("pages"));
        dump.add_page("sync", [&sync_label]() -> QWidget* { return &sync_label; });
        dump.add_page("async", [&async_label](const PageDump::Ready& ready) {
            QTimer::singleShot(50ms, &async_label, [&async_label, ready] {
                async_label.setText("Data arrived");
                ready(&async_label);
            });
        });
        QSignalSpy finished{&dump, &PageDump::finished};
        dump.start();
        QTRY_COMPARE(finished.size(), 1);
        QCOMPARE(finished.front().front().toInt(), 0);
        QVERIFY(dump.error().isEmpty());
        for (const auto& [name, size] : {std::pair{"sync", QSize{160, 40}}, std::pair{"async", QSize{200, 60}}}) {
            const auto path{directory.filePath(QString{"pages/%1.png"}.arg(name))};
            QVERIFY(QFile{path}.size() > 0);
            QCOMPARE(QImage{path}.size(), size);
        }
    }

    void selects_pages() {
        QTemporaryDir directory;
        QLabel label{"Page"};
        PageDump dump;
        dump.set_directory(directory.path());
        dump.set_selected_pages({"second"});
        dump.add_page("first", [&label]() -> QWidget* { return &label; });
        dump.add_page("second", [&label]() -> QWidget* { return &label; });
        QSignalSpy finished{&dump, &PageDump::finished};
        dump.start();
        QTRY_COMPARE(finished.size(), 1);
        QCOMPARE(finished.front().front().toInt(), 0);
        QVERIFY(!QFile::exists(directory.filePath("first.png")));
        QVERIFY(QFile::exists(directory.filePath("second.png")));
    }

    void reports_failures_data() {
        QTest::addColumn<QString>("failure");
        QTest::addColumn<QString>("message");
        QTest::newRow("unknown page") << "unknown" << "unknown page \"missing\"; pages: page";
        QTest::newRow("timeout") << "timeout" << "page \"page\" did not become ready in 0.2 s";
        QTest::newRow("failed") << "failed" << "page \"page\" failed: no data";
        QTest::newRow("no widget") << "null" << "page \"page\" has no widget";
        QTest::newRow("write") << "write" << "cannot create the directory";
    }

    void reports_failures() {
        QFETCH(QString, failure);
        QFETCH(QString, message);
        QTemporaryDir directory;
        QLabel label{"Page"};
        PageDump dump;
        dump.set_directory(directory.path());
        dump.set_timeout(200ms);
        if (failure == "unknown") dump.set_selected_pages({"missing"});
        if (failure == "write") {
            // A file stands where the directory should be.
            QFile blocker{directory.filePath("file")};
            QVERIFY(blocker.open(QIODevice::WriteOnly));
            dump.set_directory(directory.filePath("file/pages"));
        }
        std::optional<PageDump::Ready> pending;
        dump.add_page("page", [&](const PageDump::Ready& ready) {
            if (failure == "timeout") pending = ready;
            else if (failure == "failed") ready.fail("no data");
            else if (failure == "null") ready(nullptr);
            else ready(&label);
        });
        QSignalSpy finished{&dump, &PageDump::finished};
        dump.start();
        QTRY_COMPARE(finished.size(), 1);
        QCOMPARE(finished.front().front().toInt(), 1);
        QVERIFY2(dump.error().startsWith(message), qPrintable(dump.error()));
        if (pending) {
            // A late readiness after the timeout changes nothing.
            (*pending)(&label);
            QTest::qWait(150);
            QCOMPARE(finished.size(), 1);
            QVERIFY(!QFile::exists(directory.filePath("page.png")));
        }
    }
};

}  // namespace

QTEST_MAIN(PageDumpTest)
#include "page_dump_test.moc"
