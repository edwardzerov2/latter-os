# API del runtime y memoria

[← Referencia](Home.md) · [English](../Runtime.md) | [Português](../pt/Runtime.md) | Español

## Memoria y ejecución

La asignación física usa el mapa final UEFI: páginas convencionales no protegidas de 4 KiB en [1 MiB, 4 GiB), mapeo identidad y sin concurrencia. Descriptores inválidos o solapados desactivan asignaciones; memoria de arranque y runtime permanece reservada. `rom` indica RAM de runtime, no tamaño de flash.

El heap estático independiente usa first-fit, 512 KiB, unidades y alineación de 16 bytes; reúne bloques libres adyacentes, y cabeceras consumen capacidad. Sin libc general, procesos de usuario, aislamiento, gestor de memoria virtual, swap, apropiación ni SMP. Cuatro slots de tareas cooperativas del kernel tienen pilas de 16 KiB. La tarea debe retornar o ceder; el llamador avanza la cola.

`vmtest` es un alias x86-64 temporal exclusivo de lab: cinco páginas, paginación de cuatro niveles, slot PML4 256 libre, identidad, PCID desactivado; restaura CR3. `inttest` copia temporalmente IDT, prueba INT 0xF1 e IRETQ, restaura IDT. Interrupciones externas permanecen desactivadas. Son experimentos aislados, no gestión de fallos ni paginación permanente.

## Funciones de cabecera y diagnósticos internos

Los búferes deben ser válidos para toda la cantidad de bytes solicitada. Las cadenas C terminan en NUL. Las funciones de runtime/latter.h no son palabras clave del lenguaje.


| Función | Contrato |
| --- | --- |
| `void *malloc(size_t n)` | Asigna n bytes, NULL si cero o fallo. |
| `void *calloc(size_t count, size_t n)` | Asigna y pone a cero count*n bytes; rechaza desbordamiento. |
| `void *realloc(void *ptr, size_t n)` | Redimensiona conservando datos; ptr NULL equivale a malloc, cero libera, fallo de ampliación conserva original. |
| `void free(void *ptr)` | Libera bloque asignado; ignora NULL. |
| `void *memset(void *dst, int v, size_t n)` | Rellena n bytes con byte bajo de v; devuelve dst. |
| `void *memcpy(void *dst, const void *src, size_t n)` | Copia n bytes sin solapamiento; devuelve dst. |
| `void *memmove(void *dst, const void *src, size_t n)` | Copia n bytes permitiendo solapamiento; devuelve dst. |
| `int memcmp(const void *a, const void *b, size_t n)` | Compara bytes sin signo; cero si iguales, negativo/positivo si no. |
| `size_t strlen(const char *s)` | Longitud en bytes antes de NUL. |
| `int strcmp(const char *a, const char *b)` | Compara cadenas C lexicográficamente por bytes sin signo. |
| `size_t heap_free_bytes(void)` | Suma bytes útiles de bloques libres, sin cabeceras. |
| `int task_spawn(void (*entry)(void *), void *arg)` | Crea tarea cooperativa con argumento; 1 éxito, 0 sin slot/entry. |
| `void task_yield(void)` | Cede al dispatcher desde tarea. |
| `int task_step(void)` | Ejecuta siguiente tarea hasta ceder/retornar; 1 ejecutada, 0 ninguna o ya activa. |
| `void firmware_snapshot(const u16 *vendor, u32 revision, u32 spec)` | Registra hasta 64 caracteres del fabricante y revisiones antes de transición. |
| `int memory_start(const void *raw, u64 bytes, u64 stride, u32 version)` | Valida mapa UEFI final (v1, máx. 262144 bytes); 1 válido, 0 inválido. |
| `void *page_alloc(void)` | Asigna y pone a cero una página de 4 KiB; NULL no disponible. |
| `int page_free(void *page)` | Libera página alineada asignada; 1 éxito, 0 error. |
| `int memory_report(char *out, u32 cmd)` | Búfer de 512 bytes; 60 RAM, 61 firmware, 62 prueba de página; devuelve bytes. |
| `int libc_check(void) / int task_check(void)` | Autopruebas de heap/memoria y tareas; 1 pasa, 0 falla. |
| `int vm_check(void) / int interrupt_check(void)` | Autopruebas de paginación/IDT solo lab; 1 pasa, 0 falla. |
| `void switch_stack(uintptr_t **save, uintptr_t *load)` | Cambio interno de contexto de pila System V; no es ABI general de corrutinas. |
