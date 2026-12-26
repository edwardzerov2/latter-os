# Hoja de ruta y validación

[← Referencia](Home.md) · [English](../Roadmap.md) | [Português](../pt/Roadmap.md) | Español

## Estado y próximos pasos

| Área | Estado actual | Próximo hito |
| --- | --- | --- |
| Arranque y consola | UEFI x86-64 y consola nativa por sondeo implementados | Validar otros firmwares/VMs; arranque físico no confirmado |
| Controladores | PCI lab, UHCI HID/almacenamiento USB, E1000, RTC | Soporte seguro de otros controladores (no implementado), sin lab físico |
| Sistema de archivos | Abstracción de bloques, lectura/listado FAT32 8.3 y escritura demo | Crear/cerrar/reabrir/leer/actualizar/borrar genéricamente, asignación y errores seguros |
| Apps | Snake del paquete, copia nativa incorporada correspondiente | Cargador general validado y contrato estable de aplicaciones |
| Runtime | Asignador de páginas, heap pequeño, tareas cooperativas; experimentos VM/IDT aislados | Paginación permanente, gestión de errores, runtime más robusto |
| Gráficos | Consola/demo GOP, diagnóstico del adaptador DoomGeneric | Integración del motor, recursos, entrada/audio y heap mayor |
| Organización del volumen | Volumen EFI FAT32 único en MBR | Separar sistema/datos y conservar partidas al actualizar |
| ARM64 | No implementado en OS | Definir arranque, memoria y dispositivos de arquitectura; destino cruzado del lenguaje separado |
| Localización | Documentación canónica en inglés; traducciones pt/es | Catálogo de mensajes, comandos estables, ayuda y diagnósticos traducidos; aún sin selector de idioma |

La hoja de ruta original avanzó de arranque/consola (etapa 0), teclado/almacenamiento lab (1), abstracción de bloques (2), archivos/directorios genéricos (3), Snake nativo (4), a organización del volumen (5). Ya existen lectura y listado; escritura arbitraria y carga general no.

## Límite de comprobaciones

Las pruebas en host cubren geometría de disco, bytes EFI, PE reubicado con firmware/puertos simulados, modelos HID e ICMP, cadenas FAT, memoria, runtime, pantalla y gamefile. La hoja de ruta histórica registró pruebas lab en QEMU con imágenes pequeña y grande. No demuestra compatibilidad física. Los scripts opcionales actuales prueban Snake nativo y runtime por serie en QEMU; ejecútelos antes de afirmar nuevos resultados de integración.

Cada etapa debe ser ejecutable y probada. Nunca automatice cambios de medios físicos. El backend ARM64 y bootstrap nativo del lenguaje no prueban arranque ARM64 de OS.
