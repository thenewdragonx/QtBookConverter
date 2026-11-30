# QtBookConverter 0.6.13
C++20, Qt 6.11 Core/Xml. Windows DLL, Linux SO, macOS DYLIB. Public C/C++ API unchanged from 0.1.0.

Build: `cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.11/kit`, then `cmake --build build --config Release` and `ctest --test-dir build -C Release --output-on-failure`.
Install: `cmake --install build --config Release --prefix /path/to/install`.

New: native raw DEFLATE decoder (stored, fixed and dynamic Huffman blocks), ZIP method 8 input, CRC validation, ZIP directory bounds and expansion limits (128 MiB per entry, 256 MiB total), FB2 document identifier and percent-encoded EPUB paths. Output ZIP still uses stored entries. No ZIP64, encrypted ZIP or DRM. FB2/EPUB remain paragraph-oriented; images, styles, chapter structure and full schema compliance are not implemented. DJVU/MOBI/AZW/AZW3 remain unsupported. This is not a full Calibre port.

Decoder compiled with g++ C++20 and passed 24 reference streams and truncated-stream checks. Full Qt build and integration tests not run: Qt 6.11 SDK unavailable.

## 0.4.0
Internal chapter and image model; EPUB 2/3 package input and EPUB 3 output;
FB2 binary images (PNG/JPEG/GIF), cover metadata, annotation and publisher;
basic inline markup and links; generated flat EPUB navigation. Public headers unchanged.
Limitations: CSS, fonts, tables, original NCX/nav hierarchy, SVG, complex FB2
structures and complete schema compliance are not supported. EPUB output uses
one XHTML spine item. Links and chapter boundaries are best-effort. No DRM.
Qt integration and schema validation have not been run in this environment.

## 0.4.0 — experimental MOBI support

Adds standalone PalmDOC decoder and literal/space-pair encoder, BOOKMOBI PDB record handling, MOBI 6 writer, UTF-8 and Windows-1252 reading, EXTH author/publisher/description. Reader accepts unencrypted legacy MOBI with well-formed XHTML and no trailing record data; HUFF/CDIC, KF8, arbitrary HTML, images and DRM are unsupported. Image export is rejected rather than silently discarded. Image import is not preserved. Encoder does not yet search LZ77 matches. Output compatibility with external readers is unverified. Public API unchanged. Standalone PalmDOC test passed with g++ C++20; Qt build not run (Qt unavailable).

## 0.5.0 — experimental legacy AZW / MOBI
Legacy unencrypted AZW (BOOKMOBI) uses the MOBI codec; KF8/AZW3, DRM and HUFF/CDIC remain unsupported. PalmDOC now searches for LZ77 matches (2047-byte window, up to 10 bytes). JPEG/PNG/GIF records and EXTH cover offset are mapped to the internal book model; EXTH ASIN is parsed internally but is not preserved across conversions. XHTML input remains required. Image mapping and AZW interoperability are unverified: Qt 6.11 is unavailable in the test environment. No external converter or codec dependency is introduced. Standalone PalmDOC tests cover random data, repeated data and malformed distance.

## 0.6.0 — partial KF8 milestone
Standalone unencrypted MOBI 8 PDB/header and FDST flow range inspector. This is not an AZW3 converter: INDX/TAGX, skeleton/fragment reconstruction, CSS, hybrid files and writing are not implemented. Public supported(Azw3) remains false. The diagnostic executable qbc_kf8inspect prints byte ranges, not decoded text. Synthetic layout tests only; real-world compatibility not established. Build standalone with `c++ -std=c++20 -Isrc tools/kf8inspect.cpp src/kf8.cpp -o kf8inspect`.

## 0.6.1 — partial KF8 milestone
Native extraction of FDST flows from standalone unencrypted KF8 with uncompressed or PalmDOC text records. Raw flows are not reconstructed XHTML. INDX/TAGX, SKEL/FRAG, HUFF/CDIC, trailing record data, resource resolution and AZW3 conversion remain unsupported. Public API unchanged. No claim of compatibility with real-world AZW3 files.

## 0.6.2 — index primitives (partial)
Adds TAGX descriptor parsing, INDX/IDXT entry slicing, and a bounded skeleton assembly helper using explicit original-skeleton offsets. These are internal primitives, tested with synthetic records only. Actual KF8 tag value decoding, SKEL/FRAG index interpretation and integration with the converter remain unimplemented. AZW3 conversion is still unsupported. No public header changes.

## 0.6.3 — KF8 index decoding
Adds bounded forward VWI decoding and TAGX control-byte interpretation, including multi-value tags and byte-count overflow groups. Synthetic tests only. Real SKEL/FRAG mapping, CSS/image extraction and public AZW3 conversion remain unimplemented. No change to public headers. Full Qt build not verified.

## 0.6.4
Experimental linked INDX decoding, CNCX length-prefixed strings and chapter assembly from normalized ranges. Raw SKEL/FRAG tag mapping, CSS/resources/link rewriting and public AZW3 conversion remain unimplemented. CNCX zero padding is accepted only at the end; only the tested index layout is supported. Synthetic tests do not establish compatibility with real KF8 books.

## 0.6.5
Experimental SKEL/FRAG tag interpretation for a strict synthetic subset, with
bounded chapter assembly and Kindle base-32 identifier decoding. Assumes sequential
fragment storage and insertion offsets relative to original skeleton coordinates.
These assumptions are not validated against real KF8 books. No public AZW3
conversion, resource extraction, CSS preservation or link rewriting yet.

### 0.6.6 experimental KF8 input
Standalone UTF-8 MOBI8 only; experimental index-based chapter reconstruction and image/EXTH extraction. AZW3 input is accepted by convert and metadata; supported() remains a bidirectional capability check. CSS flows are retained internally but not exported. kindle:embed images are mapped; kindle:pos and kindle:flow links are not restored. No DRM, HUFF/CDIC, hybrid files or AZW3 output. Real-book interoperability is unverified.

### 0.6.7
Adds bounded removal of MOBI trailing record entries and UTF-8 overlap bytes before KF8 decompression. Chapter-local XHTML anchors now use distinct chapter namespaces. HUFF/CDIC, hybrid containers, Kindle position/flow links, CSS export and binary AZW3 writing remain unimplemented. Tests use synthetic records; real-book compatibility is not established.

## 0.6.8 — experimental HUFF/CDIC
Native C++20 decoder for compression 17480, wired into MOBI/AZW and standalone KF8 readers. Dictionary views borrow the input buffer. Limits: 64 MiB output, 64 recursion levels, bounded phrase expansion and dictionary size. Synthetic tests only; real-world HUFF/CDIC compatibility and Qt integration remain unverified. No HUFF encoder or hybrid container support.

## 0.6.9
Experimental hybrid MOBI/KF8 selection via EXTH 121 and BOUNDARY; relative KF8 record indices and shared legacy image records. MOBI/AZW imports prefer KF8 when present. Synthetic tests only; real hybrid files, alternate resource layouts, CSS, kindle:pos/flow and TOC restoration remain unverified or unimplemented. No fallback on malformed KF8. Public API unchanged.

### 0.6.10 (experimental)
Added bounded Kindle flow/embed URI parsing and export of referenced CSS flows into EPUB. Class and inline style attributes are retained for supported elements. CSS is copied verbatim and applied globally to the merged EPUB document; CSS resource URLs, selector scoping, kindle:pos, original NCX hierarchy and hybrid fallback are not implemented. Qt-dependent changes are not build-verified in this environment. Standalone URI tests passed.

### 0.6.11 (partial milestone)
Adds strict parsing of Kindle position URIs into fragment ID and byte offset, with overflow and malformed-input checks. Does not yet resolve these positions into XHTML anchors. For MOBI/AZW input, attempts legacy reading if KF8 header detection, decoding or XHTML preflight throws std::runtime_error; explicit AZW3 input remains strict. This preflight decodes KF8 twice on success. Qt integration is not build-verified. CSS URL rewriting/scoping, NCX restoration and AZW3 writing remain pending. Standalone position and flow/embed tests passed with g++ C++20.

### 0.6.12 (partial milestone)
Track reconstructed chapter byte ranges for each fragment, using the existing restricted SKEL/FRAG layout and zero-based fragment index assumption. Resolve parsed Kindle positions to chapter and byte offset with bounds checks. No XHTML anchor insertion, NCX hierarchy, CSS rewriting or fallback optimization yet. Real-file compatibility is unverified.

## 0.6.13
Experimental positional hyperlink rewriting before Qt XML rendering. Targets are
approximated by the nearest preceding supported opening tag, not exact text
positions. Existing simple IDs are reused; new IDs are inserted into start tags
and edits applied in descending byte order. Unsupported declarations (including
DOCTYPE), prefixed tags and unresolved references are not handled. NCX, CSS URL
rewriting and fallback optimization remain pending. Synthetic anchor test passed
with g++ C++20; Qt integration and real books not tested (Qt SDK unavailable).

### 0.6.14
Experimental CSS resource rewriting for KF8: literal Kindle URIs in url() and quoted @import are mapped to exported image filenames or explicitly typed CSS flows. Comments, ordinary strings and unresolved references are preserved. Imported CSS flows are collected once; CSS escape syntax and full CSS parsing are not supported. Imported styles are still globally linked by the existing EPUB writer. NCX and fallback optimization remain pending. Standalone CSS tests pass; Qt 6.11 integration and real-book tests were not run.

## 0.6.15
Experimental NCX tags 3/4/6 and CNCX labels; optional navigation parsing. Targets resolve to chapter and byte offset. EPUB navigation integration and real-book validation pending.

### 0.6.16
Experimental KF8 TOC targets share the XHTML anchor pass. EPUB 3 output includes nested nav.xhtml and a compatibility toc.ncx with OPF manifest/spine references. If an NCX target has no valid chapter, use the chapter list; if only its anchor is unavailable, link to the chapter start. EPUB 2 package output is not implemented. Standalone epubtoc and kf8anchors tests passed; full Qt 6.11 build unavailable (Qt6Config.cmake missing). Real AZW3 conversion not tested.

## 0.7.0 — experimental KF8 container writer

`src/kf8writer.h` exposes an internal C++20 writer for a single prepared XHTML document, optional CSS flows, images and EXTH metadata. It writes PDB, PalmDOC-compressed text records, MOBI8 and FDST. The output is limited to 64 MiB. Resource URIs must be prepared by the caller. No SKEL/FRAG/INDX/NCX generation yet; no public conversion API integration. This is an experimental container, not a verified Kindle-compatible AZW3 export. The standalone roundtrip test passed with the project's own decoder; external readers and full Qt build were not tested.

## 0.7.1 — experimental index writer
Internal C++20 VWI, TAGX, INDX/IDXT and CNCX encoders with record splitting and bounds checks. The linked index layout is a subset matching our decoder; full Kindle header metadata and independent compatibility are not verified. SKEL/FRAG tag schemas can be encoded but automatic chapter layout and container integration are not implemented. No public API changes.

### 0.7.2
Experimental multi-chapter writer: supply `Kf8WriteInput::chapters` instead of `xhtml`. Each chapter uses an empty skeleton and one complete XHTML fragment, with byte offsets and linked SKEL/FRAG indices. This layout is tested against the internal reader only; independent Kindle compatibility is unverified. `writeKindlePosition` formats a zero-based fragment ID and byte offset; automatic link rewriting and NCX writing are not yet implemented. Public conversion API remains unchanged.

### 0.7.3
Experimental NCX writing using the existing decoder's tag subset (3: CNCX title, 4: depth, 6: fragment/byte offset). `Kf8WriteInput::toc` accepts zero-based chapter and UTF-8 byte offsets. Empty navigation generates flat chapter titles. Single XHTML input now uses the same SKEL/FRAG layout as multiple chapters. Invalid hierarchy, out-of-range offsets and UTF-8 continuation-byte targets are rejected. The NCX header includes the CNCX record count and MOBI8 points to the index. Internal round-trip tests only; independent Kindle compatibility and public converter integration remain unverified.

### 0.7.4 — optional URI preparation
Set `chapterPaths`, `imagePaths`, and `cssPaths` parallel to the corresponding vectors in `Kf8WriteInput`. Names are exact URI keys, not filesystem paths; relative path normalization, XML entity decoding, percent decoding and embedded style elements are not supported. Unknown references remain unchanged. Duplicate IDs or resource names are rejected. Fixed-width seven-digit Base32 position fields allow cyclic chapter links without iterative offset changes. Explicit TOC byte offsets are adjusted after rewriting; offsets inside replaced attributes are rejected. Without path vectors, previous behavior is retained. CSS url() and quoted @import use the same exact resource map. This is an experimental internal writer, not yet exposed through convert().

### 0.7.5 — experimental public AZW3 output
`convert()` now dispatches AZW3 output to the native KF8 writer; the existing C API uses the same dispatch. The adapter maps normalized chapter IDs, images, cover, available CSS and metadata, and uses existing internal TOC targets or chapter-title fallback. The input readers still discard some source styling and navigation (notably EPUB navigation/CSS); full relative URI normalization is not implemented. Duplicate global IDs are rejected. Qt integration and the added public roundtrip test require Qt 6.11 and have not been compiled here. Independent Kindle compatibility is unverified.

### 0.8.0 — DjVu structural inspection
Internal `inspectDjvu` reads AT&T/FORM, DJVU/DJVM, INFO dimensions and DPI, chunk offsets and the uncompressed DIRM prefix. Physical page order is not necessarily directory order. DIRM compressed data, external pages, BZZ/ZP/JB2/IW44 and text decoding are not implemented. Public conversion support is unchanged. Limits: nesting 16, chunks 1 million. Synthetic tests only.

### 0.8.1 — DjVu TXTa
Internal `extractDjvuText` extracts uncompressed UTF-8 text in physical page order.
It distinguishes absent, empty plain, and compressed text layers; malformed lengths,
UTF-8 and duplicate text chunks are rejected. Optional text-zone geometry is ignored.
TXTz, indirect documents, DIRM ordering and public conversion remain unsupported.
Standalone test: `g++ -std=c++20 -Isrc tests/djvutext_test.cpp src/djvutext.cpp src/djvu.cpp -o djvutext_test && ./djvutext_test`.

### 0.8.2 — пять основных форматов
DJVU отложен; внутренние модули сохранены. Автоматическое определение входа проверяет содержимое EPUB, FB2 и BOOKMOBI/KF8. MOBI и AZW без KF8 различаются только по расширению. Выходной формат Auto определяется по расширению. Добавлена проверка совпадения канонических путей. Тест conversion_matrix проверяет 20 направлений на синтетической книге, заголовок и сохранение текстового маркера. Это не проверка полной совместимости с внешними читалками. Полная сборка и матрица требуют Qt 6.11 SDK.

```
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.11 -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### 0.8.3 — изображения и обложки (экспериментально)
Единое распознавание JPEG, PNG, GIF по сигнатуре; проверка MIME и Base64 при импорте EPUB/FB2. Существующие механизмы EXTH и EPUB/FB2 cover сохранены. SVG переносится как ресурс между EPUB и FB2; при экспорте в Kindle возвращается ошибка вместо молчаливой потери. Растеризация, проверка пикселей, inline SVG и полная совместимость внешних книг не реализованы. Тест матрицы дополнен GIF и проверкой обложки. Полная проверка требует Qt 6.11.

### 0.8.4 — базовое форматирование
Сохранение заголовков XHTML, списков, таблиц, span, u, цитат и простых атрибутов. Для FB2 списки преобразуются в текстовые абзацы, простые inline CSS декларации span преобразуются в strong/emphasis/strikethrough. Полный CSS cascade, внешние стили EPUB, шрифты и точная визуальная совместимость не реализованы. Qt-зависимая интеграция требует проверки с Qt 6.11.

### 0.8.5 — навигация (экспериментальная)
Чтение EPUB NAV/NCX, резервное оглавление по заголовкам XHTML, фильтрация отсутствующих целей и нормализация уровней. Используется существующий экспорт EPUB/KF8. Для FB2 и MOBI/AZW сохраняются заголовки и обычные ссылки, но полноценная нативная иерархия FB2 и бинарные filepos/INDX MOBI не реализованы. Qt-зависимая интеграция требует проверки с Qt 6.11.

## 0.8.6 — метаданные (экспериментальная версия)
BookInfo расширен: description, publisher, isbn, date, rights, series,
seriesIndex, subjects. Options::metadataOverride — необязательный указатель
на полный набор замещающих метаданных, действительный до завершения convert.
Для частичного редактирования сначала прочитайте metadata(), измените поля,
затем передайте указатель. ABI C++ изменился: пересоберите клиент.
C API: qbc_metadata_json возвращает UTF-8 JSON; освобождайте строку через
qbc_free_string, результат через qbc_free. C API редактирования пока нет.
EPUB: DC date, rights, subject, ISBN (urn:isbn), collection/group-position.
FB2: чтение жанров, ISBN, года и серии; запись ISBN, года и серии.
MOBI/AZW/KF8: EXTH 104/105/106/109/112/524. EXTH 112 используется как
источник идентификатора (не ASIN); это не универсальный стандарт UUID.
Серии Kindle, запись жанров FB2, роли авторов, подзаголовки, переводчики,
редакторы и множественные идентификаторы пока не реализованы.
Проверен автономный KF8 roundtrip с расширенными метаданными, включая UTF-8.
Qt 6.11 отсутствует в среде проверки: интеграция Qt и матрица форматов не проверены.

### 0.8.7 — Производительность

PalmDOC: поиск совпадений по хешу трёх байтов с кольцевой цепочкой на 2048 позиций вместо полного перебора окна. Дополнительная память 48 КиБ на 64-битной платформе. DEFLATE: блочное копирование несжатых блоков. ZIP: табличный CRC32. Чтение входного файла ограничено 128 МиБ даже при изменении размера файла после открытия; передача Book в writer перемещением.

Тест `performance_roundtrip` измеряет время кодирования PalmDOC на трёх синтетических наборах по 1 МиБ и проверяет обратное декодирование. Это не измерение полной конвертации или пикового RSS. Qt 6.11 в среде разработки отсутствует; изменения Qt не скомпилированы. Потоковый ZIP, HUFF/CDIC и многопоточность не изменены. Автоопределение формата всё ещё может повторно читать входной файл.

## 0.8.8
Автономная сборка: cmake -S . -B build -DQBC_STANDALONE_TESTS=ON -DCMAKE_BUILD_TYPE=Debug. Затем cmake --build build и ctest --test-dir build --output-on-failure. Опция QBC_SANITIZERS включает ASan/UBSan для GCC/Clang. CI для трех ОС не запускался. Qt 6.11 отсутствует. 27 автономных тестов пройдены; первоначальный прогон с санитайзерами также 27/27, повторная полная сборка прервана по тайм-ауту. Изменений кодеков и API нет.

## 0.8.8.1
Полная CI-сборка Qt 6.11: см. [CI-RU.md](CI-RU.md).

## 0.8.9
Расширение API без изменения существующих структур: версия C++, список форматов, C-определение формата и полная замена метаданных через JSON. См. API-RU.md и QtBookConverter.pro. Полная Qt-сборка требует проверки CI.

## 0.9.0 — предварительная версия
Добавлены `convertEx`, `qbc_convert_ex`, коды ошибок, поэтапный прогресс, кооперативная отмена и интеграционный тест `extended_api` (включая восемь параллельных конвертаций). Подробности в API-RU.md. DJVU остаётся экспериментальным и не входит в поддерживаемые форматы. CI использует Qt 6.11.2 и Python 3.12 только для установки SDK; три платформы, macOS ARM64. Полная сборка этой версии требует проверки в CI.

## 0.9.1 — контроль длительных операций
Внутренние контрольные точки PalmDOC, DEFLATE, HUFF/CDIC, CRC32 и обхода XML повторяют текущий процент через каждые 4096 проверок. Callback должен допускать повторные значения. Отмена кооперативная, не прерывает отдельные вызовы Qt или все операции KF8. Контекст thread_local изолирован между потоками. Запись в один путь из нескольких заданий не поддерживается. XML ограничен 64 МиБ, обход жанров — 128 уровнями; прежние лимиты ZIP и входа сохранены. Это не глобальный лимит памяти процесса. ASan/UBSan: QBC_SANITIZERS=ON; TSan: QBC_TSAN=ON, отдельно. Новый workflow Sanitizers проверяет автономные модули. Полная Qt-сборка требует SDK 6.11.2.

## 0.9.2 — совместимость

Уточнён выбор основного идентификатора EPUB, добавлено чтение метаданных серии EPUB 2 (Calibre), проверки manifest и XHTML body, ограничение фактической глубины NAV/NCX. Сохраняются именованные HTML-якоря, признаки ссылок на сноски, атрибуты изображений в XHTML и язык EPUB. Матрица включает два FB2-источника, 40 перекрёстных преобразований, проверки XML, уникальности ID и внутренних ссылок. EPUB записывается как EPUB 3; отдельный экспорт EPUB 2 не добавлен. Полная валидация EPUBCheck, FB2 XSD и Kindle не выполнена. Сноски не преобразуются в отдельные специализированные тела FB2; полное сохранение CSS и нативной навигации MOBI не гарантируется. См. reports/0.9.2-*.txt.
