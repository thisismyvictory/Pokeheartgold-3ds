/*
 * SDK routines the decompiled game calls that the port does not otherwise
 * provide: the DS protection probes, OS_SetTick and the touch panel busy flag.
 */
#include <nitro.h>

/* Nothing running on a 3DS is a DS flashcart, an emulator or a "dummy"
 * cartridge. The DetectNot* probes are the ones the game treats as "clean". */
u32 DSProt_DetectFlashcart(void *callback) { (void)callback; return FALSE; }
u32 DSProt_DetectEmulator(void *callback) { (void)callback; return FALSE; }
u32 DSProt_DetectDummy(void *callback) { (void)callback; return FALSE; }
u32 DSProt_DetectNotFlashcart(void *callback) { (void)callback; return TRUE; }
u32 DSProt_DetectNotEmulator(void *callback) { (void)callback; return TRUE; }
u32 DSProt_DetectNotDummy(void *callback) { (void)callback; return TRUE; }

/* The game reads the tick and resets it. The port's tick is absolute host
 * time, so resetting it would only make it jump backwards. */
void OS_SetTick(OSTick tick) { (void)tick; }

/* The touch panel is read directly from libctru; it is never busy. */
u32 TP_CheckBusy(TPRequestCommandFlag command_flgs) { (void)command_flgs; return FALSE; }

/* The backup (save) card is emulated synchronously. */
int CARD_SpiWaitGetStatus(void) { return 0; }
