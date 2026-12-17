#include <string.h>

#include "dlane25_f.h"

/* Opening and closing the text stream (Deluxe 2.2.4 segment bf0b). A stream reads a file (mode 0), a text in
   memory (1, copied; 5, by far pointer), an open handle (2), a member of an archive (3) or the next record of an
   open archive (4). Modes 3 and 4 copy the text to a temporary file "_ts%04d_.tmp" numbered by the stream
   (0x155, from the counter ds:0x6cde, 0..31) and read that. frame is the original's stack frame below BP
   (0x58 bytes: the temporary name at 0, the buffer far pointer at 0x50, the size at 0x54); mode 4 reads the
   size it never set there. */

enum { MODE_FILE = 0, MODE_TEXT = 1, MODE_HANDLE = 2, MODE_ARCHIVE = 3, MODE_RECORD = 4, MODE_POINTER = 5 };
enum { TEMP_NAME = 0, FRAME_DATA = 0x50, FRAME_SIZE = 0x54, STREAMS = 32, STYLE = 2 };
enum { OPEN_READ = 0x8001, OPEN_WRITE = 0x8302, EMPTY_NAME = 0x6ce0, EMPTY_SOURCE = 0x6cee };
enum { TEMP_ARCHIVE = 0x6ce1, TEMP_RECORD = 0x6cef, TEMP_CLOSE = 0x6cfc };

#define BUFFER_BYTES 9900UL

/* The fields every stream starts with: the default window (ds:0x6cd4) and the writer at its top left. */
static void start_stream(uint8_t *box, int16_t mode, int16_t kind, int16_t font, const int16_t *colours,
    int16_t extra, const int16_t *rect, int16_t *counter)
{
    l25f_wr16(box, L25F_NUMBER, *counter);
    *counter = (int16_t)((uint16_t)(*counter + 1) % STREAMS);
    box[L25F_MODE] = (uint8_t)mode;
    box[L25F_KIND] = (uint8_t)kind;
    for (unsigned k = 0; k < 4; k++)
        l25f_wr16(box, L25F_RECT + 2 * k, rect[k]);
    l25f_wr16(box, L25F_LEFT, rect[0]);
    l25f_wr16(box, L25F_RIGHT, (int16_t)(rect[0] + rect[2] - 1));
    l25f_wr16(box, L25F_ROW, rect[1]);
    l25f_wr16(box, L25F_MARK, -1);
    l25f_wr16(box, L25F_MARK + 2, -1);
    box[L25F_STYLE] = STYLE;
    l25f_wr16(box, L25F_FONT, font);
    box[L25F_COLUMN] = 0;
    box[L25F_WORD] = 0;
    for (unsigned k = 0; k < 3; k++)
        l25f_wr16(box, L25F_INK + 2 * k, colours[k]);
    l25f_wr16(box, L25F_FONT2, font);
    for (unsigned k = 0; k < 3; k++)
        l25f_wr16(box, L25F_INK2 + 2 * k, colours[k]);
    l25f_wr16(box, L25F_INK2 + 6, extra);
    box[L25F_LINE] = 0;
    l25f_wr16(box, L25F_TOP, 0);
    l25f_wr16(box, L25F_SCROLL, 0);
    l25f_wr16(box, L25F_COUNT, 0);
}

/* Writes the loaded text (frame's buffer and size) to the stream's temporary file and reopens it for reading;
   the buffer is freed either way. 0 when the temporary file cannot be made. */
static int spill_to_temp(uint8_t *box, uint8_t *frame, uint16_t format)
{
    const uint32_t data = l25f_rd32(frame, FRAME_DATA);
    W2D_CALL(w2d_l25_f_format)(frame + TEMP_NAME, L25F_DATA(format), l25f_rd16(box, L25F_NUMBER));
    l25f_wr16(box, L25F_HANDLE, W2D_CALL(w2d_l25_f_fileOpen)(frame + TEMP_NAME, OPEN_WRITE));
    if (l25f_rd16(box, L25F_HANDLE) < 0) {
        W2D_CALL(w2d_l25_f_farFree)(data);
        return 0;
    }
    W2D_CALL(w2d_l25_f_fileWrite)(l25f_rd16(box, L25F_HANDLE), data, l25f_rd16(frame, FRAME_SIZE));
    W2D_CALL(w2d_l25_f_fileClose)(l25f_rd16(box, L25F_HANDLE));
    l25f_wr16(box, L25F_HANDLE, W2D_CALL(w2d_l25_f_fileOpen)(frame + TEMP_NAME, OPEN_READ));
    W2D_CALL(w2d_l25_f_farFree)(data);
    return 1;
}

/* Loads the stream's text (size from the frame) into a new buffer and spills it. */
static int load_text(uint8_t *box, uint8_t *frame)
{
    const uint32_t data = W2D_CALL(w2d_l25_f_alloc)(l25f_rd16(frame, FRAME_SIZE));
    l25f_wr32(frame, FRAME_DATA, data);
    if (!data)
        return -1;
    W2D_CALL(w2d_l25_f_readNext)(data, l25f_rd16(frame, FRAME_SIZE), l25f_rd16(box, L25F_STREAM));
    return 1;
}

/* Mode 3: the member of the archive named by source; its size comes from the archive's directory. */
static int open_member(uint8_t *box, const uint8_t *source, const uint8_t *member, uint8_t *frame)
{
    strcpy((char *)box + L25F_NAME, (const char *)member);
    strcpy((char *)box + L25F_SOURCE, (const char *)source);
    l25f_wr16(box, L25F_STREAM, W2D_CALL(w2d_l25_f_fgOpen)(source));
    if (!l25f_rd16(box, L25F_STREAM))
        return 0;
    const uint32_t size = W2D_CALL(w2d_l25_f_memberSize)(member, l25f_rd16(box, L25F_STREAM));
    l25f_wr32(frame, FRAME_SIZE, size);
    if ((int32_t)size < 0 || load_text(box, frame) < 0) {
        W2D_CALL(w2d_l25_f_fgClose)(l25f_rd16(box, L25F_STREAM));
        return 0;
    }
    W2D_CALL(w2d_l25_f_fgClose)(l25f_rd16(box, L25F_STREAM));
    return spill_to_temp(box, frame, TEMP_ARCHIVE);
}

/* Mode 4: the next record of the open archive stream. */
static int open_record(uint8_t *box, const uint8_t *source, int16_t stream, uint8_t *frame)
{
    if (!stream)
        return 0;
    box[L25F_SOURCE] = 0;
    strcpy((char *)box + L25F_NAME, (const char *)source);
    l25f_wr16(box, L25F_STREAM, stream);
    if (load_text(box, frame) < 0)
        return 0;
    return spill_to_temp(box, frame, TEMP_RECORD);
}

static int open_mode(uint8_t *box, int16_t mode, const uint8_t *source, uint32_t source_far,
    const uint8_t *member, int16_t handle, int16_t stream, uint8_t *frame)
{
    switch ((int8_t)mode) {
    case MODE_FILE:
        if (!source_far)
            return 0;
        strcpy((char *)box + L25F_NAME, (const char *)source);
        l25f_wr16(box, L25F_HANDLE, W2D_CALL(w2d_l25_f_fileOpen)(source, OPEN_READ));
        return l25f_rd16(box, L25F_HANDLE) >= 0;
    case MODE_TEXT:
        if (!source_far)
            return 0;
        strcpy((char *)box + L25F_NAME, (const char *)source);
        l25f_wr16(box, L25F_LENGTH, 0);
        return 1;
    case MODE_HANDLE:
        if (handle < 0)
            return 0;
        box[L25F_NAME] = 0;
        l25f_wr16(box, L25F_HANDLE, handle);
        return 1;
    case MODE_ARCHIVE:
        return source_far && member && open_member(box, source, member, frame);
    case MODE_RECORD:
        return open_record(box, source, stream, frame);
    case MODE_POINTER:
        if (!source_far)
            return 0;
        l25f_wr32(box, L25F_NAME, source_far);
        l25f_wr16(box, L25F_NAME + 4, 0);
        return 1;
    default:
        return 1;
    }
}

/* 2.2.4 bf0b:0000: opens a text stream in the record at box (far address box_far): numbers it, sets its mode,
   kind, font, three colours and a fourth word, the default window, a 9900-byte buffer when alloc's low byte is
   set, then opens its text by mode. Answers box_far, or 0 when box is null or the text cannot be opened. The
   names are far texts (source_far is source's far address); the empty name/source are ds:0x6ce0/0x6cee. */
uint32_t w2d_openTextStream(uint8_t *box, uint32_t box_far, int16_t mode, const uint8_t *source,
    uint32_t source_far, const uint8_t *member, int16_t handle, int16_t stream, int16_t kind, int16_t font,
    int16_t ink, int16_t paper, int16_t shade, int16_t extra, int16_t alloc, const int16_t *rect,
    int16_t *counter, uint8_t *frame)
{
    if (!box_far)
        return 0;
    const int16_t colours[3] = { ink, paper, shade };
    start_stream(box, mode, kind, font, colours, extra, rect, counter);
    l25f_wr32(box, L25F_BUFFER, (uint8_t)alloc ? W2D_CALL(w2d_l25_f_farAlloc)(BUFFER_BYTES) : 0);
    return open_mode(box, mode, source, source_far, member, handle, stream, frame) ? box_far : 0;
}

/* 2.2.4 bf0b:0423: closes a stream: frees its buffer, closes its file (modes 0, 3, 4) and deletes the temporary
   file of modes 3 and 4 ("_ts%04d_.tmp" at ds:0x6cfc, formatted into frame, the original's BP-0x50). */
void w2d_closeTextStream(const uint8_t *box, uint8_t *frame)
{
    const uint32_t buffer = l25f_rd32(box, L25F_BUFFER);
    if (buffer)
        W2D_CALL(w2d_l25_f_farFree)(buffer);
    switch ((int8_t)box[L25F_MODE]) {
    case MODE_FILE:
        W2D_CALL(w2d_l25_f_fileClose)(l25f_rd16(box, L25F_HANDLE));
        break;
    case MODE_ARCHIVE:
    case MODE_RECORD:
        W2D_CALL(w2d_l25_f_fileClose)(l25f_rd16(box, L25F_HANDLE));
        W2D_CALL(w2d_l25_f_format)(frame, L25F_DATA(TEMP_CLOSE), l25f_rd16(box, L25F_NUMBER));
        W2D_CALL(w2d_l25_f_fileDelete)(frame);
        break;
    default:
        break;
    }
}
