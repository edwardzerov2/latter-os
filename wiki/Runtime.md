# Runtime API and memory

[← Reference](Home.md) · English | [Português](pt/Runtime.md) | [Español](es/Runtime.md)

## Memory and execution constraints

Physical page allocation uses the final UEFI map: only conventional, unprotected 4 KiB pages in [1 MiB, 4 GiB), identity mapping, no concurrency. Invalid/overlapping descriptors disable allocations; boot and runtime memory remain reserved. `rom` reports runtime RAM, not firmware flash size.

The independent static first-fit heap has 512 KiB, 16-byte units/alignment and adjacent-free-block coalescing; headers consume capacity. No general libc, user processes, isolation, virtual-memory manager, swap, preemption or SMP. The four cooperative kernel-task slots have 16 KiB stacks. A task must return or yield; a caller drives scheduling.

`vmtest` is a lab-only temporary x86-64 alias: five pages, four-level paging, free PML4 slot 256, identity mapping, PCID off; restores CR3. `inttest` temporarily copies IDT, tests software INT 0xF1 and IRETQ, restores IDT. External interrupts remain disabled. These are isolated experiments, not fault handling or permanent paging.

## Public header functions and internal diagnostics

Memory buffers must be valid over the requested byte count. C strings are NUL-terminated. Functions in runtime/latter.h are not language keywords.


| Function | Contract |
| --- | --- |
| `void *malloc(size_t n)` | Allocate n bytes, NULL for size zero or failure. |
| `void *calloc(size_t count, size_t n)` | Allocate and zero count*n bytes; reject overflow. |
| `void *realloc(void *ptr, size_t n)` | Resize, preserving data; NULL ptr means malloc, zero frees, failed growth preserves original. |
| `void free(void *ptr)` | Release allocated block; NULL ignored. |
| `void *memset(void *dst, int v, size_t n)` | Fill n bytes with low byte of v; return dst. |
| `void *memcpy(void *dst, const void *src, size_t n)` | Copy n non-overlapping bytes; return dst. |
| `void *memmove(void *dst, const void *src, size_t n)` | Copy n bytes allowing overlap; return dst. |
| `int memcmp(const void *a, const void *b, size_t n)` | Compare unsigned bytes; zero equal, negative/positive otherwise. |
| `size_t strlen(const char *s)` | Length before NUL, bytes. |
| `int strcmp(const char *a, const char *b)` | Lexical unsigned-byte comparison of C strings. |
| `size_t heap_free_bytes(void)` | Sum usable bytes of free blocks, excluding headers. |
| `int task_spawn(void (*entry)(void *), void *arg)` | Start cooperative task with argument; 1 success, 0 no slot/entry. |
| `void task_yield(void)` | Yield to dispatcher from task. |
| `int task_step(void)` | Run next task until yield/return; 1 ran, 0 none or already active. |
| `void firmware_snapshot(const u16 *vendor, u32 revision, u32 spec)` | Capture up to 64 vendor chars and revisions before handoff. |
| `int memory_start(const void *raw, u64 bytes, u64 stride, u32 version)` | Validate final UEFI map (v1, max 262144 bytes); 1 valid, 0 invalid. |
| `void *page_alloc(void)` | Allocate and zero one 4 KiB page; NULL unavailable. |
| `int page_free(void *page)` | Free allocated aligned page; 1 success, 0 error. |
| `int memory_report(char *out, u32 cmd)` | 512-byte caller buffer; 60 RAM, 61 firmware, 62 page test; returns bytes. |
| `int libc_check(void) / int task_check(void)` | Heap/memory and cooperative task self-tests; 1 pass, 0 fail. |
| `int vm_check(void) / int interrupt_check(void)` | Lab-only paging/IDT self-tests; 1 pass, 0 fail. |
| `void switch_stack(uintptr_t **save, uintptr_t *load)` | Internal System V stack-context switch; not a general coroutine ABI. |
