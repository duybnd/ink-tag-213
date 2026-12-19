#include "inktag_gui_asset_package.h"

#include <string.h>

bool inktag_gui_native_validate(
    bool (*read)(void *ctx, uint32_t off, uint8_t *out, uint16_t n),
    void *ctx,
    inktag_gui_asset_package_header_t *header,
    inktag_gui_asset_entry_t *entries,
    uint8_t entry_count,
    uint32_t package_size)
{
    uint8_t raw[sizeof(inktag_gui_asset_package_header_t)];
    uint32_t needed;

    if (!read || !header || !entries || entry_count == 0u)
        return false;

    needed = (uint32_t)sizeof(inktag_gui_asset_package_header_t) +
             (uint32_t)entry_count * (uint32_t)sizeof(inktag_gui_asset_entry_t);
    if (package_size < needed)
        return false;

    if (!read(ctx, 0u, raw, sizeof(raw)))
        return false;

    memcpy(header, raw, sizeof(*header));
    if (header->schema != INKTAG_GUI_NATIVE_PACKAGE_SCHEMA)
        return false;

    for (uint8_t i = 0u; i < entry_count; i++) {
        if (!read(ctx,
                  (uint32_t)sizeof(inktag_gui_asset_package_header_t) +
                      (uint32_t)i * (uint32_t)sizeof(inktag_gui_asset_entry_t),
                  (uint8_t *)&entries[i],
                  sizeof(entries[i])))
            return false;
    }

    return true;
}
