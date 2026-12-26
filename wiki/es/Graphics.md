# Gráficos y aplicaciones

[← Referencia](Home.md) · [English](../Graphics.md) | [Português](../pt/Graphics.md) | Español

## Framebuffer y pantalla

La consola nativa usa framebuffer GOP seleccionado por firmware: RGBX/BGRX de 32 bits, mínimo 640×400 para consola 80×25; COM1 sigue disponible si GOP no es compatible. `display` dibuja por CPU y alterna el panel de heap con I. Sin servidor de ventanas, Mesa, aceleración GPU ni ratón.

## Contrato de aplicación nativa

`snake` UEFI abre EFI/GAMES/SNAKE.EFI por firmware. En lab, el cargador lee archivo FAT32, localiza sección PE .app, compara bytes con la compilación correspondiente incorporada y ejecuta la copia plana independiente de posición incorporada, no código arbitrario descargado. R15 apunta a cuatro callbacks de consola (read_byte, put_byte, write_all, print_int); R14 restaura la pila del host al retornar. Actualización requiere recompilar kernel y juego juntos. WASD mueve, Q retorna. Es prototipo privilegiado, no cargador de procesos aislados.

## Adaptador DoomGeneric

`dgtest` muestra tarjeta estática 320×200 de 32 bits ampliada a 4:3; prueba pulsación/liberación HID directa y tiempo UHCI, no un juego. Q/Esc sale, límite aproximado 30 s. Motor y datos IWAD no incluidos. `check-dg-api` solo comprueba compilación con cabeceras. El futuro port requiere integración del motor, heap mayor, APIs C ausentes y carga de recursos. Sin sonido ni ratón. Consulte FRNUM en intervalos inferiores a 2048 ms para no perder vueltas.


| Función | Contrato |
| --- | --- |
| `int display_draw(volatile uint32_t *base, unsigned w, unsigned h, unsigned pitch, unsigned format, unsigned panel)` | Dibuja demo; dimensiones >=640×400, pitch >=w y <=16384, h <=16384, pitch píxeles por fila, format 0 RGB / 1 BGR; panel booleano, 1 éxito/0 inválido. |
| `int game_video(volatile uint32_t *fb, unsigned w, unsigned h, unsigned stride, unsigned format)` | Configura framebuffer >=320×200, stride >=w y <=16384, h <=16384, format 0/1; 1 éxito, 0 inválido. |
| `void DG_Init(void)` | Reinicia tiempo y estados de teclas. |
| `void DG_DrawFrame(void)` | Escala búfer de pantalla al framebuffer GOP. |
| `uint32_t DG_GetTicksMs(void)` | Milisegundos UHCI acumulados, módulo 32 bits; muestrear con frecuencia. |
| `void DG_SleepMs(uint32_t n)` | Espera n milisegundos por sondeo. |
| `int DG_GetKey(int *pressed, unsigned char *key)` | 1 para siguiente evento pulsar/liberar, 0 ninguno; entrega estado y código. |
| `void DG_SetWindowTitle(const char *title)` | Sin efecto, no hay gestor de ventanas. |
| `int game_test(void)` | Ejecuta tarjeta autónoma; 1 completado, 0 entrada/tiempo no disponible. |
