# Trabalho futuro

O que ainda falta no msxdos, por área. Os itens marcados **problema
conhecido** são defeitos ou lacunas já observados.

## Situação e problemas conhecidos

- **Modo reserva sobre uma Disk ROM DOS 2:** quando o `IO.SYS` se recusa a
  publicar o kernel (num turbo R, por exemplo), o sistema continua com o
  kernel dessa ROM e o COMMAND.COM no modo DOS 1. A volta de um programa
  relê o COMMAND.COM inteiro do disco, o que leva alguns segundos num
  disquete. Poderia reler só a parte DOS 1, como já faz sobre uma ROM DOS 1.
- **Hardware real.** Nada rodou ainda em hardware real: o firmware de
  partida, o `SDMUPD.COM`, o `SUNRISE.DRV` no clone do Sunrise IDE e o
  `SDMAPPER.DRV`. A gravação da flash da v2 pelo `FBL-UPD.COM` de fábrica
  não foi ensaiada. `SDMUPD /E` e `/C` não foram testados.
- **Clones "1 MB" da v1:** o layout real (subslots, registro `4800h`) não é
  conhecido. O firmware pode precisar de ajuste.

## Drivers e discos

- Reconhecer cada interface suportada em qualquer slot, primário ou
  expandido, pelo próprio hardware, e mapear suas unidades para letras.
- O `DEVICE=` dar letra também às outras partições de cada dispositivo (hoje
  só a primeira; as outras pelo `MAPDRV`).
- Drivers novos:
  - `MFRSD.DRV`: MegaFlashROM SCC+ SD;
  - `SPC.DRV`: MEGA-SCSI e WAVE-SCSI (controlador MB89352);
  - `WD33C93.DRV`: Gouda/Novaxis SCSI (controlador WD33C93).
- Testar cada driver e a instalação no openMSX com a extensão de cada
  interface, e no WebMSX quando ele emular a interface.
- Drivers de terceiros na interface v3 devem funcionar trocando só a
  assinatura (mesma tabela de saltos e endereços fixos). Decidir o que o
  kernel faz com um driver de terceiros com outra assinatura achado noutro
  slot: ignorar, ou aceitar a assinatura dele por compatibilidade.
- Um SDK em C para o alefc (cabeçalhos, modelos de driver e de ferramenta),
  instalado em `PREFIX/lib/msxdos`.

## Firmware de partida

- Um firmware neutro para o SD Mapper v1: partida pelo setor de boot da
  partição ativa e uma interface de setores documentada (INIT, INFO,
  STATUS, READ, WRITE) que qualquer sistema operacional do MSX possa usar. O
  setor de boot do msxdos lê o sistema por ela.
- O driver do msxdos como adaptador dessa interface de setores, na página 3
  ou num segmento de outra mapper, para que o sistema completo rode com
  128 KiB, também na partida pelo firmware.
- O mesmo modelo para o Sunrise IDE: firmware neutro e adaptador.
- Baixar de 256 KiB para 128 KiB a memória exigida na partida pelo firmware
  (hoje, "Configuration too large for memory").

## Memória

### 64 KiB sem mapper

Hoje uma máquina de 64 KiB roda no modo DOS 1. Um kernel completo ali exigiria
um kernel em overlays, feito dos mesmos bancos canônicos: núcleo, FCB,
console e entrada residentes, e Disk BASIC, formatação, partições e o resto
lidos do disco quando usados. O plano:

1. **Protótipo (P1):** carregar o kernel em overlays do disquete e medir a TPA
   e o tempo de abrir, ler 1 KiB e fechar, `DIR` e `COPY` num MSX1 de 64 KiB.
   Decidir pelos números se segue.
2. **Transições pela página 1.** Se o núcleo rodar na página 1, a página 1 do
   programa não fica visível durante a chamada. As cópias para a TPA na
   página 1 têm de passar por uma rotina residente na página 3. O código, a
   pilha, o estado e o endereço de retorno dela ficam todos na página 3. Ela
   troca só o slot (nunca o banco), deixa as interrupções desligadas só em
   blocos curtos (uma página inteira com interrupções desligadas leva
   ~105 ms) e restaura o slot da página 1 do kernel e o registrador
   secundário antes de voltar. Casos de teste: RAM e ROM em slots primários
   diferentes; no mesmo slot primário expandido; RAM expandida com a ROM em
   slot primário; chamada aninhada; interrupções em cada janela.
3. **Limite da TPA.** Sem mapper, os dados do kernel ficam nos mesmos
   endereços da página 2. O `ALL_P2` tem de recusar (`E_NORAM`) toda alocação
   abaixo de `HEAP_FLOOR = B212h - H`, onde `H` é o orçamento do heap. Hoje
   ele só recusa abaixo de `8000h` (`kernel/bank2/kinit.c`). Exemplo de
   orçamento: 3 604 (partida) + 464 (8 arquivos abertos a mais) + 512
   (ambiente) + 66 (um processo aninhado) + 128 (fragmentação) = 4 774 bytes,
   o que dá `HEAP_FLOOR = 9F6Ch` e uma TPA de ~39 KiB. O kernel tem de
   calcular a TPA na partida a partir do mesmo piso, e os testes têm de
   conferir `MEMORY` e "Bytes free".
4. **Pontos a tratar:** `bank2/err.c` lê o banco corrente em `40FFh`;
   `bank2/val.c` salta para a tabela do driver no banco 0; `bank2/misc.c`
   devolve o texto de versão do banco 0 no `_DOSVER`; `GE_BANK_VAR` é código
   automodificável no banco 2 e não roda da ROM. Os `.BTM` e o `SHELLRAM` do
   `COMMAND.COM` precisam de alternativa sem segmento da mapper.

A branch `rom-prototype` guarda um protótipo anterior, congelado, de kernel
sem mapper (disposição D, medida com `make bench`). Serve só de referência.

### Um kernel DOS 1 próprio

Decidido em 2026-12-30, não implementado: em 64 KiB, o `IO.SYS` instala na RAM
um kernel DOS 1 pequeno, e a Disk ROM fica só com o hardware (`DSKIO`,
`DSKCHG`, `GETDPB`). O modo DOS 1 passa a ser igual em toda máquina. É a única
exceção à regra "Um kernel só" ([kernel.md](internos/kernel.md)), e o kernel da
ROM continua como reserva se a instalação falhar.

- **Alcance:** FAT12, FCB, funções `00h`-`1Bh`, `21h`-`24h`, `26h`-`28h` e
  `2Ah`-`30h`. Sem subdiretórios, handles nem ambiente. É escrito a partir da
  documentação pública das funções e de testes de comportamento.
- **Memória, medida** em um MSX1 de 64 KiB no fMSX, com uma unidade: a TPA é
  `0100h`-`C3CFh`, 49.872 bytes. A parte DOS 1 do `COMMAND.COM` ocupa
  `0100h`-`91D2h`, 37.075 bytes, sem a pilha e os buffers. O `IO.SYS` tem
  `C3D0h`-`DF94h`, e o kernel da Disk ROM, `DF95h`-`F197h`, aproximadamente.
- **Limite:** `(0006h)` não abaixo de `A100h`, uma TPA de 40 KiB. Sobram 8.912
  bytes para o código; mais que isso, só com o que sair da parte residente do
  `IO.SYS`, que este kernel torna em parte inútil.
- **Mapa:** o código fica logo abaixo de `C3D0h`, nas páginas 2 e 3. Seus
  buffers tomam o lugar dos do kernel da Disk ROM. Nada fica na página 1, que é
  da Disk ROM durante o `DSKIO`; uma transferência para a página 1 do programa
  passa por um buffer de setor na página 3.

### Outros itens de memória

- Suportar 128 KiB com reutilização, sem exigir nove segmentos livres.
- Suportar 256 KiB ou mais pela disposição eager.
- Detectar a mapper separadamente da geração do MSX e do VDP.
- Distribuir mais de 4 MB por várias mappers e slots (hoje o kernel tem
  lugar para quatro registros de mapper).
- O BASIC restaurar slots, páginas, hooks e o driver antes de voltar, e o
  `CALL SYSTEM` reencontrar ou reinstalar o mesmo kernel e shell. Repetir
  BASIC → sistema → BASIC sem perder a unidade, o estado ou os segmentos.

## COMMAND.COM

- Remover o shell FCB reduzido e a escolha dele pelo ambiente.
- Validar sintaxe, parâmetros, opções, limites, códigos de retorno e efeitos
  dos 78 comandos conforme
  [internos/comandos-do-shell.md](internos/comandos-do-shell.md).
- Validar `.COM`, `.BAT`/`.BTM`, aliases, variáveis, funções, pipes e
  redirecionamento.
- Validar `MODE 40/80` pela capacidade do VDP, não pelo meio de partida.
- Mensagens em japonês (o `command/jmessages.c` está no fonte; ainda não é
  ligado).
- Um comando `CALL` como o do MS-DOS (um lote chamar outro e voltar). O nome
  está livre.

## Kernel

- Passar rotinas de `__asm` para C, uma a uma, quando a versão em C couber no
  banco. Isso depende da geração de código do alefc no Z80 (veja
  [Compilador](#compilador)).
- As tabelas de bytes e de endereços que restam nos módulos (`err`, `kinit1`,
  `dev`, `find`, `buf`…) para C, depois de conferir que nenhum código conta
  com a posição delas.
- `struct` para o DPB, a entrada de diretório e a UPB (setor de boot);
  unidade, dispositivo, buffer, FIB, FAB e FCB já estão em
  `kernel/structs.h`.
- Código C nos bancos 2 e 3 precisa das rotinas de quadro do compilador
  nesses bancos (no banco 2, ligadas no endereço da página 0).
- Mensagens do kernel em japonês (hoje só a variante `NO_J_MSG`).
- `include/`: `_SEEK` é definido com dois valores. Conferir `include/` com
  `kernel/sdk.h`.

## Build e identidade

- Conferir tamanho, assinatura e hash de cada banco em todos os artefatos, e
  os hashes de `IO.SYS`, `MSXDOS.SYS` e `COMMAND.COM` entre os meios.
- Fazer o build falhar diante de divergência, estouro ou comando substituto.
- Builds reproduzíveis a partir de árvore limpa.
- Tirar a instrumentação de desenvolvimento dos artefatos finais, e os
  caminhos provisórios e o código morto que restarem.

## Testes

- Partida pelo disquete sem ROM de sistema com 64, 128 e 256 KiB ou mais, e
  partida pela imagem de disco no IDE.
- Confirmar por versão e assinatura que o kernel ativo é o do msxdos.
- Rodar os 78 comandos e comparar saída, código de retorno e efeitos.
- Comandos externos, lotes, aliases, pipes e redirecionamento.
- Criar, ler, alterar, copiar, mover e apagar arquivos; criar, entrar,
  renomear e remover diretórios; persistência depois de um reset.
- Um teste por função do BDOS, com os casos de erro.
- Sistemas de arquivos: FAT12 (360K, 720K) e FAT16 (32 MB, 2 GB, 4 GB).
- Disk BASIC: `FILES`, `SAVE`/`LOAD`, `OPEN`/`FIELD`/`GET`/`PUT`, `DSKI$`,
  `DSKO$`.
- Cada ferramenta `.COM`.
- Desempenho: ciclos de `_READ`/`_WRITE` de 64 KB e de `_FFIRST`.
- openMSX em MSX1, MSX2, MSX2+ e turbo R nos modos Z80 e R800.

## Compilador

Itens da toolchain alef (<https://github.com/lvitals/alef>), com teste lá:

- As rotinas de apoio do compilador (quadro, multiplicação, divisão, 32 bits:
  `runtime/bare/z80/rtsoft_*`) só são ligadas na primeira região. Código C de
  outro `SEGMENT` que as chama salta para o banco errado. O kernel contorna
  com `kernel/rt.c`. Falta no alef-ld um modo de pôr as rotinas em todos os
  segmentos, no mesmo endereço.
- Geração de código Z80 perto da escrita à mão (argumentos em registradores,
  variáveis locais de 8 e 16 bits em registradores, aritmética de 8 bits em A,
  `djnz` e ponteiros em pares). É isso que permite passar a maior parte do
  kernel para C.
- alef-as: `.rept` com contador; imediato de 8 bits com símbolo de outro
  objeto; `.ds` com tamanho que é diferença de símbolos; `.globl` de um
  símbolo absoluto.
- alefc: `#if` sobre um nome que não é macro vale zero sem aviso;
  `ex af,af'` dentro de `__asm` faz o pré-processador avisar;
  `--target=z80-bare -fsyntax-only` chama o montador e falha.
