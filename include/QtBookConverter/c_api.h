#pragma once
#if defined(_WIN32)
# if defined(QBC_BUILD)
#  define QBC_API __declspec(dllexport)
# else
#  define QBC_API __declspec(dllimport)
# endif
#else
# define QBC_API __attribute__((visibility("default")))
#endif
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { QBC_AUTO, QBC_EPUB, QBC_FB2, QBC_DJVU, QBC_MOBI, QBC_AZW, QBC_AZW3 } qbc_format;
typedef struct { int success; char *error; } qbc_result;
QBC_API qbc_result qbc_convert(const char *input, const char *output, qbc_format from, qbc_format to, int overwrite);
/* JSON UTF-8; освобождать через qbc_free_string. */
QBC_API qbc_result qbc_metadata_json(const char *input, char **json);
QBC_API void qbc_free_string(char *value);
QBC_API void qbc_free(qbc_result *result);
QBC_API const char *qbc_version(void);
/* Returns 1 for supported formats, 0 otherwise. */
QBC_API int qbc_supported(qbc_format format);
QBC_API qbc_format qbc_detect_format(const char *input);
/* Full replacement metadata JSON, UTF-8; NULL preserves original metadata. */
QBC_API qbc_result qbc_convert_with_metadata(const char *input, const char *output,
    qbc_format from, qbc_format to, int overwrite, const char *metadata_json);
#ifdef __cplusplus
}
#endif
