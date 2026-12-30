# FAT32

Como o FAT32 funciona no kernel. Ele lê e grava. O `FORMAT` ainda não cria
volumes FAT32, e o `CHKDSK` ainda não os confere. O `mkdsk -part32` cria
imagens de teste, e o `dostool fatcheck` as confere.

Um volume FAT32 é recusado no modo DOS 1, nas unidades dos drivers antigos,
que recebem setores de 23 bits, e dentro de um arquivo montado. O arquivo de
imagem montado, ele sim, pode estar em um volume FAT32.

Fora do escopo: nomes longos (só o nome 8.3 aparece), exFAT, o kernel DOS 1 e
setores que não sejam de 512 bytes.

## Espaço

Bytes livres em cada banco do kernel antes do FAT32. Com a leitura e a
gravação prontas restam 52 no banco 2, 2239 no 4 e 3046 no 6:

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
  pergunta pelo espaço livre; até lá o FSInfo fica com `FFFFFFFFh`. Em 300 MB com um setor por cluster isso leva mais
  de um minuto. Depois de uma gravação por `_WRDRV` ou `_WRABS` a quantidade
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
