# Qt Widgets

Компоненты для настольных приложений на C++17 и Qt Widgets 6.8+. Заголовки доступны через CMake-цель `akwidgets::widgets`. Подключите репозиторий как подкаталог или через FetchContent с фиксацией версии.

```cmake
add_subdirectory(third_party/qt-widgets)
target_link_libraries(my_app PRIVATE akwidgets::widgets)
```

- `<akwidgets/CheckFilterButton.h>` — выпадающий фильтр с независимыми галочками и общим пунктом выбора. `Option` хранит ключ и подпись, `selected()` возвращает ключи, а `selection_changed` сообщает об изменении. `set_options()` обновляет список и сохраняет выбранные ключи, которые ещё доступны. Если совпадений больше нет, фильтр выбирает все новые варианты. `set_option_visible()` управляет видимостью отдельного пункта.
- `<akwidgets/StatusChip.h>` — текстовое поле состояния. По умолчанию использует палитру приложения. Методы `set_colours(background, text)` и `clear_colours()` управляют цветной подложкой.
- `<akwidgets/Theme.h>` — тёмная палитра Fusion и цвета состояний. Приложение вызывает `akwidgets::theme::apply()` после создания QApplication и до создания первого окна.
- `<akwidgets/Icons.h>` — значки журнала и записи, связи, антенны, спутника и Ethernet. Приложение выбирает состояние, цвет и доступное текстовое описание. Функции рисования приборных значков используют систему координат 18×18. Сохраняйте и восстанавливайте состояние QPainter вокруг их вызова.

## Галерея

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt
cmake --build build --config Release
```

Запустите `widget_gallery` из каталога сборки (в Visual Studio — из `Release`). Библиотеки Qt должны быть доступны приложению. Вкладки показывают состояния значков, фильтр списка по модулям и образцы цветов.

Запустите тесты виджетов командой `ctest --test-dir build -C Release --output-on-failure`.
