#pragma once
struct esp_partition_t{};enum{ESP_OK};const esp_partition_t*esp_ota_get_next_update_partition(void*);int esp_ota_set_boot_partition(const esp_partition_t*);
inline uint32_t esp_random(){return 4;}
