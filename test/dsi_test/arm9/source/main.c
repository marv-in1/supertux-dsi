// DSi-Mode Test-ROM: maschinenlesbare Status-Panel (16x16 Kacheln oben links)
// Grün = Test bestanden, Rot = fehlgeschlagen. Konsole auf Touchscreen.
#include <nds.h>
#include <stdio.h>

int main(void)
{
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    int bg = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    u16 *bgmem = bgGetGfxPtr(bg);

    videoSetModeSub(MODE_0_2D);
    vramSetBankC(VRAM_C_SUB_BG);
    consoleInit(NULL, 0, BgType_Text8bpp, BgSize_R_256x256, 0, 0, false, true);

    int dsi = isDSiMode();

    volatile u32 *p12 = (volatile u32 *)0x02B00000;
    volatile u32 *p14 = (volatile u32 *)0x02D00000;
    *p12 = 0x12345678;
    *p14 = 0xCAFEBABE;
    int ram12 = (*p12 == 0x12345678);
    int ram14 = (*p14 == 0xCAFEBABE);

    printf("SuperTux DSi - E2E Test\n");
    printf("DSi-Modus: %s\n", dsi ? "JA" : "NEIN");
    printf("RAM @12MB: %s\n", ram12 ? "OK" : "FEHLER");
    printf("RAM @14MB: %s\n", ram14 ? "OK" : "FEHLER");
    printf("HeapStart: %p\n", getHeapStart());
    printf("HeapLimit: %p\n", getHeapLimit());
    printf("Heap frei: %u KB\n",
           (unsigned)((getHeapLimit() - getHeapStart()) / 1024));

    int frame = 0;
    while (1)
    {
        swiWaitForVBlank();
        frame++;
        // Status-Panel: 3 Kacheln, gruen/rot je nach Testergebnis
        for (int t = 0; t < 3; t++)
        {
            u16 col;
            switch (t)
            {
            case 0: col = dsi ? RGB15(0, 31, 0) : RGB15(31, 0, 0); break;
            case 1: col = ram12 ? RGB15(0, 31, 0) : RGB15(31, 0, 0); break;
            default: col = ram14 ? RGB15(0, 31, 0) : RGB15(31, 0, 0); break;
            }
            col |= BIT(15);
            for (int y = 0; y < 16; y++)
                for (int x = 0; x < 16; x++)
                    bgmem[(t * 17 + y) * 256 + x] = col;
        }
        // Farbwechsel-Flaeche rechts (Lebendigkeit)
        u16 color = (frame % 30 < 15) ? (RGB15(31, 0, 0) | BIT(15))
                                      : (RGB15(0, 0, 31) | BIT(15));
        for (int y = 0; y < 192; y++)
            for (int x = 64; x < 256; x++)
                bgmem[y * 256 + x] = color;

        if (frame % 120 == 0)
            printf("Frame %d\n", frame);
    }
    return 0;
}
