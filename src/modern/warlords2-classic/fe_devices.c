#include "fe_devices.h"

uint8_t w2c_vgaIn(W2cVga *vga, uint16_t port)
{
    uint8_t value;
    switch (port) {
    case 0x3c1: return vga->attr[vga->attrIndex & 0x1f];
    case 0x3c4: return vga->seqIndex;
    case 0x3c5: return vga->seq[vga->seqIndex & 7];
    case 0x3c6: return vga->pelMask;
    case 0x3c8: return vga->dacWrite;
    case 0x3c9:
        value = vga->dac[vga->dacRead * 3 + vga->dacStep];
        if (++vga->dacStep == 3) {
            vga->dacStep = 0;
            vga->dacRead++;
        }
        return value;
    case 0x3ca: return vga->featureControl;
    case 0x3cc: return vga->misc;
    case 0x3ce: return vga->gcIndex;
    case 0x3cf: return vga->gc[vga->gcIndex & 15];
    case 0x3d4: return vga->crtcIndex;
    case 0x3d5: return vga->crtc[vga->crtcIndex & 31];
    case 0x3da: /* Vertical retrace (bit 3) and display enable (bit 0) alternate on every read. */
        vga->attrFlip = 0;
        return (vga->statusReads++ & 1) ? 0x09 : 0x00;
    default:
        vga->unknownPorts++;
        return 0xff;
    }
}

void w2c_vgaOut(W2cVga *vga, uint16_t port, uint8_t value)
{
    switch (port) {
    case 0x3c0:
        if (vga->attrFlip)
            vga->attr[vga->attrIndex & 0x1f] = value;
        else
            vga->attrIndex = value;
        vga->attrFlip ^= 1;
        break;
    case 0x3c2: vga->misc = value; break;
    case 0x3c4: vga->seqIndex = value; break;
    case 0x3c5: vga->seq[vga->seqIndex & 7] = value; break;
    case 0x3c6: vga->pelMask = value; break;
    case 0x3c7: vga->dacRead = value; vga->dacStep = 0; break;
    case 0x3c8: vga->dacWrite = value; vga->dacStep = 0; break;
    case 0x3c9:
        vga->dac[vga->dacWrite * 3 + vga->dacStep] = value & 0x3f;
        if (++vga->dacStep == 3) {
            vga->dacStep = 0;
            vga->dacWrite++;
        }
        break;
    case 0x3ce: vga->gcIndex = value; break;
    case 0x3cf: vga->gc[vga->gcIndex & 15] = value; break;
    case 0x3d4: vga->crtcIndex = value; break;
    case 0x3d5: vga->crtc[vga->crtcIndex & 31] = value; break;
    case 0x3da: vga->featureControl = value; break;
    default: vga->unknownPorts++; break;
    }
}

/* OUT DX,AX: AL to the port, AH to the next one (index then data). */
void w2c_vgaOutWord(W2cVga *vga, uint16_t port, uint16_t value)
{
    w2c_vgaOut(vga, port, (uint8_t)value);
    w2c_vgaOut(vga, (uint16_t)(port + 1), (uint8_t)(value >> 8));
}

/* A CPU read of A000:offset loads the four latches; read mode 0 returns the read-map plane, read mode 1 the
   colour-compare result. */
uint8_t w2c_vgaRead(W2cVga *vga, uint16_t offset)
{
    uint8_t result = 0xff;
    for (int p = 0; p < 4; ++p)
        vga->latch[p] = vga->planes[p][offset];
    if (!(vga->gc[5] & 8))
        return vga->latch[vga->gc[4] & 3];
    for (int p = 0; p < 4; ++p)
        if (vga->gc[7] >> p & 1)
            result &= (uint8_t)~(vga->latch[p] ^ ((vga->gc[2] >> p & 1) ? 0xff : 0));
    return result;
}

static uint8_t alu(uint8_t data, uint8_t latch, uint8_t function)
{
    switch (function & 3) {
    case 1: return data & latch;
    case 2: return data | latch;
    case 3: return data ^ latch;
    default: return data;
    }
}

/* Write modes 0-3 with set/reset, rotate, the logical function, the bit mask and the map mask. */
void w2c_vgaWrite(W2cVga *vga, uint16_t offset, uint8_t value)
{
    uint8_t mode = vga->gc[5] & 3, rotate = vga->gc[3] & 7, function = vga->gc[3] >> 3 & 3;
    uint8_t mask = vga->gc[8], rotated = (uint8_t)(value >> rotate | value << (8 - rotate) % 8);
    for (int p = 0; p < 4; ++p) {
        uint8_t latch = vga->latch[p], setReset = (vga->gc[0] >> p & 1) ? 0xff : 0, data, bits = mask;
        if (!(vga->seq[2] >> p & 1))
            continue;
        if (mode == 1) {
            vga->planes[p][offset] = latch;
            continue;
        }
        if (mode == 0)
            data = (vga->gc[1] >> p & 1) ? setReset : rotated;
        else if (mode == 2)
            data = (value >> p & 1) ? 0xff : 0;
        else {
            data = setReset;
            bits = rotated & mask;
        }
        data = alu(data, latch, function);
        vga->planes[p][offset] = (uint8_t)((data & bits) | (latch & ~bits));
    }
}

