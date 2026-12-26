# Graphics and applications

[← Reference](Home.md) · English | [Português](pt/Graphics.md) | [Español](es/Graphics.md)

## Framebuffer and display

Native console uses the GOP framebuffer chosen by firmware: RGBX/BGRX 32-bit, at least 640×400 for the 80×25 text console; COM1 remains available if GOP unsupported. `display` draws with CPU and toggles a heap-status panel with I. No window server, Mesa, GPU acceleration or mouse.

## Native application contract

UEFI `snake` launches EFI/GAMES/SNAKE.EFI through firmware. In lab the loader reads the FAT32 file, locates its PE .app section, checks bytes against the embedded matching build, then runs the embedded position-independent flat copy, not arbitrary downloaded code. R15 points at four console callbacks (read_byte, put_byte, write_all, print_int); R14 restores host stack on return. Updates require rebuilding kernel and game together. WASD moves, Q returns. This is a privileged prototype, not an isolated process loader.

## DoomGeneric adapter

`dgtest` displays a static 320×200 32-bit test card expanded to 4:3; it tests raw HID press/release and UHCI time, not a game. Q/Esc exits, approximately 30 s limit. The engine and IWAD data are not included. `check-dg-api` only checks compilation against headers. Future port needs engine integration, larger heap, missing C APIs and asset loading. No sound or mouse. Sample FRNUM at least once in less than 2048 ms to avoid losing wraps.


| Function | Contract |
| --- | --- |
| `int display_draw(volatile uint32_t *base, unsigned w, unsigned h, unsigned pitch, unsigned format, unsigned panel)` | Draw demo; dimensions >=640×400, pitch >=w and <=16384, h <=16384, pitch pixels per row, format 0 RGB / 1 BGR; panel boolean, 1 success/0 invalid. |
| `int game_video(volatile uint32_t *fb, unsigned w, unsigned h, unsigned stride, unsigned format)` | Configure framebuffer >=320×200, stride >=w and <=16384, h <=16384, format 0/1; 1 success, 0 invalid. |
| `void DG_Init(void)` | Reset time and key state. |
| `void DG_DrawFrame(void)` | Scale screen buffer into GOP framebuffer. |
| `uint32_t DG_GetTicksMs(void)` | Elapsed UHCI milliseconds, modulo 32-bit; sample frequently. |
| `void DG_SleepMs(uint32_t n)` | Poll wait for n milliseconds. |
| `int DG_GetKey(int *pressed, unsigned char *key)` | 1 for next press/release event, 0 none; outputs state and code. |
| `void DG_SetWindowTitle(const char *title)` | No-op, no window manager. |
| `int game_test(void)` | Run standalone card; 1 completed, 0 missing input/timing. |
