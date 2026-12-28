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
	uint64_t total_time_s;
};

static uint32_t compute_record_crc(const struct ConfigRecord *rec)
{
	return crc32_ieee((const uint8_t *)&rec->total_time_s, sizeof(rec->total_time_s));
}

static bool is_all_erased(const void *data, size_t len)
{
	const uint8_t *bytes = (const uint8_t *)data;
	for (size_t i = 0; i < len; i++)
    {
		if (bytes[i] != FLASH_ERASED_BYTE)
        {
			return false;
		}
	}
	return true;
}

bool config_init(struct Config *cfg)
{
#if !PARTITION_EXISTS(STORAGE_PARTITION) || !DT_NODE_HAS_STATUS(DT_NODELABEL(STORAGE_PARTITION), okay)
	return false;
#else
	cfg->flash = NULL;
	cfg->total_time_s = 0;

	int rc = flash_area_open(PARTITION_ID(STORAGE_PARTITION), &cfg->flash);
	if (rc)
    {
		cfg->flash = NULL;
		return false;
	}

	if (cfg->flash->fa_size < sizeof(struct ConfigRecord))
    {
		flash_area_close(cfg->flash);
		return false;
	}

	return true;
#endif
}

bool config_read(struct Config *cfg)
{
	struct ConfigRecord rec = {0};
	int rc = flash_area_read(cfg->flash, 0, &rec, sizeof(rec));
	if (rc != 0)
    {
		return false;
	}

	if (is_all_erased(&rec, sizeof(rec)))
    {
		return true;
	}

	if (rec.crc != compute_record_crc(&rec))
    {
		return true;
	}

	cfg->total_time_s = rec.total_time_s;
	return true;
}

bool config_write(struct Config *cfg)
{
	const struct device *flash_dev = flash_area_get_device(cfg->flash);

	struct flash_pages_info page_info;
	int rc = flash_get_page_info_by_offs(flash_dev, cfg->flash->fa_off, &page_info);
	if (rc)
    {
		return false;
	}

	rc = flash_area_erase(cfg->flash, 0, page_info.size);
	if (rc)
    {
		return false;
	}

	struct ConfigRecord rec = {
		.total_time_s = cfg->total_time_s,
	};
	rec.crc = compute_record_crc(&rec);

	size_t align = flash_area_align(cfg->flash);
	if (align == 0U)
    {
		align = 1U;
	}

	size_t write_len = ((sizeof(rec) + align - 1U) / align) * align;
	if (write_len > page_info.size)
    {
		return false;
	}

	rc = flash_area_write(cfg->flash, 0, &rec, write_len);

	return rc == 0;
}
