# Gráficos e aplicações

[← Referência](Home.md) · [English](../Graphics.md) | Português | [Español](../es/Graphics.md)

## Framebuffer e display

O console nativo usa framebuffer GOP selecionado pelo firmware: RGBX/BGRX de 32 bits, mínimo 640×400 para console 80×25; COM1 permanece disponível se GOP incompatível. `display` desenha pela CPU e alterna painel do heap com I. Sem servidor de janelas, Mesa, aceleração GPU ou mouse.

## Contrato de aplicação nativa

`snake` UEFI abre EFI/GAMES/SNAKE.EFI via firmware. Em lab, o loader lê o arquivo FAT32, localiza seção PE .app, compara bytes com a build correspondente incorporada e executa a cópia plana independente de posição incorporada, não código arbitrário baixado. R15 aponta para quatro callbacks de console (read_byte, put_byte, write_all, print_int); R14 restaura a pilha do host no retorno. Atualização requer recompilar kernel e jogo juntos. WASD move, Q retorna. É protótipo privilegiado, não loader de processos isolados.

## Adaptador DoomGeneric

`dgtest` mostra cartão estático 320×200 de 32 bits ampliado para 4:3; testa pressionar/soltar HID bruto e tempo UHCI, não um jogo. Q/Esc sai, limite aproximado 30 s. Motor e dados IWAD não incluídos. `check-dg-api` só confere compilação com cabeçalhos. Port futuro exige integração do motor, heap maior, APIs C ausentes e leitura de assets. Sem som ou mouse. Consulte FRNUM em intervalos inferiores a 2048 ms para não perder voltas.


| Função | Contrato |
| --- | --- |
| `int display_draw(volatile uint32_t *base, unsigned w, unsigned h, unsigned pitch, unsigned format, unsigned panel)` | Desenha demo; dimensões >=640×400, pitch >=w e <=16384, h <=16384, pitch pixels por linha, format 0 RGB / 1 BGR; panel booleano, 1 sucesso/0 inválido. |
| `int game_video(volatile uint32_t *fb, unsigned w, unsigned h, unsigned stride, unsigned format)` | Configura framebuffer >=320×200, stride >=w e <=16384, h <=16384, format 0/1; 1 sucesso, 0 inválido. |
| `void DG_Init(void)` | Reinicia tempo e estados das teclas. |
| `void DG_DrawFrame(void)` | Escala buffer de tela para framebuffer GOP. |
| `uint32_t DG_GetTicksMs(void)` | Milissegundos UHCI acumulados, módulo 32 bits; amostrar frequentemente. |
| `void DG_SleepMs(uint32_t n)` | Aguarda n milissegundos por polling. |
| `int DG_GetKey(int *pressed, unsigned char *key)` | 1 para próximo evento pressionar/soltar, 0 nenhum; informa estado e código. |
| `void DG_SetWindowTitle(const char *title)` | Sem efeito, não há gerenciador de janelas. |
| `int game_test(void)` | Executa cartão autônomo; 1 concluído, 0 entrada/tempo indisponível. |
