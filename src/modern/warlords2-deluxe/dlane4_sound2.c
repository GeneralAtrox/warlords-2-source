#include <stdio.h>
#include <string.h>

#include "dlane4_sound.h"
#include "dlane4_calls.h"
#include "dlane4_layout.h"

/* Work layout of w2d_xSndInit (the original's stack locals it passes on). */
enum {
    INIT_DAT = 0x00,        /* 0x50: SOUND.DAT's first line */
    INIT_DIGI_PATH = 0x50,  /* 0x32: the digital driver's file */
    INIT_MIDI_PATH = 0x82,  /* 0x32: the music driver's file */
    INIT_AD_PATH = 0xb4,    /* 0x50: MIDPAK.AD */
    INIT_COM_PATH = 0x104   /* 0x50: MIDPAK.COM */
};

/* Work layout of w2d_xSndPlayMusicId. */
enum {
    /* 0x00: the music resource record */
    PLAY_DIR = 0x1a,        /* 0x50: the music file's folder */
    PLAY_NAME = 0x6a,       /* 0x50: the music file's name */
    PLAY_LOAD = 0xba        /* 0x50: w2d_xSndLoadMusic's work */
};

/* 1a7f:000a: start sound from SOUND.DAT ("digital-driver music-driver rate stereo music-kind"): load and start
 * DIGPAK and MIDPAK (from SOUND\ when there), allocate the music buffer. 0 when a driver fails. */
uint8_t w2d_xSndInit(uint8_t *snd, uint8_t *chan, uint8_t *work)
{
    char digi[0x32], midi[0x32];
    char *const digiPath = (char *)work + INIT_DIGI_PATH, *const midiPath = (char *)work + INIT_MIDI_PATH;
    char *const adPath = (char *)work + INIT_AD_PATH, *const comPath = (char *)work + INIT_COM_PATH;
    int rate, stereo, kind; /* sscanf sets all three: SOUND.DAT's line has five fields */
    uint8_t result = 0;
    const int16_t file = W2D_CALL(w2d_l4_s_xFileOpenDs)(DL4_DS(0x3883), 0x8001);
    if (file < 0)
        return 0;
    W2D_CALL(w2d_l4_s_xFileReadText)(file, work + INIT_DAT, 0x50);
    sscanf((const char *)work + INIT_DAT, "%s %s %d %d %d", digi, midi, &rate, &stereo, &kind);
    snd[DL4_DIGI_RATE] = (uint8_t)rate;
    W2D_CALL(w2d_l4_s_xFileClose)(file);
    sprintf(digiPath, "SOUND\\%s", digi);
    sprintf(midiPath, "SOUND\\%s", midi);
    strcpy(adPath, "SOUND\\MIDPAK.AD");
    strcpy(comPath, "SOUND\\MIDPAK.COM");
    if (!W2D_CALL(w2d_l4_s_xFileExists)((const uint8_t *)digiPath))
        sprintf(digiPath, "%s", digi);
    if (!W2D_CALL(w2d_l4_s_xFileExists)((const uint8_t *)midiPath))
        sprintf(midiPath, "%s", midi);
    if (!W2D_CALL(w2d_l4_s_xFileExists)((const uint8_t *)adPath))
        strcpy(adPath, "MIDPAK.AD");
    if (!W2D_CALL(w2d_l4_s_xFileExists)((const uint8_t *)comPath))
        strcpy(comPath, "MIDPAK.COM");
    if (strcmp(digi, "NO_SOUND") == 0) {
        snd[DL4_DIGI_ON] = 0;
        snd[DL4_DIGI_RATE] = 0;
    }
    if (strcmp(midi, "NO_SOUND") == 0)
        snd[DL4_MUSIC_ON] = 0;
    if (!snd[DL4_DIGI_ON])
        snd[DL4_DIGI_DISABLED] = 1;
    if (!snd[DL4_MUSIC_ON])
        snd[DL4_MIDI_DISABLED] = 1;
    if (!snd[DL4_DIGI_ON] && !snd[DL4_MUSIC_ON]) {
        result = 1;
        goto done;
    }
    if (snd[DL4_DIGI_ON]) {
        if (strcmp(digiPath, "IBMBAK.COM") == 0)
            snd[DL4_NO_DIGI_DRIVER] = 1;
        if (!snd[DL4_NO_DIGI_DRIVER]) {
            if (!W2D_CALL(w2d_l4_s_LoadDigPak)((const uint8_t *)digiPath))
                goto done;
            if (!W2D_CALL(w2d_l4_s_InitDigPak)()) {
                W2D_CALL(w2d_l4_s_UnLoadDigPak)();
                goto done;
            }
        }
        if (stereo == 1)
            snd[DL4_DIGI_STEREO] = 1;
    }
    if (snd[DL4_MUSIC_ON]) {
        uint32_t buffer;
        if (!W2D_CALL(w2d_l4_s_LoadMidPak)((const uint8_t *)comPath, (const uint8_t *)midiPath,
                                           (const uint8_t *)adPath))
            goto done;
        if (!W2D_CALL(w2d_l4_s_InitMidPak)()) {
            W2D_CALL(w2d_l4_s_UnLoadMidPak)();
            goto done;
        }
        snd[kind == 1 ? DL4_MIDI_MT32 : kind == 2 ? DL4_MIDI_MT32 + 1 : kind == 3 ? DL4_MIDI_MT32 + 2
                                                                                 : DL4_MIDI_MT32 + 3] = 1;
        buffer = (uint32_t)(int32_t)W2D_CALL(w2d_l4_s_farmallocMusic)(DL4S_MUSIC_MAX);
        dl4_putLong(snd, DL4_MUSIC_BUFFER, buffer);
        if (buffer == 0) {
            W2D_CALL(w2d_l4_s_print)(DL4_DS(0x3907));
            goto done;
        }
    }
    if (snd[DL4_DIGI_ON]) {
        W2D_CALL(w2d_l4_s_SetPlayMode)(0);
        snd[DL4_DIGI_STEREO] = 0;
        for (int i = 0; i < DL4_CHANNELS; ++i)
            chan[i * DL4_CHANNEL_BYTES + DL4_CH_ACTIVE] = 0;
        W2D_CALL(w2d_l4_s_DigPakReset)(0);
    }
    result = 1;
done:
    memset(work, 0, DL4S_INIT_WORK);
    return result;
}

/* 1a7f:03ec: the music file's path: dir, the driver kind's letter (s, or m/g/r), name, ".xmi". */
void w2d_xSndMusicPath(const uint8_t *snd, const uint8_t *dir, const uint8_t *name, uint8_t *out)
{
    const char *kind = "s";
    if (snd[DL4_MIDI_MT32])
        kind = "m";
    if (snd[DL4_MIDI_MT32 + 1])
        kind = "g";
    if (snd[DL4_MIDI_MT32 + 2])
        kind = "r";
    sprintf((char *)out, "%s%s%s.xmi", (const char *)dir, kind, (const char *)name);
}

/* 1a7f:046a: load dir+name's music file (at most 15000 bytes) into the music buffer. 0 when off or missing. */
uint8_t w2d_xSndLoadMusic(const uint8_t *snd, uint8_t *chan, uint8_t *work, const uint8_t *dir,
                          const uint8_t *name)
{
    int16_t file;
    int32_t length;
    if (!snd[DL4_MUSIC_ON])
        return 0;
    w2d_xSndMusicPath(snd, dir, name, work);
    file = W2D_CALL(w2d_l4_s_xFileOpen)(work, 0x8001);
    if (file < 0) {
        memset(work, 0, DL4S_LOAD_MUSIC_WORK);
        return 0;
    }
    length = (int32_t)W2D_CALL(w2d_l4_s_xFileLength)(file);
    if (length > DL4S_MUSIC_MAX)
        length = DL4S_MUSIC_MAX - 1;
    dl4_putLong(chan, DL4_MUSIC_LENGTH, (uint32_t)length);
    W2D_CALL(w2d_l4_s_xFileReadFar)(file, dl4_long(snd, DL4_MUSIC_BUFFER), (uint16_t)length);
    W2D_CALL(w2d_l4_s_xFileClose)(file);
    memset(work, 0, DL4S_LOAD_MUSIC_WORK);
    return 1;
}

/* 1a7f:0637: load music resource `id` (unless it is loaded already) and play its `sequence`. 1 unless the
 * resource or its file is missing. */
uint8_t w2d_xSndPlayMusicId(uint8_t *snd, uint8_t *chan, const uint8_t *pathfn, const uint8_t *texts,
                            uint8_t *work, int16_t id, int16_t sequence)
{
    uint8_t *const rec = work, *const dir = work + PLAY_DIR, *const name = work + PLAY_NAME;
    uint8_t result = 0;
    if (!snd[DL4_MUSIC_ON] || id == dl4_word(snd, DL4_MUSIC_ID))
        return 1;
    if (!W2D_CALL(w2d_l4_s_GetRecordMusic)(0x12, id, rec))
        goto done;
    w2d_xSndStopMusic(snd); /* after _xSndUnloadMusic, which unloads nothing in this release */
    dl4_put(snd, DL4_MUSIC_ID, id);
    dl4_put(snd, DL4_SEQUENCE, sequence);
    if (dl4_long(pathfn, 0) != 0 && dl4_word(rec, DL4S_MREC_PATH_ID) != 0) {
        uint32_t folder;
        w2d_xSndMusicPath(snd, (const uint8_t *)"", rec + DL4S_MREC_PATH, name);
        folder = W2D_CALL(w2d_l4_s_PathHook)(dl4_word(rec, DL4S_MREC_PATH_ID), name);
        strcpy((char *)dir, (const char *)texts + ((uint16_t)folder - DL4S_TEXTS_AT));
        strcpy((char *)name, (const char *)rec + DL4S_MREC_PATH);
    } else {
        W2D_CALL(w2d_l4_s_fnsplit)(rec + DL4S_MREC_PATH, NULL, dir, name, NULL);
    }
    if (!w2d_xSndLoadMusic(snd, chan, work + PLAY_LOAD, dir, name))
        goto done;
    w2d_xSndPlayMusic(snd, chan, sequence, rec[DL4S_MREC_LOOP] ? 1 : 0);
    result = 1;
done:
    memset(work, 0, DL4S_PLAY_MUSIC_WORK);
    return result;
}

/* 1a7f:0616: play music resource `id` from its first sequence. */
uint8_t w2d_xPlayMidi(uint8_t *snd, uint8_t *chan, const uint8_t *pathfn, const uint8_t *texts, uint8_t *work,
                      int16_t id)
{
    return w2d_xSndPlayMusicId(snd, chan, pathfn, texts, work, id, 0);
}

/* 1a7f:072e: at the music's next callback trigger, switch to music `id`'s `sequence`. Always 1. */
uint8_t w2d_xSegueMidiSequence(uint8_t *snd, uint8_t *chan, const uint8_t *pathfn, const uint8_t *texts,
                               uint8_t *work, int16_t id, int16_t sequence)
{
    if (snd[DL4_MUSIC_ON]) {
        w2d_xMidiWaitTrigger(snd);
        w2d_xSndPlayMusicId(snd, chan, pathfn, texts, work, id, sequence);
    }
    return 1;
}
