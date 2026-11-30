# QtBookConverter 0.8.8.1 — сборка и тестирование

1. Распакуйте архив. Создайте репозиторий GitHub и загрузите **содержимое** папки QtBookConverter в корень репозитория, включая скрытую папку `.github`.
2. Откройте Actions → Qt 6.11 full build → Run workflow. По умолчанию используется Qt 6.11.0; можно указать другую доступную версию 6.11.x. Запуск также выполняется при push и pull request.
3. Каждый runner устанавливает Qt, конфигурирует CMake, собирает Release, запускает CTest (включая roundtrip и conversion_matrix), устанавливает библиотеку в stage и проверяет подключение установленного пакета отдельным приложением.
4. На странице завершённого запуска в Artifacts скачайте пакет для нужной ОС. Пакет публикуется только после успешных тестов. Логи публикуются и при ошибках. Артефакты содержат библиотеку, заголовки, CMake package и импортную библиотеку Windows, но не Qt runtime. Для запуска нужны совместимые Qt Core и Xml, а для сборки потребителя — SDK Qt. На Windows добавьте папки bin пакета и Qt в PATH. На Linux/macOS при переносе пакета настройте поиск динамических библиотек согласно вашей системе.

Матрица: Ubuntu 24.04 x64 GCC, Windows 2022 x64 MSVC, macOS 15 ARM64 и Intel. Наличие runner и выбранного Qt kit зависит от GitHub и репозитория Qt; фактическая доступность не проверена. MinGW не включён в эту матрицу. Для локальной сборки с установленным SDK:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.11.0/kit -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release --prefix stage
```

Подключение: `find_package(QtBookConverter CONFIG REQUIRED)` и `target_link_libraries(myapp PRIVATE QtBookConverter::QtBookConverter)`. Укажите CMAKE_PREFIX_PATH для Qt и установленного пакета. Пример в tests/installed_consumer.

Локально проверены 27 автономных тестов Release; отчёт в reports/ctest-881-release.txt. Полная конфигурация не прошла из-за отсутствия Qt SDK; см. reports/qt-configure-881.txt. GitHub Actions не запускался, бинарные пакеты ещё не созданы. Матрица конвертации использует синтетические книги и не доказывает совместимость с внешними читалками.

Для 0.9.0: Qt 6.11.2, Python 3.12, setup-python: false в установщике Qt, фиксированная ревизия aqtinstall, кеш отключён. Матрица соответствует трём ранее собранным платформам (без Intel Mac). Новый тест extended_api запускается в полной сборке.
