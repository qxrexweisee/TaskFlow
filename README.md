# TaskFlow — менеджер задач

TaskFlow — настольное приложение для управления личными задачами. Проект написан на C++20 с использованием Qt 6 Widgets и CMake.

## Возможности

- создание, редактирование и удаление задач;
- описание, срок выполнения и приоритет задачи;
- статусы «Новая», «В процессе» и «Выполнена»;
- поиск по названию и описанию;
- фильтрация по статусу;
- статистика по общему количеству, активным и выполненным задачам;
- визуальное выделение приоритетов и просроченных задач;
- автоматическое сохранение данных в JSON.

## Требования

- Windows 10/11 x64;
- C++20;
- Qt 6.12.x (комплект MSVC 2022 64-bit);
- MSVC v143 x64;
- CMake 3.16 или новее.

## Сборка в Windows

Откройте **x64 Native Tools Command Prompt** и активируйте MSVC v143 (путь может отличаться в зависимости от установки Visual Studio):

```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x64 -vcvars_ver=14.44
```

Перейдите в папку проекта и настройте сборку (при необходимости измените путь к Qt):

```bat
cmake -S . -B build -G "NMake Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/msvc2022_64"
cmake --build build
```

Перед запуском приложения добавьте DLL Qt в `PATH`:

```bat
set PATH=C:\Qt\6.12.1\msvc2022_64\bin;%PATH%
build\TaskFlow.exe
```

## Тесты

```bat
set PATH=C:\Qt\6.12.1\msvc2022_64\bin;%PATH%
ctest --test-dir build --output-on-failure
```

## Структура проекта

- `src/models` — модель задачи;
- `src/core` — бизнес-логика и управление задачами;
- `src/storage` — загрузка и сохранение JSON;
- `src/gui` — главное окно и диалог редактирования;
- `tests` — тесты ядра приложения.
