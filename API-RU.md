# API 0.8.9 (предварительный)

Сборка: CMake по README и CI-RU.md либо qmake6 QtBookConverter.pro && make (MSVC: nmake). Используйте Qt 6.11 и C++20. qmake-проект не проверен локально.

C++: BookConverter::version(), supportedFormats(), detectFormat(), supported(), metadata(), convert(). Options::metadataOverride — указатель на BookInfo, действительный до возврата convert. Полная замена метаданных, не частичное обновление.

C: qbc_version() возвращает статическую строку, не освобождать. qbc_supported() возвращает 0/1; qbc_detect_format() возвращает QBC_AUTO при неизвестном формате. qbc_convert_with_metadata() принимает UTF-8 JSON, NULL сохраняет исходные метаданные. Отсутствующие поля очищаются; неизвестные поля игнорируются. Для частичного изменения сначала получить JSON через qbc_metadata_json и изменить нужные поля. qbc_free_string освобождает JSON, qbc_free освобождает ошибку. success=0 означает ошибку, error может быть NULL при нехватке памяти. Не освобождать память стандартным free вызывающего приложения.

Пример C: qbc_result r = qbc_convert_with_metadata("in.fb2", "out.epub", QBC_FB2, QBC_EPUB, 0, "{\"title\":\"New title\",\"authors\":[\"Author\"]}"); qbc_free(&r);

Старые сигнатуры и структуры сохранены относительно 0.8.8.1; бинарная совместимость не подтверждена. Прогресс, отмена и стабильные числовые коды ошибок отложены.
