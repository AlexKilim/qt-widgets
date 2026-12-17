# Qt Widgets

Компоненты для настольных приложений на C++17 и Qt Widgets 6.8+. Заголовки доступны через CMake-цель `akwidgets::widgets`. Подключите репозиторий как подкаталог или через FetchContent с фиксацией версии.

```cmake
add_subdirectory(third_party/qt-widgets)
target_link_libraries(my_app PRIVATE akwidgets::widgets)
```

- `<akwidgets/CheckFilterButton.h>` — выпадающий фильтр с независимыми галочками и общим пунктом выбора. `Option` хранит ключ и подпись, `selected()` возвращает ключи, а `selection_changed` сообщает об изменении. `set_options()` обновляет список и сохраняет выбранные ключи, которые ещё доступны. Если совпадений больше нет, фильтр выбирает все новые варианты. `set_option_visible()` управляет видимостью отдельного пункта.
- `<akwidgets/TableColumns.h>` — ширина колонок `QTableView`. Конструктор делает все колонки интерактивными и снимает растяжение последней. `fit()` после заполнения подгоняет колонки, которые пользователь не менял: самый широкий элемент или заголовок плюс `padding`, не больше `max_auto_width`. Ручная ширина сохраняется при следующих вызовах `fit()`. Двойной щелчок по границе в шапке подгоняет колонку заново. Текст, обрезанный многоточием, показывается во всплывающей подсказке, если у ячейки нет своей.
- `<akwidgets/StatusChip.h>` — текстовое поле состояния. По умолчанию использует палитру приложения. Методы `set_colours(background, text)` и `clear_colours()` управляют цветной подложкой.
- `<akwidgets/Theme.h>` — тёмная палитра Fusion и цвета состояний. Приложение вызывает `akwidgets::theme::apply()` после создания QApplication и до создания первого окна.
- `<akwidgets/Icons.h>` — значки журнала и записи, связи, антенны, спутника и Ethernet. Приложение выбирает состояние, цвет и доступное текстовое описание. Функции рисования приборных значков используют систему координат 18×18. Сохраняйте и восстанавливайте состояние QPainter вокруг их вызова.
- `<akwidgets/PageDump.h>` — снимки страниц приложения в PNG без рабочего стола для проверки интерфейса, см. «Снимки страниц».

## Галерея

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt
cmake --build build --config Release
```

Запустите `widget_gallery` из каталога сборки (в Visual Studio — из `Release`). Библиотеки Qt должны быть доступны приложению. Вкладки показывают состояния значков, фильтр списка по модулям и образцы цветов.


## Снимки страниц

`PageDump` снимает страницы приложения в PNG без окна на рабочем столе. С аргументом `--dump <dir>` приложение регистрирует страницы и запускает снимки. Каждая страница готовит себя: выбирает вкладку и дожидается данных. После готовности механизм даёт раскладке устояться и снимает виджет через `QWidget::grab` в `<dir>/<имя>.png`. Затем приложение завершается с кодом 0. При неизвестной странице, тайм-ауте, отказе страницы или ошибке записи код выхода равен 1, а причина выводится в stderr строкой `dump: …`.

```cpp
int main(int argc, char** argv) {
    akwidgets::PageDump::select_platform(argc, argv);  // до QApplication
    QApplication app{argc, argv};
    QCommandLineParser parser;
    akwidgets::PageDump::add_options(parser);
    parser.process(app);
    akwidgets::PageDump dump;
    dump.read_options(parser);

    MainWindow window;
    if (dump.is_enabled()) {
        dump.add_page("summary", [&window]() -> QWidget* {
            window.show_summary();
            return &window;
        });
        dump.add_page("data", [&window](const akwidgets::PageDump::Ready& ready) {
            // ready(&window) — когда данные пришли, ready.fail("причина") — если их не будет.
            QObject::connect(&window, &MainWindow::data_shown, &window, [&window, ready] { ready(&window); });
            window.request_data();
        });
        dump.start();
    } else {
        window.show();
    }
    return app.exec();
}
```

- `select_platform()` вызывается первым в `main()`. Если в аргументах есть `--dump`, функция выбирает платформу `offscreen` через `QT_QPA_PLATFORM`: окна не появляются на экране, но проходят раскладку и отрисовку. Позже переменную задать нельзя, потому что платформу выбирает конструктор QApplication. В Windows функция также задаёт `QT_QPA_FONTDIR` каталогом системных шрифтов, иначе `offscreen` рисует текст пустыми прямоугольниками. Включите `plugins/platforms/qoffscreen.dll` в поставку приложения.
- `add_options()` добавляет `--dump <dir>`, `--dump-page <name>` и `--dump-timeout <seconds>`, а `read_options()` читает их после разбора. Остальные аргументы приложение разбирает как обычно. Без `--dump-page` снимаются все страницы в порядке регистрации. Без разбора аргументов используйте `set_directory()`, `set_selected_pages()` и `set_timeout()`.
- Синхронная страница возвращает виджет для снимка. Асинхронная страница получает `Ready` и вызывает его позже, например из слота при поступлении данных. Копии `Ready` относятся к одной странице, поздние вызовы после тайм-аута игнорируются. На готовность у страницы есть 30 секунд по умолчанию.
- Скрытое окно виджета показывается перед снимком. Размер снимка равен размеру виджета, поэтому задайте окну постоянный размер для сравнимых снимков.
- `start()` вызывается перед `app.exec()`. Механизм завершает приложение через `QCoreApplication::exit()` и посылает сигнал `finished(exit_code)`. Текст последней ошибки возвращает `error()`.

Пример `page_dump_example` снимает синхронную страницу и страницу с данными от имитации рабочего процесса. Галерея поддерживает тот же режим: `widget_gallery --dump out` записывает `status.png`, `filter.png` и `colours.png`.

Запустите тесты виджетов командой `ctest --test-dir build -C Release --output-on-failure`.

Перед отправкой изменений прогоните тесты в Debug. В Release проверки MSVC STL отключены, и разыменование пустого `std::optional` или выход индекса за границы там проходят незамеченными. В Debug такая проверка роняет тест, а её сообщение попадает в вывод CTest:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests\run_debug.ps1
```

Скрипт собирает `build\debug` генератором Visual Studio с отладочными библиотеками Qt. CMake и Qt он находит сам; Qt можно выбрать параметром `-QtDir` или переменной `QT_DIR`. Тот же скрипт запускает хук `pre-push`; включите его один раз на клон командой `git config core.hooksPath .githooks`.
