// Shim de lo que el firmware usa de nvs.h: recorrer las claves guardadas (blobsafe.cpp)
#pragma once
#include <stddef.h>
#include <stdint.h>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_ERR_INVALID_ARG 0x102
#define ESP_ERR_NVS_NOT_FOUND 0x1102
#define ESP_ERR_NVS_INVALID_LENGTH 0x110c
#define NVS_DEFAULT_PART_NAME "nvs"
enum nvs_type_t {
  NVS_TYPE_U8 = 0x01, NVS_TYPE_I8 = 0x11, NVS_TYPE_U16 = 0x02, NVS_TYPE_I16 = 0x12, NVS_TYPE_U32 = 0x04, NVS_TYPE_I32 = 0x14,
  NVS_TYPE_U64 = 0x08, NVS_TYPE_I64 = 0x18, NVS_TYPE_STR = 0x21, NVS_TYPE_BLOB = 0x42, NVS_TYPE_ANY = 0xff
};
struct nvs_entry_info_t { char namespace_name[16], key[16]; nvs_type_t type; };
typedef struct nvs_opaque_iterator_t *nvs_iterator_t;
esp_err_t nvs_entry_find(const char *part, const char *ns, nvs_type_t t, nvs_iterator_t *it);
esp_err_t nvs_entry_next(nvs_iterator_t *it);
esp_err_t nvs_entry_info(nvs_iterator_t it, nvs_entry_info_t *out);
void nvs_release_iterator(nvs_iterator_t it);
// leer un bloque sabiendo si no esta o si ha fallado (tripsave.cpp)
typedef uint32_t nvs_handle_t;
enum nvs_open_mode_t { NVS_READONLY, NVS_READWRITE };
esp_err_t nvs_open(const char *ns, nvs_open_mode_t mode, nvs_handle_t *out);
esp_err_t nvs_get_blob(nvs_handle_t h, const char *key, void *out, size_t *len);
void nvs_close(nvs_handle_t h);
// lo demas que usa backup.cpp. Un numero solo se lee si mide lo suyo: aqui el tipo no se guarda
#define MOCK_NVS_NUM(n, T)                                          \
  esp_err_t nvs_get_##n(nvs_handle_t h, const char *key, T *out);   \
  esp_err_t nvs_set_##n(nvs_handle_t h, const char *key, T v);
MOCK_NVS_NUM(u8, uint8_t) MOCK_NVS_NUM(i8, int8_t) MOCK_NVS_NUM(u16, uint16_t) MOCK_NVS_NUM(i16, int16_t)
MOCK_NVS_NUM(u32, uint32_t) MOCK_NVS_NUM(i32, int32_t) MOCK_NVS_NUM(u64, uint64_t) MOCK_NVS_NUM(i64, int64_t)
#undef MOCK_NVS_NUM
esp_err_t nvs_get_str(nvs_handle_t h, const char *key, char *out, size_t *len);
esp_err_t nvs_set_str(nvs_handle_t h, const char *key, const char *v);
esp_err_t nvs_set_blob(nvs_handle_t h, const char *key, const void *v, size_t len);
esp_err_t nvs_erase_all(nvs_handle_t h);
esp_err_t nvs_commit(nvs_handle_t h);
esp_err_t nvs_get_used_entry_count(nvs_handle_t h, size_t *n);
const char *esp_err_to_name(esp_err_t e);
// el sitio que queda (blobsafe.cpp): el de mockNvsCap; sin limite, de sobra
struct nvs_stats_t { size_t used_entries, free_entries, available_entries, total_entries, namespace_count; };
esp_err_t nvs_get_stats(const char *part, nvs_stats_t *out);
