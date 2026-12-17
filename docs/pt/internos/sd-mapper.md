# SD Mapper: gravar o firmware e instalar o msxdos

Passo a passo para quem já tem um SD Mapper (FBLabs) com o firmware de fábrica e quer
gravar o firmware de partida do msxdos e instalar o msxdos nos cartões
SD. O exemplo é um MSX1 de 64 KiB sem drive de disquete.

## 0. Antes de tudo: o que já funciona

| Etapa | Situação |
|---|---|
| Firmware para o SD Mapper **V1** (msxsdmapper) | pronto, testado no fMSX do fork |
| Partida pelo cartão, os dois cartões, FAT16 de até 4 GB | testado no fMSX (MSX2 com 256 KiB) |
| INSTALL.COM no segundo cartão | testado no fMSX |
| **MSX1 de 64 KiB, sem Disk ROM, com a mapper do SD Mapper** | testado no fMSX (testes `sdmapper-msx1-cart` e `sdmapper-msx1-internal`): o sistema completo, 512K de mapper, 51K de TPA |
| O mesmo, partindo pelo disquete (ESC), com Disk ROM | testado no fMSX (teste `floppy-sdmram`): o IO.SYS leva as páginas para a mapper do cartucho |
| Gravar a flash com o nosso SDMUPD.COM (`build/updater`), V1 e V2 | testado no fMSX do fork, que emula a flash (testes `updater-v1` e `updater-v2`): cópia de segurança, gravação, conferência e a volta pela cópia; **não testado no hardware** |
| Firmware para o SD Mapper **V2** (msxsdmapperv2), `SDMAPPERv2.ROM` | pronto, testado no fMSX do fork (`-sdmv2`; testes `sdmapperv2-boot`, `sdmapperv2-msx1-cart` e `sdmapperv2-msx1-internal`); o `SDMAPPER.DRV` reconhece sozinho a V1 ou a V2 |

**No hardware real nada disto rodou ainda.** O MSX1 de 64 KiB com o SD
Mapper V1 e a mapper ligada funciona no emulador nas duas situações: o
BIOS já pondo a RAM na mapper do cartucho, ou ficando com a RAM interna
(o firmware leva então as páginas 2 e 3 para a mapper na partida, como o
MSX-DOS 2). Antes de gravar a flash, faça as etapas 1 a 5, e tenha a volta
da etapa 4 pronta.

## 1. O que você precisa

- O SD Mapper e o MSX.
- Um PC com leitor de cartão SD (Linux nos exemplos; no Windows, as
  ferramentas citadas na etapa 9).
- Um cartão SD com o sistema original funcionando no SD Mapper (o cartão que você
  já usa). Ele é o meio de rodar o gravador.
- Um ou dois cartões para o msxdos (SD ou SDHC, até 32 GB; o sistema usa
  partições FAT16 de até 4 GB).
- **Um meio de recuperação** (etapa 4): um gravador de EPROM/flash com
  adaptador PLCC32 (por exemplo o TL866), ou outro MSX com drive de
  disquete, ou alguém que possa regravar o chip.
- Este repositório compilado no PC: `make firmware img install`.

## 2. Identificar a versão do SD Mapper

As duas versões não são compatíveis entre si. **Gravar a imagem de uma
versão na outra inutiliza o cartucho** .

| | V1 (msxsdmapper) | V2 (msxsdmapperv2) |
|---|---|---|
| Chaves | liga/desliga a RAM; **Mapper ou MegaRAM** | liga/desliga a RAM; **escolha do firmware** (duas metades da flash) |
| Mensagem do driver do firmware de fábrica | "SDMapper Driver", "Slot expanded and Memory Mapper enabled", "Slot expander and MegaRAM enabled" ou "Slot expander/Mapper/MegaRAM disabled" | driver v1.1.x para "SD Mapper v2" |
| Gravador da flash do fabricante | SDMUPD.COM | FBL-UPD.COM |
| Chip da flash | AM29F010 (128 KB, PLCC32) | 256 KB, duas metades |

A V1 usa o `build/firmware/SDMAPPERv1.ROM`; a V2, o
`build/firmware/SDMAPPERv2.ROM` (os 128 KB de uma metade da flash, o
firmware em todos os oito bancos: a porta SPI da V2 só aparece com o banco
7 em 4000h-7FFFh). Na V2 a chave da metade deixa o firmware original na outra metade,
como volta. O gravador deste projeto, `build/updater/SDMUPD.COM`, grava as
duas: ele descobre a versão pelo hardware e recusa a imagem da outra.

### Os clones da V1 de "1 MB"

Há clones da V1 vendidos como "SD Mapper/Megaram 1 MB": 512 KB de Mapper
e 512 KB de MegaRAM ao mesmo tempo (na V1 original é uma RAM só, e a
chave escolhe Mapper ou MegaRAM). O msxdos usa só a mapper; a MegaRAM não
é memory mapper. Num deles, antes de gravar, rode no sistema original:

~~~text
A:\>SDMUPD /I
A:\>SDMUPD /B:FLASH.ROM
~~~

O primeiro mostra o registro 4800h e o que cada subslot tem; o segundo só
salva a flash (a volta). O firmware espera a mapper no subslot 3 e os bits
4 e 5 de 4800h em 1 com a RAM ligada; se o `/I` mostrar outra coisa, o
firmware precisa ser ajustado para o clone antes de gravar. No fMSX,
`-sdmram -sdmmega` imita um clone com a MegaRAM no subslot 2 (um palpite:
o layout dos clones não é conhecido).

## 3. Ajustar as chaves (V1)

- **RAM ligada, modo Mapper** (não MegaRAM). Num MSX1 de 64 KiB a mapper de
  512 KB do cartucho é a única mapper; o kernel completo precisa dela.
- Com a RAM ligada o cartucho liga o seu expansor de slots (na V1, a flash
  e os cartões no subslot 1 e a mapper no subslot 3; na V2, 0 e 1):
  **ponha o cartucho num slot não expandido**. Num MSX1 os slots de
  cartucho em geral não são expandidos. Com a RAM desligada não há
  expansor, e num MSX1 de 64 KiB o sistema não tem mapper.
- A MegaRAM serve para carregar jogos MegaROM do disco; ela não é uma
  memory mapper e o msxdos não a usa.

Ligue o MSX com o cartão do sistema original e confira que o sistema original parte e que a
mensagem do driver diz "Slot expanded and Memory Mapper enabled".

## 4. Preparar a volta antes de gravar

O SDMUPD.COM apaga a flash (na V2, só a metade da chave SW1, setor por
setor) e só depois grava. Se faltar energia no meio, ou a imagem não
funcionar na sua máquina:

- Com a flash apagada o MSX ignora o cartucho e parte no BASIC: o hardware
  não estraga, mas **sem um DOS não há como rodar o gravador de novo**.
  Num MSX1 sem drive de disquete a volta é tirar o chip (PLCC32) e
  regravá-lo num gravador, ou usar outro MSX que tenha disquete.
- Tenha no PC a imagem do firmware original para a volta, `ORIGINAL.ROM`
  (128 KB): a cópia que o `SDMUPD /B:` salva (etapa 8), ou a imagem
  gerada pelo repositório do projeto msxsdmapper.

- Confira se o chip está num soquete PLCC32 (em geral está). Se estiver
  soldado, a volta exige retrabalho: pense duas vezes.

## 5. Ensaiar tudo no emulador

O fMSX do fork (<https://github.com/lvitals/fMSX>) emula o SD Mapper V1 com os
dois cartões e, com `-sdmram`, a chave da RAM ligada no modo Mapper (o
expansor e a mapper de 512 KB); com `-sdmv2`, a V2. `-sdcard1` e
`-sdcard2` põem cada imagem num slot de cartão. Na raiz deste repositório:

~~~sh
make firmware img install
cp --sparse=always build/msxdos.img /tmp/sd1.img
build/bin/dostool sparse 1024 /tmp/sd2.img
fmsx -msx2 -ram 256k -rom 5 build/firmware/SDMAPPERv1.ROM -sdmapper 1 \
   -sdcard1 /tmp/sd1.img -sdcard2 /tmp/sd2.img
~~~

Para a V2: `-rom 5 build/firmware/SDMAPPERv2.ROM -sdmapper 1 -sdmv2`.

No MSX emulado: a partida vem do cartão 1; o cartão 2 vazio ganha a letra
seguinte, e `INSTALL D: /Y` (troque D: pela letra dele) o particiona,
formata e copia o sistema.

O seu caso, um MSX1 de 64 KiB sem disquete, com a RAM do cartucho ligada:

~~~sh
fmsx -msx1 -ram 64k -nodiskrom -sdmapper 1 -sdmram -rom 5 build/firmware/SDMAPPERv1.ROM \
   -sdcard1 /tmp/sd1.img -sdcard2 /tmp/sd2.img
~~~

A partida vem do cartão 1, que é A:; `MEM` mostra os 512K da mapper do
cartucho (slot 1-3; na V2, 1-1). Acrescente `-sdmlate` para ensaiar o BIOS que fica
com a RAM interna (o firmware a troca pela mapper do cartucho).

## 6. Os arquivos

Depois de `make firmware img`:

| Arquivo | Para quê |
|---|---|
| `build/firmware/SDMAPPERv1.ROM` | a imagem da flash da V1 (128 KB: o firmware no primeiro banco, FFh no resto) |
| `build/firmware/SDMAPPERv2.ROM` | a imagem de uma metade da flash da V2 (128 KB: o firmware nos oito bancos) |
| `build/msxdos.img` | a imagem do cartão: MBR, uma partição FAT16 com o sistema, os .DRV e as ferramentas |
| `build/updater/SDMUPD.COM` | o gravador da flash, V1 e V2 (`updater/`) |

A imagem do cartão tem 128 MB por padrão. Para uma partição maior:
`make img IMGSIZE=4000` (até 4095 MB por partição; o arquivo é esparso).

O SDMUPD.COM deste projeto (`make updater`) precisa de um DOS compatível com
MSX-DOS 2 (o firmware de fábrica serve). Em relação ao original:

- acha a V1 (porta 5Fh) ou a V2 (página da flash em 7000h) pelo hardware e
  diz a metade da flash na V2 (chave SW1);
- reconhece a imagem (o nosso firmware pela assinatura `MSXDOSFW`, o
  firmware original pelo nome do driver) e recusa a da outra versão (`/F` grava assim
  mesmo);
- `/B:arquivo` salva a flash antes de apagar;
- apaga só o que não está apagado, setor por setor: na V2 a outra metade
  fica; se o chip não apaga setores, `/C` apaga o chip todo (na V2, as
  duas metades);
- confere cada bloco e, no fim, a flash inteira com a imagem.

`SDMUPD /L` lista os chips aceitos; `SDMUPD /E` só apaga; `SDMUPD /I`
só olha (não apaga nem grava a flash): mostra o registro de status da
interface e o que cada subslot do cartucho tem (RAM, MegaRAM, mapper e o
tamanho dela), para conferir um clone antes de gravar. Os chips que
gravam por páginas (AT29C010A, SST29EE010) não são aceitos.

## 7. Copiar o gravador e a imagem para o cartão do sistema original

No PC, com o cartão do sistema original no leitor (a primeira partição dele é
FAT16, o PC a monta):

~~~sh
lsblk                                   # ache o cartão, por exemplo sdb
sudo mount /dev/sdb1 /mnt
sudo cp build/updater/SDMUPD.COM build/firmware/SDMAPPERv1.ROM ORIGINAL.ROM /mnt/
sudo umount /mnt
~~~

## 8. Gravar a flash (no MSX)

1. Ponha o cartão do sistema original no slot 1 do SD Mapper e ligue o MSX.
2. No prompt do sistema original:

   ~~~text
   A:\>SDMUPD /B:FLASH.ROM SDMAPPERv1.ROM
   ~~~

3. Mensagens esperadas (no fMSX):

   ~~~text
   SD Mapper flash updater
   SD Mapper v1 in slot 1, AMD AM29F010
   Image: MSXDOS firmware, SD Mapper v1
   Saving the flash to FLASH.ROM ................................ OK
   Erasing ................................ OK
   Writing ................................ OK
   Verifying ................................ OK
   Done: turn the MSX off and on.
   ~~~

   `FLASH.ROM` é a cópia do que a flash tinha: guarde-a, é a volta (etapa
   12). Na V2 a primeira linha diz `SD Mapper v2 in slot 1-0, ..., half 0
   (SW1)` e a imagem é o `SDMAPPERv2.ROM`.
4. **Não desligue nem aperte reset enquanto ele grava.** Se ele parar
   antes de "Erasing" (imagem recusada, arquivo errado, chip não
   reconhecido), nada foi apagado.
5. Desligue o MSX.

## 9. Gravar o msxdos no cartão

Isto apaga o cartão inteiro. Use um cartão que não seja o do firmware original.

Linux (confira o dispositivo com `lsblk` antes; gravar no disco errado
apaga o seu PC):

~~~sh
lsblk
sudo dd if=build/msxdos.img of=/dev/sdX bs=4M conv=fsync status=progress
sync
~~~

Windows: Win32 Disk Imager, Rufus (modo DD) ou balenaEtcher, com
`msxdos.img`.

## 10. A primeira partida

1. Ponha o cartão do msxdos no slot 1 do SD Mapper.
2. Ligue o MSX. O firmware lê o setor 0 de cada cartão e dá a partida pelo
   primeiro que for um setor de partida (seção 10a):

   ~~~text
   Starting MSX-DOS..........
   ...
   ~~~

   O cartão da partida é a primeira letra livre (A: sem drive de
   disquete); o outro cartão ganha a letra seguinte.
3. Segurando **ESC** durante a partida, o firmware não parte pelo cartão
   (a máquina segue para o disquete ou para o BASIC).

## 10a. Como a partida funciona

O firmware faz o que a BIOS de um PC faz: não conhece sistema de arquivos
nem nome de arquivo. Na partida ele lê o **setor 0** (o MBR, 512 bytes) do
cartão 1 e, se não servir, o do cartão 2, e roda o primeiro que serve:

1. **Firmware** (flash): o setor 0 serve se começa com um salto do Z80
   (`JR`, 18h, ou `JP`, C3h) e termina com a assinatura `55h AAh` de um
   setor de partida de PC. (Um cartão particionado num PC também tem a
   assinatura, mas com código x86, que o Z80 não roda, e um MBR vazio tem
   zeros: o primeiro byte separa os dois.) O firmware monta o ambiente (RAM
   nas páginas 0–2, as rotinas de slot na página 0, um BDOS só de console
   em 0005h/F37Dh), carrega o setor em **C000h** e salta para C000h com A =
   o cartão e IX = o descritor.
2. **MBR** (`boot/mbr.c`, no cartão): se muda para C200h, acha a partição
   ativa (80h) da tabela, carrega o primeiro setor dela em C000h e vai para
   onde aponta o salto de PC do começo dele (EBh xx: em C03Eh no nosso).
3. **Setor de boot** da partição (`boot/bootsect.c`): acha o `IO.SYS` na
   raiz e o carrega em 0100h. Esta parte é do msxdos; outro sistema traz a
   sua.
4. **IO.SYS**: acha e lê o `MSXDOS.SYS` e o `.DRV` pelo descritor (a busca
   na FAT agora é dele, não do firmware).

O **descritor** ("MSXBOOT2", 32 bytes abaixo de (0006h)) é o que o código
da partida e o sistema usam para ler o cartão, como o INT 13h de um PC:

| Offset | O quê |
|---|---|
| +0 | `"MSXBOOT2"` |
| +8 | `JP`: lê A setores, do setor BC DE (B o byte mais alto) mais a base em +14, do cartão em +19, para HL (fora da página 1); A = 0 se leu, senão 1 |
| +11 | `JP`: reservado (A = FFh) |
| +14 | 4 bytes: a base dos setores de +8; 0 na partida, o MBR põe ali o primeiro setor da partição |
| +18 | o slot da interface |
| +19 | o cartão de +8 (1 ou 2): o da partida |
| +20 | 11 bytes: o nome do driver da interface, como numa entrada de diretório (`SDMAPPERDRV`) |
| +31 | o slot da RAM |
| +32 | a entrada do BDOS (só console) |

Os dois cartões já estão inicializados; o sistema pode escrever +14 e +19
para ler outra partição ou o outro cartão.

**Outro sistema operacional**: basta gravar no setor 0 do cartão código Z80
que comece com JR ou JP e termine com 55h AAh. Ele roda em C000h (pode usar
até C3FFh; a pilha está em F51Fh), lê o que quiser pelo descritor e não
precisa de nenhum arquivo com nome fixo. Pode também manter o nosso MBR e
pôr só o seu setor de boot na partição ativa (começando com EBh xx, xx de
1Ch a 7Fh: o código fica em C002h+xx).

O MBR e o setor de boot são gravados pelo `mkdsk -part ... -mbr` (as
imagens `msxdos.img`) e pelo `INSTALL.COM`. Um cartão particionado só pelo
FDISK, sem o INSTALL, fica sem código no MBR, e o firmware não parte por
ele. Um cartão sem partições (o sistema de arquivos no setor 0) também não
parte: precisa de um MBR.

Mensagens do MBR e do setor de boot (uma tecla reinicia; com ESC segurado
na partida, o BASIC):

| Mensagem | Causa |
|---|---|
| No active partition | nenhuma entrada da tabela com 80h |
| Disk read error | o primeiro setor da partição não foi lido |
| Missing operating system | a partição ativa não tem um setor de partida (55h AAh e o salto EBh) |
| Boot error | o setor de boot não achou o IO.SYS na raiz, ou não o leu |

## 11. O segundo cartão

Com o sistema no ar, ponha um cartão vazio no slot 2 e:

~~~text
A:\>INSTALL B: /Y
~~~

(troque B: pela letra do segundo cartão). Ele particiona o cartão inteiro
(uma partição FAT16 de até 4 GB), formata e copia o sistema, os drivers e
as ferramentas, com um CONFIG.SYS e um AUTOEXEC.BAT. O INSTALL recusa a
unidade da partida.

Sem `/Y`, o INSTALL é um menu em 40 colunas, em três passos (setas e
RETURN, ou o número; ESC volta): 1) a unidade, entre todas as achadas (os
drives de disquete e cada dispositivo dos drivers, SD Mapper, Sunrise
IDE..., com drive ou não, e o que cada uma tem); 2) onde: num cartão sem
partições, uma partição no cartão inteiro (FAT16 ou FAT12) ou as suas
partições com o FDISK, que abre direto no cartão (T escolhe FAT12 ou
FAT16, A acrescenta, W grava) e com ESC volta ao INSTALL no mesmo cartão;
num cartão com partições, a partição primária FAT (ela é formatada e fica
ativa); 3) o resumo, para confirmar. Num disquete, o INSTALL só copia os
arquivos (o disquete precisa estar formatado).

Um único cartão de 8 GB não vira um drive de 8 GB: o FAT16 limita cada
drive a 4 GB. Um cartão maior pode ter várias partições, e o MAPDRV liga
as outras partições a letras.

## 12. Voltar ao firmware original

No msxdos, com `SDMUPD.COM` e a cópia `FLASH.ROM` (ou o
`ORIGINAL.ROM`) num cartão:

~~~text
A:\>SDMUPD FLASH.ROM
~~~

e depois desligue. (No fMSX isso foi testado com o msxdos;
no hardware não. Se falhar, a volta é pelo cartão do sistema original num MSX com
disquete ou pelo gravador de chip.)

## 13. Problemas

| Sintoma | Causa provável |
|---|---|
| A máquina parte no BASIC | nenhum cartão com o setor 0 de partida (seção 10a: um cartão feito no PC, ou só pelo FDISK, não tem), ESC apertado, ou a flash vazia |
| Parte, mas o cartão 2 não tem letra | cartão ausente ou não reconhecido; tire e ponha de novo e reinicie |
| "Configuration too large for memory" | a mapper tem menos que o necessário (hoje 256 KiB; o objetivo é 128 KiB) |
| "No SD Mapper found" no SDMUPD | o cartucho num slot expandido com a RAM ligada, ou a flash não respondeu |
| "Flash ID ... not known" | chip que o SDMUPD não conhece (`SDMUPD /L` lista os aceitos) |
| A V2 não parte com a imagem da V1 (ou a V1 com a da V2) | imagem da versão errada: grave a imagem certa pelo SDMUPD.COM (na V2 a outra metade, pela chave SW1, ainda tem o que tinha) |
