#ifndef INKTAG_GUI_ASSET_PACKAGE_H
#define INKTAG_GUI_ASSET_PACKAGE_H

#include <stdbool.h>
#include <stdint.h>

/* Native asset package schema version. */
#define INKTAG_GUI_NATIVE_PACKAGE_SCHEMA 1u

/* Header of a native font/asset package. */
typedef struct {
    uint32_t schema;
    uint32_t generation;
    uint32_t package_crc32;
    uint8_t entry_count;
} inktag_gui_asset_package_header_t;

/* Single entry within a native asset package. */
typedef struct {
    uint32_t offset;
    uint32_t length;
} inktag_gui_asset_entry_t;

/* Role snapshot reported to the host preview. */
typedef struct {
    uint32_t schema;
    uint8_t entry_count;
    uint32_t generation;
    uint32_t crc32;
    const uint8_t *large[2];
    uint32_t length[2];
} inktag_gui_role_snapshot_t;

/* Validate a native asset package buffer via a read callback. */
bool inktag_gui_native_validate(
    bool (*read)(void *ctx, uint32_t off, uint8_t *out, uint16_t n),
    void *ctx,
    inktag_gui_asset_package_header_t *header,
    inktag_gui_asset_entry_t *entries,
    uint8_t entry_count,
    uint32_t package_size);

#endif /* INKTAG_GUI_ASSET_PACKAGE_H */
