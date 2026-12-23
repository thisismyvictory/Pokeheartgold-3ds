# Pokémon HeartGold: port nativo para Nintendo 3DS (en desarrollo)

Port nativo de **Pokémon HeartGold** para Nintendo 3DS, construido a partir de la descompilación
[pret/pokeheartgold](https://github.com/pret/pokeheartgold) y adaptado de la arquitectura del port para 3DS
*Platinum3HDS* ([mathibraps/platinum-3hds](https://github.com/mathibraps/platinum-3hds)).

Todo el código C del juego se compila de forma nativa para la CPU ARM11 de la 3DS, junto con componentes de NitroSystem y
NitroSDK. `platform/` emula el hardware de la DS y la GPU dibuja mediante `libctru` / `citro3d`.

> **Aviso:** este repositorio no incluye datos del juego, ROMs ni recursos con derechos de autor. Debes aportar tu propia
> ROM de **Pokémon HeartGold (USA)**, obtenida legalmente, para extraer el sistema de archivos `romfs/` que necesita la
> compilación.
>
> **Un `.3dsx` compilado sí contiene los datos del juego. No lo compartas ni lo publiques.** Tampoco compartas `romfs/`.

---

## Estado actual (en desarrollo)

Las pruebas en consola se han hecho en una **Old 3DS con Luma3DS** y solo cubren el **inicio del juego**: la casa, el
exterior y las zonas cercanas.

| Componente | Estado | Notas |
| :--- | :--- | :--- |
| **Arranque, intro y título** | Funciona | Pantalla inferior desplazada en la pantalla de título (ver problemas conocidos). |
| **Cargar la partida guardada** | Funciona | Probado en consola. |
| **Mundo exterior** | Funciona en lo probado | Casa, exterior y zonas cercanas. |
| **Motores 2D / 3D** | Funcionan en lo probado | Capas 2D compuestas en la GPU (`frontend/gpu2d_3ds.c`) y geometría 3D con citro3d (`frontend/gpu3d_3ds.c`). |
| **Sonido** | Funciona en lo probado | El controlador de sonido ARM7 corre en un hilo de audio de la 3DS (NDSP). |
| **Guardado** | Funciona en lo probado | Copia de la flash de 512 KB en `sdmc:/3ds/pokehg/pokehg.sav`. |
| **Inalámbrico / GBA** | Sin función | Wi-Fi, conexión local, Pokéwalker y ranura GBA (`CTRDG`) son sustitutos sin conexión. |

### Falta por probar

- Combates, ciudades y cuevas: sin probar ni medir.
- New 3DS / New 2DS: sin probar con este port.
- Azahar: sin probar con los valores por defecto actuales (ver [`settings.txt`](#settingstxt)).

### Problemas conocidos

- **Intro:** en la pantalla de título ("TOUCH TO START"), la imagen de la pantalla inferior aparece desplazada.
- **Intro:** pequeños defectos en los bordes de los polígonos 3D.
- **Tirones de carga:** se han reducido, pero no han desaparecido (ver las medidas).
- **Compilación:** el port necesita cambios del decomp que todavía no están publicados (ver [Compilar](#compilar)).

---

## Mejoras medidas

Medido en una Old 3DS, solo en el inicio del juego.

### Tiempos de carga

Tiempo dedicado a leer archivos de la SD en el frame de carga, mismo recorrido, con el build de diagnóstico:

| Momento | Antes (`fs_directo=0`) | Ahora (`fs_directo=1`, `fs_ventana=64`) |
| :--- | ---: | ---: |
| Pantalla de título | 434 ms | 132 ms |
| Cargar la partida guardada | 869 ms | 430 ms |
| Entrar a la casa | 380 ms | 190 ms |

Antes, el port pedía los datos a la SD en trozos de 8 KB. Ahora une las lecturas contiguas y lee por adelantado.

### Velocidad del juego (`salto_vblank`)

En el exterior, el juego pasó de un **85 %** aproximado de la velocidad original (calculado con los tiempos de frame) a un
**95-98 %** (entre 28,4 y 29,4 pasos de lógica por segundo, de 30). Como en la DS, cuando un paso de lógica es demasiado largo
el juego se salta una espera de VBlank.

### Volumen de la música de campo

El reproductor de campo leía una entrada fuera de la tabla de decibelios y sonaba demasiado alto: su nivel pasó de
**+21,6 dB** a **-4,0 dB**. También desaparece el salto brusco de volumen al entrar y salir de las zonas con sonido
ambiente, donde el nivel es de -6,4 dB.

---

## Compilar

> **Estado de la compilación:** este repositorio por sí solo no basta. El port se compila con una copia local del decomp
> que lleva cambios para GCC y para la 3DS **aún sin publicar**. Con el decomp público sin esos cambios, la compilación
> falla.

### Requisitos

- [devkitPro](https://devkitpro.org/wiki/Getting_Started) con el grupo `3ds-dev` (`arm-none-eabi-gcc`, `libctru`,
  `citro3d`, `citro2d`, `picasso`) y la variable `DEVKITPRO` definida.
- `arm-none-eabi-gcc`, `arm-none-eabi-as`, `arm-none-eabi-objdump` y `arm-none-eabi-objcopy` en el `PATH`: los usa
  `tools/hg_as.sh`.
- `python3` (compilado con 3.13.5), `clang`, `perl` y `patch`.
- Tu ROM de **Pokémon HeartGold (USA)** en formato `.nds`. `tools/extract_rom.py` solo acepta el código de juego `IPKE`.
  La usada en las pruebas tiene el SHA-1 `4fcded0e2713dc03929845de631d0932ea2b5a37`.

Código fuente adicional:

| Qué | Dónde lo busca | Con qué se ha compilado |
| :--- | :--- | :--- |
| Decomp de HeartGold | `../pokeheartgold` (`DECOMP`, `DECOMP_GEN`) | [ctrl-cheeb-del/pokeheartgold](https://github.com/ctrl-cheeb-del/pokeheartgold), commit `6d2947303`, **más los cambios sin publicar** |
| NitroSDK | `NITROSDK` | [ntrtwl/NitroSDK](https://github.com/ntrtwl/NitroSDK), commit `eaae40f` |
| NitroSystem | `NITROSYSTEM` | [ntrtwl/NitroSystem](https://github.com/ntrtwl/NitroSystem), commit `21c8fd0` |

- El decomp usado es un fork de pret **no afiliado a pret**. Sus autores piden no enviar nada de él a pret ni contactar con
  ellos por su causa.
- El port también usa archivos que no están en el git del decomp, como los `.naix` y las cabeceras de
  `files/msgdata/msg/`. Su `INSTALL.md` explica cómo compilarlo.
- `tools/setup_decomp_gen.sh` viene del port de Platino y no sirve para HeartGold.
- `tools/hg_as.sh` contiene la ruta absoluta de la carpeta `game/` en el equipo del autor. En otro equipo hay que
  cambiarla por la de tu copia.

### Pasos

1. Extrae los archivos de tu ROM en `romfs/`:

   ```bash
   python3 tools/extract_rom.py "/ruta/a/Pokemon - HeartGold Version (USA).nds" romfs
   ```

2. Compila el ejecutable `.3dsx`, indicando dónde están NitroSDK y NitroSystem:

   ```bash
   make -j$(nproc) NITROSDK=/ruta/a/NitroSDK NITROSYSTEM=/ruta/a/NitroSystem
   ```

El resultado es `pokeplatinum.3dsx`: conserva el nombre del port original. Puedes renombrarlo, por ejemplo, a
`HeartGold3HDS.3dsx`. Contiene los datos de tu ROM, así que es solo para tu uso.

### Build de diagnóstico

```bash
make PORT_FRAMELOG=1 -j$(nproc) NITROSDK=/ruta/a/NitroSDK NITROSYSTEM=/ruta/a/NitroSystem
```

Genera `pokeplatinum-diag.3dsx` en su propia carpeta, `build-3ds-diag/`. Si cambias opciones de compilación, borra antes la
carpeta del build y su `.3dsx`; si no, `make` puede no recompilar.

### Partes heredadas sin adaptar

- `builder/` y `android/` son del port de Platino: solo aceptan una ROM de Pokémon Platinum (USA).
- `make meta`, `make cia` y el arnés de escritorio (`Makefile.host`) siguen en el repositorio, pero no se han comprobado
  con HeartGold.
- Varios guiones de `tools/` y `tests/` todavía usan rutas y partidas de Platino.

---

## Instalación en Old 3DS con Luma3DS

Necesitas una consola con Luma3DS y el Homebrew Launcher.

1. Copia el `.3dsx` que has compilado a la carpeta `3ds/` de la tarjeta SD (`sdmc:/3ds/`).
2. Para tener sonido hace falta `sdmc:/3ds/dspfirm.cdc`. Si no existe, el juego avisa en la pantalla inferior: ejecuta
   DSP1 una vez para crearlo.
3. Abre el Homebrew Launcher y elige el juego.

### La carpeta `sdmc:/3ds/pokehg/`

El juego la crea al arrancar:

| Archivo | Contenido |
| :--- | :--- |
| `pokehg.sav` | Partida guardada. Haz una copia antes de probar otra versión. |
| `settings.txt` | Opciones del port. Es opcional: créalo tú si quieres cambiar algo. |
| `frames.txt` | Registro de rendimiento. Solo en el build de diagnóstico. |
| `cuelgue.txt` | Informe si el juego se congela. Solo en el build de diagnóstico. |
| `bottom_screen_diag.txt` | Diagnóstico de la pantalla inferior. Solo en el build de diagnóstico. |

---

## Controles

| 3DS | Juego |
| :--- | :--- |
| A, B, X, Y, L, R, START, SELECT | Los mismos botones de la DS |
| Cruceta o Circle Pad | Cruceta |
| Pantalla táctil | Pantalla táctil de la DS: los 256x192 píxeles centrales de la pantalla inferior |
| **SELECT + R** (mantener) | Muestra los tiempos de rendimiento sobre la pantalla superior |

Con SELECT + R, los números son milisegundos por frame, salvo la frecuencia de la CPU en MHz. La línea blanca de la barra
marca 1/60 s. En el build de diagnóstico, cada pulsación añade además un bloque a `frames.txt`.

---

## `settings.txt`

Archivo de texto en `sdmc:/3ds/pokehg/settings.txt`, con una opción `nombre=valor` por línea y sin espacios. Se lee al
arrancar. Lo que no aparezca usa su valor por defecto.

| Clave | Por defecto | Qué hace |
| :--- | :---: | :--- |
| `salto_vblank` | `1` | `1`: un paso de lógica largo se salta su primera espera de VBlank, como en la DS. `0`: siempre hace las dos esperas. |
| `fs_directo` | `1` | `1`: lee la ROM con peticiones grandes a la SD. `0`: lectura antigua, en trozos de 8 KB. |
| `fs_ventana` | `64` | Con `fs_directo=1`, KB que se leen de una vez cuando falta un dato: `8`, `32`, `64` o `128`. Otro valor cuenta como `64`. |

Ejemplo con los valores por defecto:

```ini
salto_vblank=1
fs_directo=1
fs_ventana=64
```

**En el emulador Azahar usa `fs_directo=0`.** La lectura en trozos de 8 KB existe porque Azahar completa más tarde las
lecturas grandes.

---

## Créditos y agradecimientos

- [pret/pokeheartgold](https://github.com/pret/pokeheartgold): por la descompilación completa de Pokémon HeartGold.
- Platinum3HDS ([mathibraps/platinum-3hds](https://github.com/mathibraps/platinum-3hds)): por la capa original de
  abstracción del hardware de Nintendo 3DS (`platform/`), los compositores de GPU y el marco para portar NitroSDK y
  NitroSystem.
- [pret/pokeplatinum](https://github.com/pret/pokeplatinum): la descompilación sobre la que se construyó Platinum3HDS.
- [ctrl-cheeb-del/pokeheartgold](https://github.com/ctrl-cheeb-del/pokeheartgold): el fork del decomp con el que se compila
  este port.
- [ntrtwl/NitroSDK](https://github.com/ntrtwl/NitroSDK) y [ntrtwl/NitroSystem](https://github.com/ntrtwl/NitroSystem): las
  reconstrucciones de las bibliotecas de la DS.
- [devkitPro](https://devkitpro.org), con libctru, citro3d y citro2d: las herramientas y bibliotecas de la 3DS.

Este repositorio no incluye por ahora un archivo de licencia.
