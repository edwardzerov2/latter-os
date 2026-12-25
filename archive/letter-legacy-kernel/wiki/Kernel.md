# Aplicações Latter no Latter OS

No laboratório QEMU do projeto irmão, a carta do jogo é compilada para a
mesma mídia que contém o terminal. Antes da transição, o comando `snake`
inicia a aplicação EFI. Para jogar no kernel, inicie `make qemu-lab` no
latter-os, digite `lab`, aguarde o prompt e digite `snake`. WASD muda a
direção e Q devolve o controle ao terminal.

No modo nativo, o kernel lê `EFI/GAMES/SNAKE.EFI` por UHCI e FAT32, procura
a seção `.app` e compara seu conteúdo com o código executável dessa build.
A execução usa a cópia idêntica mapeada no kernel. O jogo roda com privilégios
do kernel e usa as rotinas de entrada e saída pela tabela de console.
`Ask(180)` permite que o jogo avance quando o teclado está ocioso.

O alvo `make test-native-snake` do latter-os inicia o laboratório, aguarda dois
quadros e encerra com Q. O guia do sistema descreve como selecionar o firmware
e a imagem. [Latter OS](https://github.com/edwardzerov2/latter-os)
