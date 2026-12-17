#include "dlane2.h"
#include <string.h>

/* Work buffers correspond to DOS stack locals. Passing them explicitly lets
   the caller supply storage for the path during the file operation. */
static const uint8_t *resourcePath(int16_t group, const uint8_t *name,
                                   uint8_t *work, uint32_t format)
{
    if (group) {
        uint32_t prefix = W2D_CALL(w2d_l2_locate)(group, name);
        W2D_CALL(w2d_l2_joinPath)(work, format, prefix, name);
        return work;
    }
    return name;
}

int16_t w2d_openResource(int16_t group, const uint8_t *name, uint16_t mode, uint8_t *work, uint8_t *prefix)
{
    if (group && mode == 0x8302) {
        const char *dir;
        switch (group) {
        case 2: dir = "army\\"; break;
        case 3: dir = "city\\"; break;
        case 4: dir = "shield\\"; break;
        case 6: dir = "scenario\\"; break;
        case 7: dir = "picts\\"; break;
        case 8: dir = "data\\"; break;
        case 10: dir = "udb\\"; break;
        default: dir = "terrain\\"; break;
        }
        strcpy((char *)prefix, dir);
        strcpy((char *)work, dir);
        strcat((char *)work, (const char *)name);
        name = work;
    } else if (group) {
        /* The resolved pointer overlays the final four directory bytes. */
        uint32_t resolved = W2D_CALL(w2d_l2_locate)(group, name);
        memcpy(prefix + 6, &resolved, sizeof resolved);
        W2D_CALL(w2d_l2_joinPath)(work, 0x45730748UL, resolved, name);
        name = work;
    }
    return W2D_CALL(w2d_l2_pathOpen)(name, mode);
}

uint8_t w2d_resourceExists(int16_t group, const uint8_t *name, uint8_t *work)
{
    return W2D_CALL(w2d_l2_pathExists)(resourcePath(group, name, work, 0x4573074dUL));
}

void w2d_copyResource(int16_t group, const uint8_t *name, const uint8_t *to, uint8_t *work)
{
    W2D_CALL(w2d_l2_pathCopy)(resourcePath(group, name, work, 0x45730752UL), to);
}

uint32_t w2d_resourceCRC(int16_t group, const uint8_t *name, uint8_t *work)
{
    return W2D_CALL(w2d_l2_pathCRC)(resourcePath(group, name, work, 0x45730757UL));
}

void w2d_makeResourceName(int16_t group, const uint8_t *name, uint8_t *out)
{
    if (group)
        resourcePath(group, name, out, 0x4573075cUL);
    else
        strcpy((char *)out, (const char *)name);
}

void w2d_loadResourcePalette(int16_t id, int16_t group, const uint8_t *name, uint8_t *work)
{
    if (group)
        W2D_CALL(w2d_l2_paletteFile)(resourcePath(group, name, work, 0x45730761UL));
    else
        W2D_CALL(w2d_l2_paletteResource)(id);
}
