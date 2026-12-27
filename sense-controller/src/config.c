#include "config.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/flash.h>
#include <zephyr/kernel.h>
#include <zephyr/storage/flash_map.h>
#include <zephyr/sys/crc.h>

#define STORAGE_PARTITION storage_partition
#define FLASH_ERASED_BYTE (0xFFU)

struct ConfigRecord {
	uint32_t crc;
	double threshold_cm;
};

static uint32_t compute_record_crc(const struct ConfigRecord *rec)
{
	return crc32_ieee((const uint8_t *)&rec->threshold_cm, sizeof(rec->threshold_cm));
}

static bool is_all_erased(const void *data, size_t len)
{
	const uint8_t *bytes = (const uint8_t *)data;
	for (size_t i = 0; i < len; i++) {
		if (bytes[i] != FLASH_ERASED_BYTE) {
			return false;
		}
	}
	return true;
}

bool config_init(struct Config *cfg)
{
#if !PARTITION_EXISTS(STORAGE_PARTITION) || !DT_NODE_HAS_STATUS(DT_NODELABEL(STORAGE_PARTITION), okay)
	(void)cfg;
	return false;
#else
	if (!cfg) {
		return false;
	}

	cfg->flash = NULL;
	cfg->threshold_cm = 1.0;

	int rc = flash_area_open(PARTITION_ID(STORAGE_PARTITION), &cfg->flash);
	if (rc != 0) {
		cfg->flash = NULL;
		return false;
	}

	if (cfg->flash->fa_size < sizeof(struct ConfigRecord)) {
		flash_area_close(cfg->flash);
		cfg->flash = NULL;
		return false;
	}

	return true;
#endif
}

bool config_read(struct Config *cfg)
{
	if (!cfg || !cfg->flash) {
		return false;
	}

	struct ConfigRecord rec = {0};
	int rc = flash_area_read(cfg->flash, 0, &rec, sizeof(rec));
	if (rc != 0) {
		return false;
	}

	if (is_all_erased(&rec, sizeof(rec))) {
		return true;
	}

	if (rec.crc != compute_record_crc(&rec)) {
		return false;
	}

	cfg->threshold_cm = rec.threshold_cm;
	return true;
}

bool config_write(struct Config *cfg)
{
	if (!cfg || !cfg->flash) {
		return false;
	}

	const struct device *flash_dev = flash_area_get_device(cfg->flash);
	struct flash_pages_info page_info;
	int rc = flash_get_page_info_by_offs(flash_dev, cfg->flash->fa_off, &page_info);
	if (rc != 0 || page_info.size == 0U || page_info.size > cfg->flash->fa_size) {
		return false;
	}

	rc = flash_area_erase(cfg->flash, 0, page_info.size);
	if (rc != 0) {
		return false;
	}

	struct ConfigRecord rec = {
		.threshold_cm = cfg->threshold_cm,
	};
	rec.crc = compute_record_crc(&rec);

	size_t align = flash_area_align(cfg->flash);
	if (align == 0U) {
		align = 1U;
	}

	size_t write_len = ((sizeof(rec) + align - 1U) / align) * align;
	if (write_len > page_info.size) {
		return false;
	}

	rc = flash_area_write(cfg->flash, 0, &rec, write_len);
	return rc == 0;
}
