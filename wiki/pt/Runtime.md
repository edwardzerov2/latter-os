# API de runtime e memória

[← Referência](Home.md) · [English](../Runtime.md) | Português | [Español](../es/Runtime.md)

## Memória e execução

A alocação física usa o mapa final UEFI: páginas convencionais não protegidas de 4 KiB no intervalo [1 MiB, 4 GiB), identidade e sem concorrência. Descritores inválidos/sobrepostos desativam alocações; memória de boot e runtime fica reservada. `rom` informa RAM de runtime, não tamanho da flash.

O heap estático independente usa first-fit, 512 KiB, unidades e alinhamento de 16 bytes; reúne blocos livres adjacentes, e cabeçalhos consomem capacidade. Sem libc geral, processos de usuário, isolamento, gerenciador de memória virtual, swap, preempção ou SMP. Quatro slots de tarefas cooperativas de kernel têm pilhas de 16 KiB. A tarefa precisa retornar ou ceder; o chamador avança a fila.

`vmtest` é um alias x86-64 temporário exclusivo de lab: cinco páginas, paginação de quatro níveis, slot PML4 256 livre, identidade, PCID desligado; restaura CR3. `inttest` copia temporariamente IDT, testa INT 0xF1 e IRETQ, restaura IDT. Interrupções externas seguem desativadas. São experimentos isolados, não tratamento de falhas nem paginação permanente.

## Funções do cabeçalho e diagnósticos internos

Buffers de memória devem ser válidos por toda a quantidade de bytes pedida. Strings C terminam em NUL. Funções de runtime/latter.h não são palavras-chave da linguagem.


| Função | Contrato |
| --- | --- |
| `void *malloc(size_t n)` | Aloca n bytes, NULL se zero ou falha. |
| `void *calloc(size_t count, size_t n)` | Aloca e zera count*n bytes; rejeita overflow. |
| `void *realloc(void *ptr, size_t n)` | Redimensiona preservando dados; ptr NULL equivale a malloc, zero libera, falha de crescimento preserva original. |
| `void free(void *ptr)` | Libera bloco alocado; ignora NULL. |
| `void *memset(void *dst, int v, size_t n)` | Preenche n bytes com byte baixo de v; retorna dst. |
| `void *memcpy(void *dst, const void *src, size_t n)` | Copia n bytes sem sobreposição; retorna dst. |
| `void *memmove(void *dst, const void *src, size_t n)` | Copia n bytes permitindo sobreposição; retorna dst. |
| `int memcmp(const void *a, const void *b, size_t n)` | Compara bytes sem sinal; zero se igual, negativo/positivo nos demais casos. |
| `size_t strlen(const char *s)` | Comprimento em bytes antes do NUL. |
| `int strcmp(const char *a, const char *b)` | Compara strings C lexicograficamente por bytes sem sinal. |
| `size_t heap_free_bytes(void)` | Soma bytes úteis dos blocos livres, sem cabeçalhos. |
| `int task_spawn(void (*entry)(void *), void *arg)` | Cria tarefa cooperativa com argumento; 1 sucesso, 0 sem slot/entry. |
| `void task_yield(void)` | Cede ao dispatcher quando em tarefa. |
| `int task_step(void)` | Executa próxima tarefa até ceder/retornar; 1 executou, 0 nenhuma ou já ativa. |
| `void firmware_snapshot(const u16 *vendor, u32 revision, u32 spec)` | Registra até 64 caracteres do fabricante e revisões antes da transição. |
| `int memory_start(const void *raw, u64 bytes, u64 stride, u32 version)` | Valida mapa UEFI final (v1, máx. 262144 bytes); 1 válido, 0 inválido. |
| `void *page_alloc(void)` | Aloca e zera uma página de 4 KiB; NULL indisponível. |
| `int page_free(void *page)` | Libera página alinhada alocada; 1 sucesso, 0 erro. |
| `int memory_report(char *out, u32 cmd)` | Buffer de 512 bytes; 60 RAM, 61 firmware, 62 teste de página; retorna bytes. |
| `int libc_check(void) / int task_check(void)` | Autotestes de heap/memória e tarefas; 1 passa, 0 falha. |
| `int vm_check(void) / int interrupt_check(void)` | Autotestes de paginação/IDT só lab; 1 passa, 0 falha. |
| `void switch_stack(uintptr_t **save, uintptr_t *load)` | Troca interna de contexto de pilha System V; não é ABI geral de corrotinas. |
