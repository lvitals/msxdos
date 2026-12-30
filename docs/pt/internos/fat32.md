# FAT32

Como o FAT32 funciona no kernel, nas ferramentas e na partida. O `FDISK` e o
`INSTALL` criam volumes FAT32, o `FORMAT /Q` os limpa e o `CHKDSK` os confere.
Nos testes, o `mkdsk -part32` cria imagens, e o `dostool fatcheck` as confere.

## Limites

| | |
|---|---|
| Volume | de 33 MB a 2 TB, o máximo da tabela de partições |
| Arquivo | 4 GB menos 1 byte |
| Kernel | só o DOS 2: o modo DOS 1 recusa o volume |
| Driver | só os do msxdos: um driver antigo recebe setores de 23 bits |
| Imagem montada | não pode ser FAT32, mas o arquivo dela pode estar em um volume FAT32 |

Fora do escopo: nomes longos (só o nome 8.3 aparece), exFAT e setores que não
sejam de 512 bytes.

## Espaço

Bytes livres em cada banco do kernel antes do FAT32. Com a leitura e a
gravação e as ferramentas prontas restam 52 no banco 2, 2233 no 4 e 2420 no 6:

| Banco | Livre | Uso para o FAT32 |
|---|---|---|
| 1 | 3847 | |
| 2 | 2913 | FAT, buffers, diretórios e arquivos: só o que roda em todo acesso |
| 3 | 10899 | nenhum: guarda o FDISK, que é copiado para a página 2 |
| 4 | 3261 | contagem do espaço livre, `_GETCLUS`, FSInfo, DPB do MSX |
| 6 | 3436 | leitura do BPB (`NEW_UPB6`), `FORMAT` |

O banco 2 está cheio. Para abrir espaço, `CLEAN_DISK`/`DIRTY_DISK` e `Q_FAT_INIT` podem ir
para o banco 4, porque rodam pouco.

As estruturas abaixo ficam no segmento de dados do kernel, no mapper, e por
isso não tiram nada da TPA.

## Clusters de 32 bits

- **Nos registradores,** o cluster continua em `DE` (ou `BC`), e uma variável
  nova, `CLU_HI`, guarda a sua palavra alta, na entrada e na saída de
  `Q_FAT_LOOKUP`, `Q_CLU_TO_SEC`, `Q_FAT__SET`, `Q_AL_CLUSTERS` e
  `Q_FR_CHAIN`. Em FAT12 e FAT16 essas rotinas não olham para ela: esses
  caminhos só ganham um teste do tipo do volume. Quando há dois clusters, a
  palavra alta do segundo, em `BC`, fica em `LNK_HI`: o valor que o
  `Q_FAT__SET` grava e o primeiro cluster que o `Q_AL_CLUSTERS` devolve.
- **Fim da cadeia:** `DE` = `FFFFh` e `CLU_HI` = `FFFFh`. Em FAT32 o `FFFFh`
  sozinho é a metade baixa de um cluster válido (`1FFFFh`), e por isso todo
  teste de cluster negativo precisa olhar as duas.
- **Nas estruturas,** nenhum campo muda de lugar. As palavras altas vão para
  lugares novos:

| Estrutura | Onde |
|---|---|
| Descritor de unidade | Posições 106 a 127, no lugar dos campos do arquivo montado (`UD_MOUNT_*`) |
| Arquivo aberto (`FAB_*`) | No fim; cresce de 55 para 66 bytes |
| FIB | Bytes 56 a 63, hoje sem uso |
| FCB | Em campos que mudam de significado, veja abaixo |

Uma imagem montada tem no máximo 65535 setores, pouco para ser FAT32: um
descritor nunca precisa dos dois usos das posições 106 a 127. Todos os
descritores têm 128 bytes, em vez de 106. Por isso o `BUFFERS 99` chega a 19
buffers em um MSX2 de 128 KiB, um a menos que antes. Os 22 bytes são:

| Tamanho | Campo |
|---|---|
| 4 | Setores por FAT |
| 2 | Primeiro setor de dados, palavra alta |
| 2 | Quantidade de clusters, palavra alta |
| 4 | Cluster da raiz |
| 2 | Cluster do diretório atual, palavra alta |
| 2 | Próximo cluster a alocar, palavra alta |
| 2 | Setor do FSInfo |
| 4 | Quantidade de clusters livres |

A FAT ativa, quando o espelhamento está desligado, fica em
`UD_FIRST_ROOT_DIR_SECTOR`, que não tem uso em FAT32.

No FIB não cabe tudo: os bytes 56 a 59 guardam o primeiro cluster da entrada,
60 e 61 a palavra alta de `DE_START`, e 62 e 63 a de `DE_CLUSTER`. O `_FNEXT`
recalcula o próximo cluster e o setor a partir deles.

Um FCB não tem byte livre. Em FAT32 o seu primeiro cluster ocupa as posições
26 a 29, e o cluster do diretório, 24, 25, 30 e 31. A posição já alcançada na
cadeia, que ficava ali, vai para uma variável do kernel, que a guarda para o
último FCB usado. Com outro FCB a cadeia é seguida desde o começo.

## O diretório raiz

A marca da raiz continua: um cluster negativo em
`UD_CURRENT_DIR_FIRST_CLUSTER`, `DE_START` e `FAB_FIRST_DIR_CLUSTER`. Só o
`Q_DI_FIRST` a troca pelo cluster da raiz, e daí em diante a raiz é lida como
um subdiretório. Todos os testes de raiz existentes continuam valendo, e `..`
com cluster 0 ainda quer dizer raiz. O que precisa mudar é o código que supõe
que a raiz não cresce.

## Gravação

- **FAT:** os 4 bits altos de cada entrada são mantidos. Todas as cópias são
  gravadas, ou só a ativa, se o espelhamento estiver desligado.
- **Alocação:** a procura continua do último cluster alocado, que na primeira
  vez vem do FSInfo, e dá a volta no disco uma vez. Se o disco encher, o que
  já foi alocado naquela gravação volta a ficar livre.
- **FSInfo:** a quantidade de clusters livres e o último alocado são gravados
  depois de cada alocação e de cada liberação. Um valor maior que o volume, ou
  `FFFFFFFFh`, não é usado: a FAT inteira é contada, mas só quando alguém
  pergunta pelo espaço livre; até lá o FSInfo fica com `FFFFFFFFh`. Veja
  [Velocidade](#velocidade). Depois de uma gravação por `_WRDRV` ou `_WRABS` a quantidade
  é lida de novo.
- **Tamanho:** um arquivo tem no máximo 4 GB menos 1 byte.

O `UNDEL` não tem em FAT32 a cópia atrasada da FAT que usa em FAT12 e FAT16.
Ele supõe que o arquivo apagado estava em um pedaço só, a partir do primeiro
cluster, que a entrada do diretório guarda. Se algum desses clusters já está em
uso, o arquivo volta mais curto. Um arquivo que estava fragmentado volta com
conteúdo errado, sem aviso. Para ajudar, com 65536 clusters livres ou mais o
kernel não reusa logo os que acabaram de ser liberados. O código está em
`tools/lib/undel32.c`.

Em uma imagem montada, a palavra alta do primeiro cluster e o byte alto do
primeiro setor ficam no lugar de `UD_FIRST_DEVICE_SECTOR`, que ali não tem uso.

## Formatação

- **`FDISK`** propõe o primeiro sistema de arquivos em que cabe o espaço livre:
  FAT12 até 32 MB, FAT16 até 4 GB e FAT32 daí em diante. A tecla `T` escolhe
  outro. A partição FAT32 é do tipo `0Ch`, com 32 setores reservados.
- **`INSTALL`** usa a mesma geometria.
- **Tamanho do cluster:** o que deixa cada FAT com 2048 setores no máximo, até
  o limite de 32 KB por cluster. Um cartão de 8 GB ou menor tem até 262 mil
  clusters.
- **`FORMAT /Q`** (escolha `FBh` do `_FORMAT`) limpa as FATs e a raiz e refaz o
  FSInfo; o setor de boot não muda. As FATs são longas, e gravá-las setor a
  setor é lento: a escolha `FAh` é a mesma, mas quem chama entrega um buffer
  **já cheio de zeros**, que é gravado muitos setores de cada vez. O `FORMAT` e
  o `DELALL` usam a `FAh`.
- As escolhas `FCh` a `FFh`, que trocam o setor de boot, são recusadas com
  `.IFORM`: apagariam os campos novos do BPB. O `FIXDISK` as usa.

## Partida

O código do MBR lê o setor de boot da partição ativa. O de um volume FAT32
(`boot/boot32.c`) começa em `5Ah`, depois do BPB maior, e cabe em um setor. Ele
segue a cadeia da raiz, acha o `IO.SYS` e o lê; o `IO.SYS` deve estar em
clusters seguidos e ter 15872 bytes no máximo. O `IO.SYS` procura o
`MSXDOS.SYS` com clusters e setores de 32 bits, em qualquer lugar do volume.

A cópia do setor de boot fica no setor 6, e a do FSInfo, no 7.

## CHKDSK

O código está em `tools/lib/chkdsk32.c`. Um bit por cluster não cabe na memória
em todo volume, e por isso o `CHKDSK` confere o volume em janelas de cerca de
120 mil clusters. Em cada janela ele percorre os diretórios, para saber que
clusters estão em uso, e depois lê a parte da FAT que é da janela, para achar
os perdidos e comparar as cópias.

- Um cartão de 8 GB feito pelo `FDISK` tem três janelas. Com muitos arquivos,
  o tempo cresce com o número de janelas.
- Com `/F`, cada correção é gravada na hora, e não no fim, como em FAT12 e
  FAT16.
- Uma cadeia de clusters perdidos que passa de uma janela para outra vira dois
  arquivos `.CHK`.
- O espaço livre do FSInfo é comparado com o contado e corrigido.

## Outros programas

| Programa | Em FAT32 |
|---|---|
| `CONCLUS`, `UNDEL`, `XCOPY`, `XDIR` | Usam clusters de 32 bits. O `XDIR` mostra o espaço livre em K a partir de 4 GB. |
| `@DISKFREE`, `@DISKTOTAL`, `@DISKUSED` | Exatos acima de 4 GB, também em bytes |
| `VSFT` | Recusa: a contagem de clusters não precisa de correção |
| `FIXDISK` | Recusa: é para disquetes e imagens |

## Maior volume

Os setores passam de 24 para 32 bits, e o limite fica sendo o da tabela de
partições: 2 TB. O byte alto fica no descritor de buffer, no lugar da distância
entre as cópias da FAT, que passou a ser lida do descritor de unidade. Os drivers já recebem setores de 32 bits.

## Velocidade

O custo nos volumes FAT12 e FAT16, medido no fMSX com um cartão SD, antes e
depois do FAT32:

| Operação | Diferença |
|---|---|
| Seguir a cadeia de um arquivo grande (FAT16) | +1,5 % |
| Ler 4 MB em blocos de 16 KB | FAT12 +2 %, FAT16 -0,5 % |
| Ler em blocos de 512 bytes | +1,3 % |
| Ler em blocos de 50 bytes | +3 % |
| Abrir um arquivo que não existe | +1,5 % |

Em um cartão de 8 GB feito pelo `FDISK` (262 mil clusters de 32 KB, FAT de 2048
setores), com o sistema instalado, medido no fMSX:

| Operação | Tempo |
|---|---|
| `DIR` da raiz, com 9 arquivos | 1,3 s |
| O primeiro `DIR` ou `FREE` se o FSInfo não diz o espaço livre | mais 32 s |
| `CHKDSK`, com 35 arquivos | 47 s |

Os dois últimos crescem com o tamanho da FAT: em um cartão de 64 GB ela é oito
vezes maior, e em um volume de 2 TB, 256 vezes: o `CHKDSK` levaria horas. Foram
criados e conferidos volumes de até 64 GB; daí até 2 TB, só os cálculos do
`FDISK`. O `FDISK`, o `INSTALL` e o `FORMAT` deixam o FSInfo certo, e por
isso a contagem é rara.

## Compatibilidade

A regra: **um programa que não conhece FAT32 recebe um erro ou um valor
limitado, e nunca um cluster truncado.**

| Função | Em FAT32 |
|---|---|
| `_ALLOC` | Total e livres limitados a `FFFEh`, ou aos valores reduzidos com o `RALLOC` ligado. O setor da FAT é o real. |
| `_DSPACE` | Exato: já devolve 32 bits |
| `_DPARM` | Entradas da raiz, setores por FAT e primeiro setor da raiz são 0. Primeiro setor de dados e maior cluster são `FFFFh` se não couberem. O total de setores (+24, 32 bits) é exato. O tipo (+28) é 2. |
| `_GETCLUS` | Erro `.NDOS`, como hoje. Com o bit 7 do número da unidade ligado, o programa diz que conhece FAT32: +12 e +13 do buffer guardam a palavra alta do cluster na entrada, e a do valor lido na saída; +14 e +15, a palavra alta do setor da FAT. O bit 5 dos indicadores quer dizer FAT32. |
| FIB, bytes 19 e 20 | O primeiro cluster, se couber, ou `FFFFh`. O kernel usa os bytes 56 a 59. |
| `_RDABS`, `_WRABS` | Só os primeiros 65536 setores, como em FAT16. `_RDDRV` e `_WRDRV` alcançam todos. |
