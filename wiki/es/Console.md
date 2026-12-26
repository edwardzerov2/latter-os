# Comandos y teclas de la consola

[← Referencia](Home.md) · [English](../Console.md) | [Português](../pt/Console.md) | Español

| Comando | Modo | Efecto |
| --- | --- | --- |
| `help` | UEFI / nativo | Enumera comandos. |
| `echo TEXT` | UEFI / nativo | Imprime el texto tras el primer espacio. |
| `clear` | UEFI / nativo | Limpia y vuelve a dibujar la cabecera. |
| `about` | UEFI / nativo | Identifica el proyecto. |
| `status` | UEFI / nativo | Indica modo de firmware o sondeo nativo. |
| `fetch` | UEFI / nativo | Muestra arquitectura, lenguaje, consola y almacenamiento. |
| `ls` | UEFI / lab | Enumera el directorio raíz. |
| `ls EFI` | UEFI / lab | Enumera EFI. |
| `ls EFI/GAMES` | UEFI / lab | Enumera EFI/GAMES. |
| `boot` | UEFI | Finaliza Boot Services; inicia el kernel sin controladores lab. |
| `lab` | UEFI | Finaliza Boot Services; inicializa los controladores de laboratorio QEMU. |
| `exit` | UEFI | Vuelve al firmware. |
| `halt` | boot / lab | Detiene la CPU; no apaga la alimentación. |
| `net` | lab | Indica enlace E1000. |
| `usb` | lab | Indica estado del teclado HID. |
| `ping` | lab | Prueba solo la puerta de enlace QEMU 10.0.2.2 (ARP + ICMP). |
| `snake` | UEFI / lab | Ejecuta Snake del paquete (WASD, Q para salir). |
| `storage` | UEFI / lab | Escribe y relee un archivo de demostración; modifica el volumen. |
| `gamefile` | lab | Lee SNAKE.EFI, comprueba MZ e imprime tamaño en bytes. |
| `keytest` | boot / lab | Espera 500 ms; imprime byte o tiempo agotado. |
| `rtc` | lab | Lee reloj CMOS en HH:MM:SS, sin conversión de zona horaria. |
| `lspci` | lab | Enumera funciones PCI del bus 00 con IDs y clase. |
| `ram` | boot / lab | Muestra RAM convencional, KiB libres y páginas del asignador. |
| `rom` | boot / lab | Muestra fabricante/revisión, versión UEFI y RAM de runtime. |
| `ramtest` | boot / lab | Asigna, verifica y libera una página de 4 KiB. |
| `ctest` | boot / lab | Prueba heap y operaciones de memoria. |
| `sched` | boot / lab | Prueba orden de tareas cooperativas. |
| `vmtest` | lab | Experimento temporal de alias de paginación. |
| `inttest` | lab | Prueba temporal de interrupción de software en IDT. |
| `display` | boot / lab | Abre demo GOP; I alterna panel, Q/Esc sale. |
| `dgtest` | lab | Ejecuta diagnóstico de plataforma DoomGeneric (no Doom). |

Los comandos son ASCII en minúsculas; la línea admite hasta 128 caracteres imprimibles. Solo `echo` y `ls` aceptan argumentos; `ls` solo acepta las tres formas anteriores, con rutas sensibles a mayúsculas. Los comandos de controladores pueden reconocerse tras `boot`, pero no estarán disponibles sin dispositivos lab. Use `lab` solo en una VM desechable.

| Tecla | Efecto |
| --- | --- |
| Enter / LF | Envía la línea (CRLF se procesa una vez) |
| Backspace / DEL | Borra el último byte |
| Ctrl+U | Borra la línea si el dispositivo transmite la combinación |
| WASD / Q | Dirección en Snake / salir |
| I / Q / Esc | Alterna el panel gráfico / vuelve a la consola |
| Flechas, Ctrl, Shift, Espacio | Diagnóstico USB HID directo; Q/Esc sale |

La entrada UEFI depende del firmware. La entrada nativa sondea COM1 y PS/2 con códigos del conjunto 1 y distribución US, más el teclado UHCI HID boot en lab. La serie usa 115200 8N1. `Ask()` espera; `Ask(ms)` espera los milisegundos indicados con temporizador del firmware o sondeo PIT; el timeout devuelve -2. `Native()` indica modo nativo; `Say` y `Put` escriben en la consola activa. Consulte la [referencia del lenguaje](https://github.com/edwardzerov2/letter/blob/main/wiki/es/Home.md) para la sintaxis; los imports Math no están disponibles en este destino.
