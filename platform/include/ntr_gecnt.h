/* ntr_gecnt.h - contadores por frame del motor de geometria (solo medicion,
 * no cambian el comportamiento). Se incrementan en ntr_g3.c y los lee
 * frontend/framelog_sd.h, que escribe las diferencias por frame en frames.csv. */
#ifndef NTR_GECNT_H
#define NTR_GECNT_H

#include <stdint.h>

enum {
    GC_FEEDS,       /* llamadas a FeedFifo (bloques/listas que entran) */
    GC_FEEDWORDS,   /* palabras en esas llamadas */
    GC_LISTS,       /* listas (>=128 palabras) que pasan por RunListInView */
    GC_HASHWORDS,   /* palabras recorridas por HashList */
    GC_SCANS,       /* listas escaneadas de nuevo (fallos del cache de 64) */
    GC_SCANWORDS,   /* palabras de esas listas */
    GC_CULLED,      /* listas descartadas enteras por estar fuera de vista */
    GC_NOCULL,      /* listas que no se pueden descartar (cullable = FALSE) */
    GC_CHUNK_SKIP,  /* trozos de lista descartados */
    GC_CHUNK_DRAWN, /* trozos de lista procesados */
    GC_VERTS,       /* vertices enviados a SubmitVertex */
    GC_POLY_IN,     /* poligonos que llegan a EmitPolygon */
    GC_POLY_OUT,    /* poligonos que quedan en la lista para dibujar */
    GC_LIGHTS,      /* normales iluminadas (Light) */
    GC_MTXMUL,      /* multiplicaciones de matriz */
    GC_CMDS,        /* comandos ejecutados en NtrGe_Execute */
    /* Mezclador de audio (ntr_spu.c), contado desde el hilo de audio. */
    GC_SPU_SAMPLES, /* muestras de salida mezcladas (32728 Hz) */
    GC_SPU_CHSAMP,  /* muestras x canales activos (trabajo del bucle Run) */
    GC_SPU_ADV8,    /* avances de muestra del canal: PCM8 */
    GC_SPU_ADV16,   /* ... PCM16 */
    GC_SPU_ADVAD,   /* ... ADPCM */
    GC_SPU_ADVPSG,  /* ... onda cuadrada o ruido */
    GC_SPU_BATCH,   /* llamadas a MixBatch (lotes de hasta 128 muestras) */
    GC_SPU_CAP,     /* muestras procesadas por las unidades de captura (reverb) */
    /* Tiempos dentro de la geometria, en ticks del sistema (268111856 por s; /268112 = ms).
     * t_vert, t_poly y t_light se miden en 1 de cada 4 llamadas y se multiplican por 4. */
    GC_T_HASH,      /* HashList de cada lista */
    GC_T_CULL,      /* PartOutsideView (lista entera y trozos) */
    GC_T_REPLAY,    /* ReplayPart de lo descartado */
    GC_T_DRAW,      /* DecodeBlock de los trozos dibujados */
    GC_T_DEC,       /* DecodeBlock de listas enteras y bloques sueltos */
    GC_T_VERT,      /* SubmitVertex completo (incluye EmitPolygon), estimado */
    GC_T_POLY,      /* EmitPolygon, estimado (esta dentro de t_vert) */
    GC_T_LIGHT,     /* Light, estimado */
    GC_T_EXEC,      /* NtrGe_Execute de comandos que no son vertices ni normales, estimado (perfil) */
    GC_T_TCOORD,    /* TexCoordFromTexCoord en linea, estimado (perfil) */
    GC_T_RSORT,     /* gpu3d Submit: clasificar y ordenar poligonos translucidos (perfil) */
    GC_T_RADD,      /* gpu3d Submit: AddPolygon de todos los poligonos (perfil) */
    GC_T_REVICT,    /* gpu3d Submit: EvictTextures (perfil) */
    GC_N_TEXC,      /* comandos TEXCOORD (perfil) */
    GC_N_COLOR,     /* comandos COLOR (perfil) */
    GC_N_MTXOPS,    /* comandos de matriz (perfil) */
    GC_N_STATE,     /* comandos de estado: atributos, texturas, luces, viewport (perfil) */
    GC_N_BEGIN,     /* BEGIN y END (perfil) */
    GC_D_CLIP,      /* EmitPolygon: descartados, todos los vertices fuera por el mismo lado */
    GC_D_DEG,       /* EmitPolygon: descartados, area cero */
    GC_D_CULL,      /* EmitPolygon: descartados por cara (trasera o delantera) */
    GC_D_FAR,       /* EmitPolygon: descartados, cruzan el plano lejano */
    GC_D_NCLIP,     /* EmitPolygon: menos de 3 vertices tras recortar */
    GC_N_BASE,      /* (los de arriba existen en todo build; los de abajo, solo en el diagnostico) */
    /* HG, frames.txt v16 (solo diagnostico). Mediciones de perfil hechas dentro de FeedFifo, en el orden de
     * GC_T_HASH..GC_T_TCOORD: con el coste de leer el reloj, sirven para restar lo que el perfil infla. */
    GC_S_HASH = GC_N_BASE, GC_S_CULL, GC_S_REPLAY, GC_S_DRAW, GC_S_DEC, GC_S_VERT, GC_S_POLY, GC_S_LIGHT, GC_S_EXEC, GC_S_TCOORD,
    GC_S_OUTSIDE,   /* mediciones de perfil fuera de FeedFifo (no inflan geo) */
    /* De donde vienen (PORT_FRAMELOG): trozos dibujados de listas descartables (draw) o lo demas (dec);
     * cada par seguido: _DRAW, _DEC. */
    GC_VERTS_DRAW, GC_VERTS_DEC,
    GC_POLY_IN_DRAW, GC_POLY_IN_DEC,
    GC_D_CLIP_DRAW, GC_D_CLIP_DEC,
    GC_POLY_OUT_DRAW, GC_POLY_OUT_DEC,
    /* Comprobaciones (PORT_FRAMELOG, 1 de cada 16 frames 3D): el camino nuevo contra el de antes. */
    GC_K_FRAMES,    /* frames 3D comprobados */
    GC_K_F_N,       /* partes descartadas por caja (listas o trozos) decodificadas aparte para comprobar */
    GC_K_F_POLY,    /* ... que habrian dejado algun poligono (debe ser 0) */
    GC_K_F_STATE,   /* ... cuyo estado tras ReplayPart difiere del de decodificarlas en algun campo de abajo (debe ser 0) */
    /* ... por campo: ultimo vertice, genS/genT, s/t, color, tipo de primitiva, stripLen, paridad de primCount
     * (solo en tiras: en listas no se usa) y polyAttr. */
    GC_K_F_VTX, GC_K_F_GEN, GC_K_F_ST, GC_K_F_COLOR, GC_K_F_PRIM, GC_K_F_STRIP, GC_K_F_ODD, GC_K_F_ATTR,
    GC_K_E_N, GC_K_E_BAD,   /* E: multiplicaciones de matriz comprobadas / distintas */
    GC_K_C1_N, GC_K_C1_BAD, /* C1: vertices convertidos a float al aceptarse, comprobados / distintos */
    GC_K_D_N, GC_K_D_BAD,   /* D: VTX_10 y VTX_DIFF por el atajo de DecodeBlock, comprobados / distintos */
    GC_T_CHECK,     /* ticks en la comprobacion de F (se restan de geo) */
    GC_N
};

/* En el build normal el array no tiene los del diagnostico (asi el resto del codigo no cambia). */
#if defined(PORT_FRAMELOG) || defined(NTR_GE_PROFILE)
#define GC_ARRAY_N GC_N
#else
#define GC_ARRAY_N GC_N_BASE
#endif
extern uint32_t gNtrGeCnt[GC_ARRAY_N];
#define GECNT(k, n) (gNtrGeCnt[(k)] += (uint32_t)(n))

#endif
