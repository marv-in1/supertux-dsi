/*
 * key_shim.cpp - Robuste Tasten-Edge-Semantik fuer mehrere scanKeys-Konsumenten.
 *
 * Problem: libnds' scanKeys() ueberschreibt die "keysdown"-Edges bei JEDEM
 * Aufruf. Die Engine ruft scanKeys() mehrfach pro Frame (Menu::event,
 * GameSession::process_events, mini_sdl SDL_PollEvent) - ein Tastendruck,
 * der zwischen zwei Menue-frames ankommt, wird vom ersten Konsumenten
 * "gefressen" und das Menue sieht ihn nie.
 *
 * Loesung: die Original-Implementation aus libnds9.a wird per
 * objcopy --redefine-sym nach stx_*_orig umbenannt (sie behaelt ihre
 * interne Logik inkl. Touch-Latch, DSi-ARM7-Button-Merge und
 * FIFO-Transfer bei). Dieser Shim haelt eigene Akkumulatoren: jede
 * Original-scanKeys-Edge wird OVerdiert, keysDown()/keysUp() liefern
 * sie genau einmal (consume-on-read). Damit sieht der erste LESER
 * (typischerweise Menu::event am Frame-Anfang) jede Edge.
 *
 * Das gepatchte Archiv liefert weiterhin die Datensymbole
 * (receivedArm7Buttons, keys, keysdown, ...) - der Original-Member
 * wird nie extrahiert, weil der Shim alle seine Globals definiert.
 */
#include <stdint.h>
#include <nds.h>
#include <nds/arm9/input.h>

extern "C" {

/* --- umbenannte Original-Implementationen aus libnds9_stx.a --- */
extern void     stx_scanKeys_orig(void);
extern uint32_t stx_keysDown_orig(void);
extern uint32_t stx_keysUp_orig(void);
extern uint32_t stx_keysHeld_orig(void);
extern uint32_t stx_keysCurrent_orig(void);
extern uint32_t stx_keysDownRepeat_orig(void);
extern void     stx_keysSetRepeat_orig(uint8_t delay, uint8_t ratio);
extern void     stx_touchRead_orig(touchPosition *data);
extern void     stx_setTransferInputData_orig(uint32_t buttons, touchPosition *pos);

/* --- oeffentliche API (ersetzt libnds keys.c im Link) --- */

/* Perioden-Modell: Edges sind ab ihrer Registrierung bis zum NAECHSTEN
 * scanKeys-Auruf gueltig. Jeder Leser in diesem Zeitfenster sieht sie,
 * keiner kann sie einem anderen wegnehmen. Da Menu::action() als
 * Zustands-Auswertung (menuaction) arbeitet, fuehrt mehrfaches Lesen
 * nicht zu Mehrfach-Aktionen. */
static uint32_t down_edges = 0;
static uint32_t up_edges = 0;

void scanKeys(void)
{
    stx_scanKeys_orig();

    /* Edges dieser Periode uebernehmen (gueltig bis zum naechsten Aufruf) */
    down_edges = stx_keysDown_orig();
    up_edges   = stx_keysUp_orig();
}

uint32_t keysDown(void)
{
    return down_edges;
}

uint32_t keysUp(void)
{
    return up_edges;
}

uint32_t keysHeld(void)
{
    return stx_keysHeld_orig();
}

uint32_t keysCurrent(void)
{
    return stx_keysCurrent_orig();
}

uint32_t keysDownRepeat(void)
{
    return stx_keysDownRepeat_orig();
}

void keysSetRepeat(uint8_t delay, uint8_t ratio)
{
    stx_keysSetRepeat_orig(delay, ratio);
}

void touchRead(touchPosition *data)
{
    stx_touchRead_orig(data);
}

void setTransferInputData(uint32_t buttons, touchPosition *pos)
{
    stx_setTransferInputData_orig(buttons, pos);
}

} /* extern "C" */
