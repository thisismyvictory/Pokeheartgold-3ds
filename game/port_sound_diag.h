/* Diagnostico de sonido (solo con PORT_FRAMELOG): lo que framelog_sd.h escribe cada segundo en la linea
 * "# audio" de frames.txt. Lo rellena sound.c (patches/sound.c.patch), que ve SND_WORK; aqui solo tipos
 * enteros, porque el front end se compila con otros enums que el juego. */
#ifndef PORT_SOUND_DIAG_H
#define PORT_SOUND_DIAG_H

#ifdef PORT_FRAMELOG

#include <stdint.h>

/* Un reproductor de secuencias del juego (NNSSndSeqPlayer de su handle). */
typedef struct PortSndPlayerDiag {
    uint32_t playing; /* GF_SndPlayerCountPlayingSeqByPlayerNo */
    int32_t seqNo; /* -1: el handle no tiene reproductor */
    int32_t status, paused; /* NNSSndSeqPlayer: status (1 = en marcha), pauseFlag */
    int32_t volDb; /* volumen enviado al driver (decibelios * 10; 0 = lleno, -723 o menos = mudo) */
    int32_t faderTarget, faderLeft; /* destino del fader (0..127) y frames que le faltan */
} PortSndPlayerDiag;

typedef struct PortSoundDiag {
    uint32_t state; /* gSoundState (sound.c): 0 nada, 1/2 sonando, 3 entrando, 4 saliendo, 5/6 cambio pendiente */
    int32_t fadeTimer, afterFadeDelayTimer;
    uint32_t currentSeqNo, queuedSeqNo, fieldSeqNo;
    uint32_t bgmDisabled, fieldPaused, bgmPaused, fanfareWait;
    int32_t mapId; /* -1 sin partida cargada */
    PortSndPlayerDiag field, bgm, me;
    /* El db que el reproductor de campo daria con el fader en 128 y en 96 (lo demas como ahora), y con 128 sin
     * el limite de patches/nitrosystem/player.c.patch (la entrada 128 de SNDi_DecibelTable, leida tal cual).
     * Solo si hay reproductor de campo (field.seqNo != -1). */
    int32_t fieldDb128, fieldDb96, fieldDb128Raw;
    /* Handle 5 (SND_HANDLE_SE_3): el sonido ambiente de los soundplates (field_control.c). */
    PortSndPlayerDiag amb;
} PortSoundDiag;

void Port_SoundDiagRead(PortSoundDiag *d);

/* GF_SndOnStartSeqFailed (sound.c): veces y la ultima secuencia que no pudo arrancar. */
extern uint32_t gPortSndStartFailed, gPortSndStartFailedSeq;

#endif /* PORT_FRAMELOG */
#endif /* PORT_SOUND_DIAG_H */
