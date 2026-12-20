// Shim de lo que el firmware usa de nvs.h: recorrer las claves guardadas (blobsafe.cpp)
#pragma once
typedef int esp_err_t;
#define ESP_OK 0
#define NVS_DEFAULT_PART_NAME "nvs"
enum nvs_type_t { NVS_TYPE_BLOB = 0x42, NVS_TYPE_ANY = 0xff };
struct nvs_entry_info_t { char namespace_name[16], key[16]; nvs_type_t type; };
typedef struct nvs_opaque_iterator_t *nvs_iterator_t;
esp_err_t nvs_entry_find(const char *part, const char *ns, nvs_type_t t, nvs_iterator_t *it);
esp_err_t nvs_entry_next(nvs_iterator_t *it);
esp_err_t nvs_entry_info(nvs_iterator_t it, nvs_entry_info_t *out);
void nvs_release_iterator(nvs_iterator_t it);
