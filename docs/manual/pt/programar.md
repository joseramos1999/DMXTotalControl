# Programar

![A página Programar](../img/programar.png)

**Programar** (F3) é o programador: você seleciona fixtures, dá a eles dimmer, cor, posição, gobos ou qualquer outro canal, aplica FX e paletas, e grava tudo como cena, cuelist ou cue.

O que você define no programador **sai na hora e manda sobre tudo** (cenas, grupos e playbacks) até você limpá-lo. O subtítulo da página lembra você disso: “N canais no programador — eles se sobrepõem aos playbacks até você limpá-los”.

A página tem, de cima para baixo: o cabeçalho com seus botões, a [linha de comando](programar.md#linha-de-comando), o painel de **fixtures** à esquerda e, à direita, o painel **Rápido** e o painel de **Features / Faders / Paletas / FX**.

## O cabeçalho

- **“Beam on”**: dimmer no máximo e shutter aberto na seleção.
- **“Beam off”**: dimmer em zero na seleção.
- **“Centralizar”**: pan e tilt no centro.
- **“Cego”**: veja [Cego](programar.md#cego).
- **“Tempo”**: o que levam para chegar as paletas, as amostras de cor, os botões de porcentagem, **“Beam on”**, **“Centralizar”**, **“Follow”** e os de redefinir, em vez de saltar. Vale para o dimmer, a cor, pan e tilt, o zoom, a íris e o foco; os gobos, as rodas e o shutter mudam no começo (ao redefinir, no fim), e o que você move à mão vai sempre na hora. Fica definido até você mudar (com 0, na hora) e começa em 0 ao abrir um show.
- **“Redefinir tudo”**: libera todas as edições ao vivo (valores e FX). As cenas voltam a aparecer.
- **“Redefinir seleção”**: libera só as dos fixtures selecionados.
- **“Estacionar”**: estaciona na saída os valores do programador dos fixtures selecionados (veja [Estacionar](programar.md#estacionar)).
- **“Snapshot”**, **“Atualizar…”** e **“Gravar…”**: veja [Gravar](programar.md#gravar).

Em uma janela estreita alguns botões mostram só o ícone; ao passar o mouse aparece o nome deles.

## Selecionar fixtures

O painel **“Fixtures (N sel.)”** mostra um cartão por fixture com o nome, o número (para a linha de comando), o endereço (universo.endereço) e o ícone do que ele é, na cor do seu tipo, como no plano (passe o mouse sobre ele para ler o tipo). Um cartão selecionado mostra no canto superior esquerdo o seu número de ordem.

- **Clique** em um cartão: seleciona só esse.
- **Ctrl+clique**: adiciona-o à seleção ou o tira dela; **Alt+clique**: tira-o. **Shift+clique**: seleciona todos os cartões desde o último que você clicou até esse (nesse sentido, que é a ordem da seleção); **Ctrl+Shift+clique** os adiciona.
- **“+ Adicionar”** e **“− Remover”**, no começo da fileira de botões (para telas sensíveis ao toque; com os cartões à vista, só **+** e **−**): com “Adicionar” ligado, um clique adiciona o fixture ou o tira, como Ctrl+clique, e o que você desenha no plano é adicionado; com “Remover”, o que você clica ou desenha sai da seleção, como com Alt. Em um grupo ou em uma seleção de um grupo, “Adicionar” faz o mesmo que Ctrl+clique e “Remover” tira os fixtures dele da seleção (sem terminar o isolamento). O plano lembra isso com um aviso (“Adicionando” ou “Removendo”) ao lado dos seus botões de zoom. Outro clique no botão, ou no aviso, o desliga; não é salvo com o show.
- **“Todos”** e **“Nenhum”**, no cabeçalho do painel.
- **“Inverter”**: seleciona os que não estavam selecionados.
- **½**, **⅓**, **¼**: deixa um a cada dois, três ou quatro.
- **◀ ▶**: desloca a seleção para a esquerda ou a direita.
- **“Seleção ▾”**: **“Ordem”** muda a ordem dos selecionados, sem mudar quais são: “Inverter a ordem”, “Da esquerda para a direita”, “Da direita para a esquerda”, “Do fundo para a frente”, “Da frente para o fundo”, “Das pontas para o centro”, “Do centro para as pontas” e “Por número”. **“Padrões”** deixa uma parte: um a cada dois, três ou quatro, “Ímpares (1.º, 3.º…)”, “Pares (2.º, 4.º…)”, “Primeira metade” ou “Segunda metade”. Sem nada selecionado, os padrões pegam todos os fixtures na ordem em que se lê o plano (com um grupo isolado, os desse grupo). **“Seleção anterior”** e **“Próxima seleção”** percorrem as 20 últimas da sessão. **“Por tipo”** escolhe todos os fixtures de uma classe ou de um modelo (com “Adicionar” ou “Remover” ligado, adiciona ou remove). **“Salvar como grupo…”** faz com eles um grupo novo do Patch, na sua ordem. Enquanto você avança com PREV / NEXT, um aro marca no plano os que está percorrendo.

**A ordem importa**: a ordem em que você seleciona os fixtures é a ordem que seguem os leques, os FX e os Colour FX. No plano 2D e nos cartões cada fixture selecionado mostra seu número de ordem.

**O plano em página inteira**: a página **Plano** é Programar só com os seus fixtures no plano 2D, na largura da janela: a mesma seleção, os mesmos grupos, a mesma linha de comando e a mesma senha. Para dar valores, volte a Programar (F3): o que está selecionado continua selecionado. Ela chegou com uma atualização, por isso está oculta no menu da [barra de abas](index.md#a-barra-de-abas); dali você a abre ou a adiciona à barra. O clique direito na sua aba a abre também em outra janela, onde serve só para olhar.

> **Dica:** você também pode selecionar digitando: `1 THRU 8` e Enter. Veja [a linha de comando](programar.md#linha-de-comando).

### Grupos de fixtures e seleções

Acima dos cartões aparecem os [grupos de fixtures](patch.md#grupos-de-fixtures) do Patch como etiquetas redondas:

- **Clique** em um grupo: seleciona os fixtures dele (com o plano à vista, também o isola: veja [Isolar um grupo no plano](programar.md#isolar-um-grupo-no-plano)). **Ctrl+clique** ou **Shift+clique**: adiciona-os.
- A etiqueta se ilumina quando todos os fixtures dela estão selecionados. Ao passar o mouse aparece o número dela para a linha de comando (“GROUP 2 na linha de comando”).
- As **seleções** de um grupo (partes ordenadas, com seu ícone) selecionam os fixtures delas na sua ordem.
- Com muitos grupos aparecem três linhas de etiquetas, que rolam com a roda do mouse: **“Todos os grupos (N)”** as abre (até a metade do painel) e **“Menos”** as recolhe. Assim os cartões dos fixtures continuam à vista.

### Plano 2D

O botão da grade no cabeçalho do painel (“Plano 2D”) troca os cartões pelo plano do palco:

- **Clique** em um fixture o seleciona; **Ctrl+clique** ou **Shift+clique** o adiciona ou o tira; **Alt+clique** o tira. Um clique que não acerta nenhum fixture pega o mais próximo se ele estiver a menos de um dedo (22 pixels) do centro dele; mais longe, no vazio, tira a seleção (com Ctrl, Shift, Alt, “Adicionar” ou “Remover”, nada muda).
- **Arraste** sobre o palco vazio para selecionar com a ferramenta escolhida acima do plano. **“Retângulo”** numera os fixtures no sentido em que você o desenha: para a direita, da esquerda para a direita, e para a esquerda, a partir da direita; para baixo, primeiro a fila do fundo, e para cima, primeiro a da frente; arrastado claramente na vertical, por colunas. **“Laço”** contorna os fixtures e os numera como se lê o plano (primeiro a fila do fundo, cada uma da esquerda para a direita). **“Traço”** passa por cima deles (pode começar sobre um fixture) e os numera na ordem em que você os toca. Enquanto você desenha, os que vão entrar ficam marcados; a seleção muda uma só vez, ao soltar. Com **Ctrl** ou **Shift** eles são adicionados à seleção e com **Alt** são tirados.
- Um **clique com o botão direito** em um fixture (ou manter o dedo sobre ele ou bem perto) abre o menu dele: o número, o nome, o endereço e o modelo, e **“Só este”**, **“Tirar da seleção”**, **“Os do seu tipo”** (todos os do seu modelo, numerados como se lê o plano), **“Seu grupo”** e **“Isolar seu grupo”** (com cada grupo que o contém; “Seu grupo” o seleciona inteiro, na sua ordem, e com grupos isolados só os fixtures dele que estão dentro).
- **“Rótulos”**, acima do plano, escolhe o que aparece embaixo de cada fixture: “Nome”, “Número”, “Endereço”, “Número e nome”, “Número e endereço” ou “Sem rótulos”. É lembrado; o plano do Patch tem o seu. Os de fixtures muito próximos ficam ocultos: aproxime o zoom para lê-los.
- A **roda** do mouse faz zoom; arrastar com o **botão direito** ou o do meio move a vista, e um clique duplo com esses botões a centraliza de novo. **“Enquadrar”**, ao lado dos botões de zoom do canto, aproxima a vista da seleção (sem seleção, do grupo isolado ou, se não houver nenhum, do palco inteiro); pressionado de novo, volta ao palco inteiro. Em uma tela touch, **dois dedos** aproximam, afastam e movem a vista. Arraste a **borda entre o plano e os controles** para deixar o plano mais largo ou mais estreito (clique duplo: a largura de sempre). Este computador lembra a largura e se você vê os cartões ou o plano.

Em Programar o plano está sempre **ao vivo**: cada fixture mostra sua cor, seu dimmer, seu strobo (pisca) e seu gobo, e cada pixel das barras e matrizes. Os fixtures são posicionados no [plano 2D do Patch](patch.md#plano-2d). Os efeitos especiais protegidos têm o seu escudo e os fixtures estacionados o seu cadeado, como no Patch. **“De frente”**, embaixo à esquerda, mostra-o como o público o vê, com as alturas: serve para selecionar as filas de uma treliça que está acima de outra.

### Isolar um grupo no plano

Com o plano à vista, um clique em um grupo o **isola** e o **seleciona inteiro, na sua ordem**: os outros fixtures ficam esmaecidos e bloqueados no plano (nem um clique, nem o retângulo, o laço ou o traço, nem a legenda os selecionam, e o desenho pode começar em cima de um deles), e ao lado da legenda uma etiqueta diz qual grupo você vê e quantos fixtures ele tem. A etiqueta do grupo isolado tem uma borda grossa e um anel. Selecionar não muda a saída (só com “Destacar” ligado, como sempre).

- **Ctrl+clique** ou **Shift+clique** em outro grupo também o isola e adiciona os fixtures dele à seleção: você vê os dois (“Só “Spots” e “Washes” · 8 fixtures”). Em um grupo isolado, seleciona o grupo inteiro.
- Dentro do isolamento, **“Todos”**, **“Inverter”**, **½ ⅓ ¼**, **◀ ▶** e PREV / NEXT sem nada selecionado só mexem nos fixtures dele. Sem grupos isolados, tudo funciona como sempre. Com grupos isolados, uma **seleção** de um grupo com fixtures de fora isola o próprio grupo e seleciona só esses fixtures; **Ctrl+clique** nela adiciona só os de dentro (se não houver nenhum, um aviso diz isso). Uma seleção com fixtures de outros grupos termina o isolamento.
- Se você selecionar um fixture de fora (com a linha de comando, também com `ALL`, uma paleta, uma cue ou um FX), o isolamento termina sozinho: nunca esconde um fixture selecionado.
- Para terminar: outro clique em um grupo isolado, o **×** da etiqueta ou **Esc**: com grupos isolados, o primeiro Esc os tira e o segundo é “Parar tudo” (o botão “Parar tudo” lá em cima funciona sempre e, enquanto “Parar tudo com fade” faz o fade, Esc para tudo na hora). Também termina ao voltar aos cartões, ao abrir outro show ou se você tirar do grupo um fixture selecionado; um grupo excluído ou esvaziado sai do isolamento. A seleção fica como estava. Não é salvo com o show.
- Nos cartões, um grupo seleciona os fixtures dele como sempre, sem isolar.

## O painel Rápido

### Dimmer

O fader **Dimmer** e os botões **100%**, **75%**, **50%**, **25%** e **0%** dão intensidade à seleção. Num fixture com vários dimmers dão intensidade ao seu dimmer principal e aos que são luz (cada cabeça, lâmpada, pixel ou fundo), não ao flash de um strobo, a um efeito, à fumaça de uma máquina com LEDs nem a um controle de lâmpada.

### Cor

Clique em uma das 16 amostras, ou mova **Matiz** e **Sat**. A cor é misturada nos canais RGB (a parte branca vai para o canal branco se o fixture o tiver) ou CMY de cada fixture. Para as rodas de cores, use os presets delas em [Features](programar.md#features) › Cor.

> **Dica:** para um leque de dimmer, use a linha de comando: `@ 0 THRU 100` vai de 0 % no primeiro a 100 % no último. O leque da posição fica em [Features › Posição](programar.md#posição-grade-xy-e-leque).

## Features

**Features** mostra os canais da seleção por abas: **Dimmer**, **Cor**, **Posição**, **Gobo**, **Feixe**, **Foco** e **Outros**. As abas sem canais na seleção ficam desativadas.

Cada canal é um cartão com o nome, o valor em %, um controle deslizante e os **presets** dele como botões (com a cor ou a imagem do gobo, se o perfil os trouxer). Clique em um preset para aplicá-lo. O cartão fica marcado em laranja quando o canal está no programador; o **×** dele o libera. Com dois fixtures ou mais, o botão **“Leque”** do cartão (as setas) distribui o canal pela seleção, na ordem dela: escolha **“Aberto”**, **“Em V”** ou **“A partir do primeiro”**, como na [posição](programar.md#posição-grade-xy-e-leque), e mova o controle deslizante dele. Cada fixture parte do valor que tinha; com 100 %, entre uma ponta e outra está todo o percurso. O controle deslizante do canal move o centro e o leque se mantém; pressionar o botão de novo o remove. Rodas, gobos e shutter não têm leque; numa íris com pulsos, ele só percorre a parte que abre e fecha.

Os canais são agrupados **por função**, não por nome: “Red”, “R” ou “Vermelho” de fixtures diferentes são o mesmo controle, e o mesmo vale para dimmer, pan/tilt, CMY, roda de cores, gobo, shutter, iris, zoom, foco, prisma… Cada cabeça de uma barra mantém seus canais. Num fixture com vários dimmers, o que acompanha o dimmer dos outros fixtures é o seu dimmer principal.

### Cor: seletor e favoritos

Na aba **Cor**, o quadro da esquerda dá o matiz (de um lado ao outro) e a saturação (de cima para baixo). Arraste a cruz para posicioná-la, ou arraste em outro lugar do quadro para um ajuste fino. Embaixo você escolhe como ela se distribui: **“Uma cor”** para toda a seleção; **“Degradê”**, de uma cor no primeiro a outra no último (pressione “Primeiro” ou “Último” para escolher qual a cruz move), ou **“Arco-íris”**, todos os matizes uma vez, a partir do da cruz. Segue a ordem da seleção e só conta os fixtures que misturam RGB ou CMY, não os de roda de cores.

Embaixo, **“Favoritos”**: o **+** salva a cor atual; um clique em um favorito a aplica; o botão direito o remove. Os favoritos servem para todos os shows.

### Posição: grade XY e leque

A aba **Posição** só move o **pan** e o **tilt** (com seus canais finos, em 16 bits). A rotação contínua de pan ou tilt e a velocidade dela ficam em **Outros**.

- Arraste a **cruz** para posicioná-la, ou arraste em outro lugar da grade para um movimento lento e fino.
- A barra da esquerda é o **tilt** e a de baixo, o **pan**.
- Com vários fixtures, cada um é um ponto na grade.
- **“Centralizar”** leva pan e tilt ao centro.

À direita fica o **Leque**: abre a posição da seleção, na ordem dela, cada fixture a partir de onde estava.

- **“Aberto”**: de uma ponta à outra (o primeiro para um lado, o último para o outro, o do meio parado).
- **“Em V”**: as pontas se abrem e o centro fica parado.
- **“A partir do primeiro”**: o primeiro parado e cada um um pouco mais.
- **Pan** e **Tilt**: quanto cada um se abre (de −100 a 100 %; clique duplo, para 0). Em 100 %, as pontas se movem meia grade.
- **“Sem leque”**: os fixtures voltam para onde estavam.
- O botão **“Leque”** sob a grade faz com que arrastar nela abra o leque em vez de mover: para os lados, o pan; para cima e para baixo, o tilt.

Se depois você mover a cruz, o centro se move e o leque se mantém. Se a posição mudar por outro caminho (uma paleta, outra seleção, “Redefinir tudo”), o leque volta a 0 e recomeça de onde os fixtures estiverem.

### Fixar: algumas cabeças paradas e o resto em movimento

O botão **“Fixar”** sob a grade deixa parados os moving heads selecionados enquanto um movimento (um [FX](programar.md#fx) de pan e tilt, um Move FX…) move os outros. É gravado com a cena:

1. Selecione os moving heads que não devem se mover. Eles precisam de um pan ou de um tilt no programador: a posição em que ficam. Se só um dos dois tiver valor, o outro continua se movendo.
2. Pressione **“Fixar”**. No plano 2D eles aparecem com um cadeado. Pressione de novo para soltá-los.
3. Grave a cena ou atualize-a.

Enquanto essa cena roda, nenhum movimento da mesma prioridade ou menor move esses moving heads; os outros seguem o movimento que você disparar. Também enquanto você programa: você pode disparar um movimento para testá-lo. Um de prioridade maior os move. Só o pan e o tilt são fixados: os FX de dimmer, de cor e os demais continuam neles.

Eles se soltam ao liberar a cena, com o fade dela, e ao disparar outra que lhes dê uma posição. Um movimento gravado com sua própria posição conta como outra posição: disparado depois, é ele que manda. O cadeado é salvo nas cenas estáticas e nas de FX, não nas cues, nos passos, nas super cenas nem nas paletas. **“Atualizar…”** e **“Salvar as edições em uma cena”** acrescentam cadeados, mas não os tiram: para tirar um, abra a cena com **“Editar no programador”**, solte o moving head e pressione **“Salvar o programador nesta cena”**.

### Follow: apontar para um ponto

O botão **“Follow”** sob a grade troca o leque por um plano do palco. Clique ou arraste sobre ele: **todos os moving heads selecionados apontam para esse ponto**, cada um com seu pan e seu tilt, e uma linha vai de cada um até o ponto.

- **“Altura do ponto”**: 0 m é o chão; suba-a para apontar, por exemplo, para o rosto de quem canta (1,6 m).
- Cada cabeça calcula seu pan e seu tilt com seu lugar no plano, sua altura, se está pendurada ou em pé e para onde aponta. Tudo isso é ajustado em [Patch › Plano 2D › “Altura e orientação”](patch.md#altura-e-orientação-follow).
- Ao arrastar, cada cabeça vai pelo caminho curto a partir de onde apontava, sem dar a volta longa.
- Os valores ficam no programador como qualquer pan e tilt: grave-os em uma cena, uma cue ou uma paleta.
- Embaixo é indicado quantos apontam, quais não alcançam (ficam o mais perto que podem), quais não trazem o curso de pan e tilt na definição (são usados 540° e 270°) e os scanners, que não se movem (o espelho deles não segue esta geometria).
- As inversões, os limites e a troca de pan e tilt do [Patch](patch.md#limites) já são levados em conta.

Se você mover a cruz, o leque ou “Centralizar”, ou mudar a seleção, o ponto desaparece.

> **Não testado com equipamentos reais:** cada fabricante orienta seus moving heads do seu jeito. Se um apontar errado, ajuste a orientação dele ou marque “Pan invertido” ou “Tilt invertido” em “Altura e orientação”.

## Faders

**Faders** mostra cada canal da seleção como um fader vertical, com o nome, o grupo e o valor (0–255). O botão da lista abre os **presets** dele (cada um com sua faixa à direita; o que o programador dá a ele agora, marcado) e o **×** o libera.

> **Dica:** depois de clicar em um fader ou um controle deslizante, as setas ↑ ↓ o movem de um em um e PgUp / PgDn de dez em dez. Clique duplo o devolve ao valor de repouso (normalmente, zero; um master, ao máximo).

## Cego

Com **“Cego”** ativo, o programador edita **sem enviar nada para as luzes**: o palco continua mostrando o que está rodando e você prepara o próximo visual. O subtítulo avisa: “Cego: as luzes não mostram o que você programa”. Você pode gravar como sempre. Ao desativá-lo, o que está no programador sai.

Com a visualização **“Plano 2D”**, o plano mostra então o que você programa, com os FX em movimento, e não o que sai: os fixtures em que você não mexeu aparecem apagados. O plano ganha uma borda na cor dos avisos e o subtítulo diz “Cego: o plano mostra o que você programa, as luzes não”.

Para ver o que você programa em um visualizador, ative **“Com “Cego”, enviar o que você programa”** nos [ajustes de uma saída de rede](salidas.md#várias-saídas-e-ajustes-de-rede).

## Efeitos especiais protegidos

O programador nunca envia um [efeito especial protegido](directo.md#efeitos-especiais-protegidos) (um CO2, uma chama…) para a saída, nem com os efeitos armados:

- Em uma seleção que mistura efeitos protegidos com outros fixtures, o programador não dá nada a eles: nem `@ FULL`, nem níveis, cores, faders, “Localizar”, “Beam on” ou “Beam off”, paletas “Tudo”, FX nem macros. Os faders deles não aparecem, então uma cena gravada a partir dessa seleção nunca os contém.
- Em uma seleção **só de efeitos protegidos**, os valores são guardados para que você possa programar uma cena de CO2, mas nunca saem, armados ou não. O subtítulo diz “N canais de efeitos especiais: são gravados, não saem”, e os faders e cartões deles têm um escudo vermelho “não sai”. A cena que você gravar os dispara a partir do SHOW, de um pad ou do celular com os efeitos armados.
- Ao carregar uma cena, um passo ou uma cue com um CO2, os valores dele ficam, e salvá-la de novo não os perde. Os FX dela sobre efeitos protegidos ficam salvos na cena, mas não tocam no programador.
- “Snapshot” os deixa de fora, mesmo disparando; “Destacar” nunca os acende. Os FX e as macros de FX nunca tocam neles, e um aviso diz isso (“1 efeito especial protegido fica fora do FX”). O Follow não aponta uma cabeça de chamas protegida que está selecionada com outros fixtures.

## Destacar e localizar

Na barra da linha de comando:

- **“Destacar”**: a seleção no máximo em branco aberto, por cima de tudo, para ver quais fixtures são. Não é gravado. Pressione de novo para desativar. Nunca acende os efeitos especiais protegidos.
- **“Localizar”**: coloca a seleção no máximo, em branco aberto, centralizada e com o feixe aberto, **no programador** (esses valores são gravados).
- **◀ ▶** (PREV / NEXT): percorre a seleção **um por vez**: só um fixture fica selecionado e aparece em qual você está (“2/8”). **“Todos”** volta à seleção inteira (ALL). Sem nada selecionado percorre todos os fixtures (com grupos isolados no plano, só os deles).

## Paletas

Uma **paleta** guarda um valor de intensidade, posição, cor ou feixe para cada fixture, ou **tudo** de uma vez. As cenas, as cues e os passos gravados com uma paleta a usam **por referência**: se você atualiza a paleta, eles mudam sozinhos (as edições ao vivo também).

Em **Paletas** há cinco colunas: **Intensidade**, **Posição**, **Cor**, **Feixe** e **Tudo**.

### Gravar uma paleta

1. Selecione fixtures e dê o valor a eles (por exemplo, uma cor).
2. Na coluna **Cor**, pressione **“+ Gravar”**.

A paleta é criada com um nome e um número (“Cor 1”, COL 1). A partir desse momento, o que você gravar com ela a segue.

### Paletas de tudo

A coluna **Tudo** grava de uma vez todos os valores que a seleção tem no programador (dimmer, cor, posição, gobos, zoom…), exceto os canais de manutenção (lâmpada, reset). Ela é criada como “Tudo 1”, PAL 1. Os valores que vinham de outra paleta (por exemplo, de POS 1) passam a vir desta: uma paleta não guarda outras paletas.

Ao aplicá-la, ela põe tudo isso. Em outro tipo de fixture, mistura sua cor e o resto vai por atributos, como as outras paletas. Na linha de comando é `PAL 1` (ou PALETA 1), porque `ALL` e `TODO` já selecionam todos os fixtures.

### Paletas que apontam para um ponto

Uma paleta de **Posição** (ou de **Tudo**) que você grava enquanto o [Follow](programar.md#follow-apontar-para-um-ponto) aponta os moving heads guarda também **o ponto**. Um alvo na paleta indica isso.

- Se você mudar o lugar de um moving head no plano, sua altura, sua orientação, seu curso ou se está invertido, ou importar de novo a tabela com outra montagem, a paleta calcula de novo seu pan e seu tilt: as cenas, as cues e os passos que a usam continuam apontando certo.
- Em um moving head que não foi gravado nela, aponta para o mesmo ponto a partir do lugar dele.
- Um aviso diz quantos dos moving heads gravados nela não alcançam o ponto (ficam o mais perto que podem), e o alvo muda de cor.
- Se você corrigir um moving head à mão e atualizar a paleta, ele fica como você o deixou e não segue mais o ponto. Para mover o ponto, aponte de novo com o Follow e escolha **“Atualizar com o programador”**.
- Os scanners e os efeitos especiais protegidos não se movem sozinhos.

### Usar uma paleta

Selecione fixtures e clique na paleta: ela é aplicada à seleção. Uma paleta fica marcada quando está aplicada na seleção (mais forte se estiver em toda ela). Em um fixture que não foi gravado na paleta, ela usa os valores de outro do mesmo tipo (distribuídos se for um leque, veja abaixo) ou os atributos dele: uma cor é misturada em RGB ou CMY, ou vai para a posição mais parecida da roda de cores.

Também: `COL 2`, `POS 1`, `BEAM 3`, `INT 4` ou `PAL 5` (a de tudo) na linha de comando.

### Leque em uma paleta

Se você gravar uma paleta com valores diferentes em cada fixture (um leque de posição, uma rampa de dimmer, um arco-íris), a paleta guarda a ordem em que você os selecionou. Ao aplicá-la em fixtures que não foram gravados, o leque **é distribuído entre eles na ordem da seleção**: o primeiro recebe os valores do primeiro gravado, o último os do último, e os do meio, o que fica entre eles. Pan, tilt, dimmer, cores e zoom passam de forma suave; rodas e gobos recebem o valor do gravado mais próximo. Em outro tipo de fixture, a cor é a mistura no lugar dele e o resto vem do gravado mais próximo.

Cada fixture lembra o seu lugar no leque, mesmo que depois você aplique a paleta com outra seleção. As cenas, as cues e os passos gravados com ela seguem a paleta, e aplicá-la de novo dá os mesmos valores. Para distribuí-la de outra forma, selecione os fixtures na nova ordem e escolha **“Distribuir de novo pela seleção”**. Em um grupo do SHOW ou de um mapeamento, ela é distribuída na ordem do grupo.

Uma paleta gravada em um só fixture de cada tipo, ou com os mesmos valores em todos, funciona como antes.

### O menu de uma paleta

Botão direito em uma paleta:

- **“Aplicar à seleção”**.
- **“Carregar seus fixtures no programador”**.
- **“Distribuir de novo pela seleção”**: dá aos fixtures selecionados um lugar novo no leque da paleta, na ordem da seleção. O que os usa também muda.
- **“Atualizar com o programador”**: adiciona ou muda os valores do programador na paleta. As cenas que a usam também mudam.
- **“Gravar por cima”**: grava a paleta de novo só com o que há agora.
- **“Renomear…”**, **“Alterar o número…”** e **“Excluir”** (as cenas ficam com os valores).

Um ícone de link na paleta indica que há cenas que a usam; o texto ao passar o mouse diz quantas, e em quantos fixtures a mais ela é distribuída.

> **Dica:** as paletas podem ser colocadas no [SHOW](show.md) (ação “Uma paleta”, ou uma página inteira com a seção [Paletas](show.md#paletas)), no [controle remoto](remoto.md) e em um [mapeamento](mapeos.md), sobre os fixtures delas ou sobre um grupo, como edição ao vivo. Alt+clique em uma paleta a leva para o SHOW.

## FX

Um **FX** move um parâmetro da seleção (o dimmer, o vermelho, o zoom, pan e tilt juntos…) em torno do valor dele no programador ou, se não tiver valor, em torno do que as cenas abaixo enviam. Ele roda na hora e é gravado com a cena. Um FX sem valor base fica acima das cenas estáticas da mesma prioridade, mesmo que você as dispare depois, menos nos moving heads [fixados](programar.md#fixar-algumas-cabeças-paradas-e-o-resto-em-movimento). Em um fixture com várias cabeças (uma barra de pixels, um blinder de duas lâmpadas), se o parâmetro não tiver um canal do fixture inteiro, todas as cabeças o fazem ao mesmo tempo, como um só lugar da onda.

Em **FX** há três zonas: os parâmetros e os FX rodando à esquerda, os controles do FX no centro e as macros à direita.

### Aplicar um FX

1. Selecione fixtures.
2. Em **Parâmetro**, escolha o que mover. Por padrão é escolhido o último parâmetro que você tocou. Os que já têm um FX na seleção têm a marca “FX”. **Pan / tilt** e **Pan** ou **Tilt** movem os mesmos canais: ao iniciar um, esses fixtures saem do outro.
3. Pressione **“Iniciar FX”**, ou clique em uma **macro**.
4. Ajuste os controles: o FX muda ao vivo.

Os fixtures sem dimmer (só RGB, RGBW…) também têm **Dimmer**, marcado “virtual”: o FX atenua a cor deles como um dimmer faria, com todas as cabeças ao mesmo tempo. As macros de intensidade (sequência, pulso, strobo…) também funcionam neles. O CMY, as rodas de cor e os canais com a opção **Dimmer** desligada no Patch não mudam. É só para os FX: o fader **Dimmer** do painel Rápido e `@` continuam sem dimmer nesses fixtures.

Se um fixture tem vários dimmers próprios (um strobo com o seu flash e uma aura de cor, um wash com um dimmer de fundo, uma máquina de fumaça com LEDs), **Dimmer** é o seu dimmer principal, não o do flash, do fundo ou da fumaça: ele é reconhecido pelo nome (“Master dimmer”, “Dimmer”, “Aura dimmer”…), mesmo que não seja o primeiro canal. Os outros costumam aparecer em **Parâmetro** com o nome do seu canal, cada um com o seu próprio FX. As paletas de intensidade e os Colour FX que atuam sobre “Dimmer (valor)” também usam o principal.

### Os controles do FX

- **A figura ou a forma** (o desenho da esquerda, com o nome): clique nele para escolher outra. Para pan/tilt há **12 figuras** (círculo, oito, quadrado, triângulo, diamante, linha de pan, linha de tilt, diagonal, trevo, lissajous, ballyhoo e cruz). Para o resto, a forma é escolhida em três partes: **“Forma”** (seno, arco, triângulo, serra subindo, quadrada, pulso, quadrada inversa ou serra descendo), **“Lado”** da linha pontilhada, que é o valor base (“Acima”, “Abaixo” ou “Dos dois lados”), e **“Sentido”** (“Do primeiro ao último” fixture ou “Do último ao primeiro”). As combinações que não existem ficam desativadas, e um clique a aplica na hora, sem fechar. Se os fixtures selecionados não têm todos a mesma forma, o nome diz “vários” e nenhuma aparece marcada: um clique em qualquer uma, também na que aparece, a aplica a todos. Por dentro continuam sendo os **22 modos** de sempre (o número aparece embaixo), então os shows e as macros tocam igual. O pulso serve para perseguições, com passo; a serra “Dos dois lados” cruza a base.
- **Amplitude** (de 0 a 250 %). Em pan/tilt, **“Amplitude pan”** e **“Amplitude tilt”** separadamente.
- **Velocidade**, em BPM (clique duplo no número: digite o valor). **½** e **×2** a dividem ou a dobram. **“BPM do show”** faz com que ela siga o tempo e a batida do show (um fader ou dial de BPM do SHOW, ou um mapeamento de BPM ou Tap): os FX em “BPM do show”, disparados a qualquer momento, vão na mesma batida que os chases e as cenas em modo BPM, e cada toque do Tap os coloca de novo nela. Gravado em uma cena FX, ele segue em vez disso o ritmo que você marcar tocando o botão da cena, se ela tiver um ([Ao vivo](directo.md#ritmo-de-uma-cena-com-passos)), e o painel avisa. **“Multiplicador”**: de ×⅛ a ×8, com ×⅙, ×⅓ e ×⅔; um valor que não está na lista (de um Move FX convertido) aparece como é.
- Só pan/tilt: **“Inverter pan”**, **“Inverter tilt”**, **“Ao contrário”** e **“Girar”** (0–359°).
- Só em um FX de dimmer com fixtures sem dimmer: **“Dimmer virtual”**, o nível a partir do qual a cor deles é atenuada (0–100 %). Com **“Auto”** é o dos dimmers do mesmo FX ou, se não houver, o máximo. Ao mover o nível, ele fica fixo; o botão ao lado volta para “Auto”. A cor de baixo (a do programador, a da cena ou o que as cenas abaixo enviam) é a base, e um FX de cor no mesmo fixture se soma a ela.

### Timing do FX

Como o FX é distribuído entre os fixtures:

- **Botões de timing** (acima dos campos): um clique preenche os campos abaixo. **“Ao mesmo tempo”**, **“Onda”**, **“Pares / ímpares”**, **“De 3 em 3”**, **“Sequência”**, **“Aleatório”**, **“De fora para dentro”** (se a forma ia do último fixture ao primeiro, passa a ir do primeiro ao último), **“De dentro para fora”** (também usa a forma do último fixture ao primeiro), **“Ao contrário”** (inverte a ordem; com “De fora para dentro”, troca dentro e fora) e **“Corte / Suave”** (troca a quadrada pelo seno e o pulso pelo arco, e vice-versa). Acende o que o FX já é. Não mexem na velocidade, na amplitude, na fase, na espera nem no que cada fixture tem de próprio (sua forma, sua defasagem e seu atraso), e não mudam nada até você clicar. Os que mudam a forma ficam desativados se nem todos os fixtures do FX estão selecionados, se não têm todos a mesma forma ou se o FX está vinculado a outros, e também se a forma não tem essa outra versão: uma serra não tem a do último fixture ao primeiro, e “Corte / Suave” só troca o seno, a quadrada, o arco e o pulso. “Ao contrário” também fica desativado com uma ordem aleatória ou “Por número”, e se os fixtures selecionados estão em FX com outro agrupamento ou outra ordem. Ao passar o mouse sobre um botão desativado, ele diz por quê. Em pan/tilt não aparecem nem eles nem “Ao contrário” (a figura tem o seu). Também estão no editor de uma cena FX, em Cenas.
- **“No plano”**: a forma percorre o plano 2D conforme onde cada fixture está pendurado, não pela ordem em que você os selecionou: **“De um lado a outro”**, **“A partir do centro”**, **“Ao redor”** (como um farol) ou **“Espiral”**. Enquanto há um padrão, “Onda por X”, “Passo por X”, “Agrupar” e “Espera” ficam desligados, e “Ordem” só tem “Seleção” e “Invertido”, que o vira ao contrário. Com “Não”, ou com um botão de timing que não seja “Ao contrário” nem “Corte / Suave”, o padrão sai.
  - **“Repetições”** (em “Ao redor” e “Espiral”, **“Braços”**) é quantas formas percorrem o plano ao mesmo tempo, de 1 a 8. **“Largura”** é quanto do plano a forma ocupa; o resto espera na base. Com **“Ida e volta”** (em “De um lado a outro” e “A partir do centro”) ela volta por onde veio. **“Direção”** (em “De um lado a outro”): 0° vai da esquerda para a direita e 90°, do fundo para o público. Com **“De frente”** o padrão vai conforme a altura em que cada fixture está pendurado e não conforme a profundidade: 90° vai de cima para baixo.
  - A prévia embaixo desenha os fixtures no lugar deles no plano. A cruz é o centro do padrão: arraste-a para movê-lo; um duplo clique a devolve ao meio. Em “De um lado a outro” não há centro.
  - A velocidade é a de uma passada ou uma volta inteira, com qualquer número de repetições; com “Ida e volta”, a de ir e voltar. Se você mover um fixture no plano, o FX que está rodando o acompanha. Se os fixtures estão em uma única fileira, “Ao redor” e “Espiral” a percorrem de um lado a outro. Uma barra com várias cabeças conta como um único ponto.
- **“Onda por X”**: a forma se espalha por X fixtures (ou conjuntos), cada um um pouco depois.
- **“Passo por X”**: um fixture (ou conjunto) depois do outro, de X em X.
- **“Agrupar”**: “Não”, “A cada X”, “Blocos de X”, “Dividir em X” (X partes, que diferem no máximo em um fixture), “De fora para dentro” ou “Por grupo” (de fixtures).
  - **“De fora para dentro”** junta o primeiro e o último fixture, depois o segundo e o penúltimo, e assim até o centro: a onda ou o passo vão de fora para dentro. X é quantos fixtures cada conjunto tem, metade de cada ponta (com 2, o primeiro com o último). Não inverte nada; para um espelho, consulte [“O espelho”](programar.md#o-espelho). É salvo como o antigo “Espelho”, então os shows de antes soam igual.
  - **“Por grupo”** usa os grupos do Patch que dividem os fixtures do FX sem se sobrepor. Um grupo que tem todos não conta (por exemplo, um com todos os beams ao lado dos grupos de cada fileira). Se puderem ser divididos de várias formas, ganha a que dá mais grupos, depois a que deixa menos fixtures soltos, depois a de grupos menores e, por último, a ordem dos grupos no Patch. Um fixture que não está em nenhum desses grupos forma um conjunto sozinho. “Por fixture” mostra o grupo de cada um.
- **“Ordem”**: “Seleção”, “Invertido”, “Aleatório” (com um botão para outra ordem aleatória), “Por número” (pelos números de fixture do Patch) ou “Aleatório separado”: ao acaso, mas com “Passo por X” não acende ao mesmo tempo dois fixtures que estejam perto no plano 2D, nem um logo depois do outro, enquanto houver espaço. Com “Onda por X” eles se sobrepõem e pode haver vizinhos acesos ao mesmo tempo; com “Por grupo” só a ordem dos grupos é aleatória. “Agrupar” diz quantos se acendem ao mesmo tempo (“Blocos de X”: X; “Dividir em X”: um a cada X). Se nenhum estiver no plano, conta como se estivessem em fila, na ordem da seleção.
- **“Espera”**: tempo na base depois de cada passada. Em “BPM do show”, a passada com a espera dura o número inteiro de batidas mais próximo (pelo menos a passada sem espera), então cada passada começa em uma batida. Fora da batida do show (velocidade própria ou ritmo marcado), uma mudança de velocidade, BPM ou multiplicador continua de onde está na passada; na batida do show, um multiplicador novo o coloca de novo na batida.
- **“Fase”**.

Para uma defasagem ou um atraso próprio de cada fixture, veja [“Por fixture”](programar.md#defasagem-e-atraso-por-fixture).

Embaixo, uma prévia animada desenha cada fixture enquanto ele se move: com o FX rodando, onde ele realmente está, com a velocidade de movimento do SHOW e os atrasos dele.

### FX rodando, vincular e parar

- **“FX rodando (N)”** lista os FX do programador. Um clique seleciona os fixtures e o parâmetro de um FX; o **×** para o FX inteiro, com os FX vinculados a ele, e não muda a seleção.
- **“Vincular”**: os FX vinculados compartilham a velocidade e o timing, andam no mesmo relógio e param juntos. Um FX que você vincula depois vai para onde estão os que já estavam vinculados. “Vincular” o junta ao grupo de vínculo de outro FX da seleção ou, se não houver, ao último que você vinculou; uma macro com vários FX vinculados forma um grupo próprio, separado dos seus. Com vários grupos, “FX rodando” mostra o número de cada um. A velocidade de movimento do SHOW vai para o grupo inteiro de um FX de pan/tilt.
- **“Parar”** tira os fixtures selecionados do FX (com todos, o FX inteiro) e também dos FX vinculados a ele; um FX vinculado em outros fixtures continua (o **×** de “FX rodando” para tudo); **“Parar todos os FX”** para todos.
- Um FX novo começa no relógio do que já está tocando. Em fixtures que saem de um FX rodando do mesmo parâmetro (uma macro sobre parte dele), ele continua de onde esse FX estava. Em outros fixtures, se outro FX do parâmetro anda na mesma velocidade e com o mesmo multiplicador, ele vai para onde esse está: assim “Inverter pan” num segundo grupo dá um espelho em fase. Um FX com atrasos começa do 0.

“Redefinir tudo” também tira os FX do programador. “Parar tudo” da barra superior não os tira: eles são edições ao vivo.

### FX próprios de cada fixture

Um FX continua sendo **um só** mesmo que você mude parte dos fixtures dele. Se você selecionar só alguns dos fixtures de um FX e mudar a **forma, o tamanho, o sentido (“Ao contrário”), as inversões, o giro ou a fase**, a mudança é **própria desses fixtures**, sobre o mesmo relógio: eles continuam sincronizados com os outros. A **velocidade e o timing** são sempre do FX inteiro.

- O painel avisa: “Este FX também está em outros fixtures…”.
- Com todos os fixtures dele selecionados, a mudança é do FX inteiro.
- Se os fixtures selecionados não fazem todos o mesmo, **“Inverter pan”**, **“Inverter tilt”** e **“Ao contrário”** aparecem pela metade (com meia barra de cor embaixo) e um clique os ativa em todos; a figura ou a forma, a amplitude, o giro e a fase dizem “vários”.
- Se você selecionar fixtures que não estavam em nenhum FX do parâmetro, eles se juntam ao FX (ao primeiro, se houver vários), cada um no seu lugar pelo número de fixture. Se a seleção abrange vários FX do mesmo parâmetro (por exemplo, um por fileira), o painel avisa (“A seleção abrange N FX”) e uma mudança vai para cada um: cada FX mantém sua onda e seu espelho. **“Unir em um FX”** junta todos em um, no relógio do primeiro: cada fixture mantém sua forma, mas não seu lugar na onda do FX dele.
- Em “FX rodando” aparece quantos têm algo próprio (“N próprios”).
- **“Como o resto”** tira o que é próprio dos selecionados: eles voltam a fazer o mesmo que o FX.

### Defasagem e atraso por fixture

Embaixo dos controles de um FX rodando, **“Por fixture”** (abra com a sua seta) lista os fixtures dele na ordem do FX: número, nome, o lugar dele na onda ou no passo (com “Agrupar: Por grupo”, também o grupo do seu conjunto), e dois campos que você muda à mão. Os selecionados aparecem destacados. Uma mudança soa na hora, sobre o mesmo relógio.

- **“Defasagem”** (0–1440°): quanto ele vai atrás dos outros na onda. 360° é um ciclo inteiro e, num FX com passo, um lugar. Soma-se à onda e à fase.
- **“Atraso”** (até 60 s): quanto mais tarde ele faz o FX. Quando o FX começa (ao lançar a cena ou a cue dele, ou um FX novo no programador), ele espera esse tempo na base, então os fixtures arrancam um depois do outro. Depois ele continua esse tempo atrás. Fica em segundos mesmo que o FX siga o BPM do show; para seguir o tempo, use a defasagem.
- **“Distribuir a defasagem…”** e **“Distribuir o atraso…”** pedem o valor do último e distribuem a partir de 0 entre os selecionados, na ordem do FX.
- **“Sem defasagem nem atraso”** os tira dos selecionados.
- **“Reordenar por número”** coloca os fixtures do FX na ordem dos seus números do Patch, por exemplo se um ficou no fim de uma fileira. Os lugares deles na onda e os seus pares do espelho a seguem.

Mudar a fase ou o timing os mantém, e “Como o resto” não mexe neles. Não é o mesmo que a fase própria de alguns fixtures: essa fase substitui a do FX; a defasagem se soma a ela. Se você puser um atraso maior que o tempo que o FX está rodando, esse fixture espera na base até chegar a ele. A defasagem e o atraso são gravados com a cena ou a cue.

### O espelho

Se os fixtures com o pan invertido próprio (ou que vão ao contrário, ou com o tilt invertido próprio) estiverem **todos em uma metade** do FX, cada um segue a onda do seu par do outro lado, então a onda também sai em espelho. O painel indica isso com “Espelho: …”.

Exemplo com 6 beams em círculo com onda:

1. Selecione os 6, escolha **Pan / tilt**, pressione **“Iniciar FX”**, figura **Círculo** e **“Onda por X”** em “Todos”.
2. Selecione só os 3 últimos e ative **“Inverter pan”**.

Os 3 últimos se movem em espelho dos 3 primeiros e seguem a onda do 3.º, do 2.º e do 1.º: um espelho sincronizado, com qualquer figura. **“Ao contrário”** só dá um espelho nas figuras simétricas em pan (círculo, quadrado, triângulo, diamante, trevo e linha de pan); em um oito, uma diagonal, um lissajous, uma linha de tilt, um ballyhoo ou uma cruz, cada fixture ao contrário sobe quando o seu par desce, e o painel não diz “Espelho”. Se você inverter fixtures alternados (2, 4 e 6) não é um espelho: cada um mantém seu lugar na onda.

A inversão de pan ou de tilt do Patch (em [“Limites”](patch.md#limites)) é uma correção física, para moving heads pendurados ao contrário ou girados: faz com que se movam como os outros, então não conta para o espelho do FX. O espelho se faz no FX.

Um FX tem um só espelho, entre as suas duas metades. Para um espelho dentro de cada fileira, com uma onda em cada fileira, faça um FX por fileira e vincule-os (**“Vincular”**): cada um com sua onda e sua metade invertida, todos no mesmo relógio.

### Macros de FX

À direita, as **macros de FX** de fábrica por categorias: **Posição** (círculo, círculo em onda, oito, ballyhoo, varredura de pan, can-can, pan em espelho, quadrado, triângulo, trevo, diamante, oito vertical, onda de tilt, serra de tilt, círculo em espelho, cruzados, leque que respira, zigue-zague, tilt com luz), **Intensidade** (onda de dimmer, sequência, aleatório, pulso, respiração, strobo, de fora para dentro, pares / ímpares, onda em corte, onda em serra, de dentro para fora, sequência do centro, de três em três, strobo aleatório, aleatório separado, sequência subtraindo, onda subtraindo), **Cor** (arco-íris, vermelho / azul, fogo, ciano / magenta, cores em corte, flash branco) e **Feixe** (zoom, iris, foco, onda de zoom, sequência de iris). Um clique aplica a macro à seleção. “Pan em espelho” inverte o pan da segunda metade da seleção: um espelho com qualquer número de cabeças; “Círculo em espelho” faz a segunda metade girar ao contrário, “Cruzados” inverte o pan de uma cabeça a cada duas e “Leque que respira” abre e fecha as cabeças a partir do centro. “Tilt com luz” sobe a luz de cada cabeça com o seu tilt: acesa em um extremo, apagada no outro (só nos fixtures que se movem). As de intensidade de “Pares / ímpares” em diante, “Cores em corte”, “Flash branco” e “Sequência de iris” chegam com “BPM do show” ativado: vão no tempo do show, e o multiplicador diz quantas voltas elas dão a cada batida; as de movimento têm a sua própria velocidade. “Sequência subtraindo” e “Onda subtraindo” baixam a luz que cada fixture já tem: suba antes o dimmer dele, ou elas não aparecem (um dimmer a 0 no programador, como o que outra macro deixa, vai ao máximo). “Flash branco” deixa branco um fixture após o outro sobre a cor que ele tem. Com PAR RGB e cabeças CMY juntos, “Arco-íris”, “Cores em corte” e “Flash branco” fazem uma só onda ou sequência por toda a seleção. As de cor, menos “Flash branco”, apagam o que não movem: o branco, o âmbar e o UV (e o amarelo em ciano / magenta), para que um branco abaixo não as deixe pastel; “Arco-íris”, “Cores em corte” e “Flash branco” movem também o ciano, o magenta e o amarelo das cabeças CMY, nunca o ciano de um fixture com vermelho, verde e azul. Uma macro tira os FX do que ela põe num valor sem mover (o azul de “Cores em corte” ao aplicar “Fogo”), e uma de posição troca todo o movimento.

No alto, **“Buscar…”** filtra pelo nome, sem olhar maiúsculas nem acentos (“circ” encontra “Círculo”, “Círculo em onda” e “Círculo em espelho”); **Esc** esvazia a busca e devolve o teclado à linha de comando. Embaixo, os botões escolhem quais macros aparecem: **“Todas”**, **“Favoritas”**, **“Posição”**, **“Intensidade”**, **“Cor”**, **“Feixe”**, **“Qualquer parâmetro”**, **“No plano”**, **“Minhas”** e **“Este show”**. Em uma janela estreita, eles viram um só botão com a categoria, que abre a lista. Se nada corresponde, o painel avisa, e **“Buscar em todas”** busca o mesmo em “Todas”.

- **Clique** em uma macro: ela vai para a seleção, como explicado acima. **Shift+clique**: ela é adicionada **por cima**: nenhum FX da seleção sai (nem por um valor nem pelo movimento); só é substituído, nos mesmos fixtures, um FX do mesmo parâmetro, e um de “Pan / tilt” por um de pan ou de tilt, ou o contrário (usam os mesmos canais).
- Com o mouse sobre uma macro, o desenho dela vira 8 pontos que fazem o que ela faria: acendem como uma de intensidade, tomam as cores de uma de cor ou se movem como uma de posição. Só enquanto o mouse está em cima, e sem mandar nada aos fixtures. Uma macro com um padrão “No plano” desenha, em vez dos 8 pontos, os fixtures selecionados no lugar deles.
- **“Qualquer parâmetro”**: seno, arco, serra subindo, serra descendo, triângulo e pulso, no parâmetro escolhido à esquerda (o dimmer, o vermelho, o zoom…). No pan ou no tilt sozinhos elas vêm com um tamanho menor. Com **Pan / tilt** elas ficam apagadas: escolha outro parâmetro; com o mouse em cima, elas dizem por quê.
- **“No plano”**: onze macros que percorrem o plano 2D conforme onde cada fixture está pendurado: espiral, explosão, implosão, anéis, ida e volta, varredura, de trás para a frente, diagonal, farol, hélice e arco-íris em espiral. Aqui os blocos são maiores e se movem sozinhos, sem o mouse: cada um desenha os fixtures selecionados no lugar deles (visto de cima, com o público embaixo) e mostra o que faria, sem mandar nada a eles. Sem seleção, desenha um palco de exemplo; com mais de 100 fixtures, só uma parte. Elas vão no parâmetro escolhido à esquerda e no tempo do show. O dimmer vai de apagado a cheio; outro parâmetro parte do valor que tem no programador (se não tem, o desenho usa o valor padrão do canal) e, se na maioria dos fixtures ele passa da metade, o efeito desce em vez de subir. No pan ou no tilt sozinhos elas vêm com um tamanho menor, e com **Pan / tilt** ficam apagadas. “Arco-íris em espiral” vai sempre na cor. Depois você pode mudar o padrão, a largura ou o centro em “No plano” do FX.
- **“Este show”**: as cenas FX do show aberto, como macros: um clique as coloca na seleção. Elas não são alteradas daqui; **“Duplicar em Minhas”** faz uma cópia sua.
- **“Favoritas”**: as marcadas com **★** no menu delas, na ordem em que você as marcou. São deste computador e valem para todos os shows.

Botão direito em uma macro, no **⋯** dela, ou mantê-la pressionada (com o dedo ou com o mouse) abre o menu dela: **“Favorita”** (não nas de “Este show”); **“Mudar a forma”**, que coloca a forma da macro (a figura com seu giro e suas inversões de pan e tilt, ou o modo) nos FX do parâmetro dela na seleção e conserva o resto (a velocidade, o tamanho, o timing, a fase e, de cada fixture, seu tamanho, sua inversão, sua defasagem e seu atraso; um dimmer em 0 vai ao máximo quando o FX passa a só baixar a luz, e um no máximo volta ao valor da macro quando passa a só subi-la; sem um FX nesse parâmetro fica desativada e diz por quê); e **“Duplicar em Minhas”**, uma cópia sua (“… (cópia)”). Nas suas, também: **“Atualizar com o programador…”** (pergunta antes: a macro pega os FX do programador e conserva o nome e o lugar dela nas favoritas), **“Renomear”**, **“Exportar…”** (só essa) e **“Excluir”**.

O **⋯** do alto: **“Exportar minhas macros…”** salva todas as suas em um arquivo `.dtcfxlib`, para outro computador ou para compartilhá-las, e **“Importar macros…”** as adiciona a “Minhas”. Um arquivo que não é uma biblioteca de macros de FX não muda nada, e um aviso diz isso. “Minhas” guarda até 1000 macros: uma importação que passaria disso também não muda nada, e com 1000 nenhuma outra é salva nem duplicada. Se uma macro do arquivo é outra versão de uma sua, ele pergunta: **“Substituir”**, **“Manter as duas”** (a do arquivo entra com “(2)”), **“Ignorar”** ou **“Cancelar”** (nada entra); **“O mesmo para as demais”** responde por todas. No final, diz quantas adicionou, substituiu e ignorou.

**“Salvar como macro…”** salva os FX do programador como uma macro sua, em **“Minhas”**, para todos os shows. Dois FX do mesmo parâmetro (um círculo em alguns fixtures e um oito em outros) entram como um só, cada fixture com o seu; se não iam na mesma velocidade ou com o mesmo timing, a macro fica com os do primeiro e avisa.

Uma macro sua guarda o que cada fixture do FX fazia, pelo lugar dele no FX (a ordem em que você os selecionou):

- os valores base dele: um leque de posições, cores diferentes;
- o que ele fazia do seu próprio jeito: a forma, o tamanho, o sentido, as inversões (um espelho);
- a defasagem e o atraso dele.

Ao aplicá-la, o primeiro fixture selecionado recebe o do primeiro, o segundo o do segundo, e assim por diante. Com mais ou menos fixtures, o primeiro e o último recebem o do primeiro e do último, e os do meio se distribuem: os leques, os atrasos e as metades se esticam, e o espelho se mantém. O que se repete a cada 2 ou 3 fixtures (um sim e outro não ao contrário, duas cores alternadas) se repete igual com qualquer número de fixtures. As rodas de cor e de gobos, o prisma e o shutter não se distribuem: cada fixture pega o valor do lugar mais próximo. Se todos tinham os mesmos valores e nada do seu próprio jeito, a macro serve para qualquer seleção, como as de fábrica. As macros salvas fixture por fixture levam a marca **1·2·3**; passe o mouse por cima para ver quantos fixtures elas tinham.

**“Macro de FX em um grupo…”**, nas propriedades de um botão do [SHOW](show.md#botões) e em um [mapeamento](mapeos.md) que dispara uma cena, coloca uma macro em um grupo de fixtures sem passar pelo programador: escolha o grupo e clique na macro. Ela cria uma cena de FX normal na pasta “Macros de FX”, com o nome da macro e o do grupo, e o botão ou o mapeamento já a dispara. O que você tem no programador não muda. Os fixtures são os que o grupo tem nesse momento: se você mudar o grupo ou a macro depois, a cena continua igual. O tamanho, a fase e a velocidade dela mudam ao vivo com um fader ou um dial.

## Linha de comando

A linha de comando funciona como a de uma mesa de luz. Ao abrir Programar ela recebe o teclado: digite e pressione **Enter**. Ao lado aparece o que ela fez, ou por que não entendeu.

| Comando | O que faz |
|---|---|
| `1 THRU 8` | Seleciona os fixtures 1 a 8 (também `1 > 8` ou `1 / 8`). `8 THRU 1`, em ordem inversa. |
| `1 + 3 - 2` | Soma e tira. `1,3,5` é o mesmo que `1 + 3 + 5`. Começar com `+ 5` ou `- 5` muda a seleção que já existe. |
| `GROUP 2` | O grupo de fixtures 2 (na ordem do Patch). `GROUP 1 THRU 3`: os grupos 1 a 3. |
| `ALL` | Todos os fixtures, por ordem de número (depois de NEXT / PREV, volta à seleção inteira). |
| `@ 50` | Dimmer em 50 %. `@ 5` é 50 % (um dígito são dezenas). |
| `@ FULL` / `@ OUT` | Dimmer no máximo ou em zero. `@ @` também é no máximo. |
| `@ 0 THRU 100` | Leque de dimmer, de 0 % no primeiro a 100 % no último. |
| `@ + 10` / `@ - 10` | Sobe ou desce o dimmer 10 %. |
| `POS 1`, `COL 2`, `BEAM 3`, `INT 4`, `PAL 5` | Aplica a paleta de posição, cor, feixe, intensidade ou de tudo com esse número. |
| `LOCATE` | Localizar. |
| `HIGHLIGHT` | Destacar (alterna). |
| `NEXT` / `PREV` | Um por vez pela seleção. |
| `REL` | Libera as edições da seleção. |
| `CLEAR` | Esvazia o programador. |
| `@ 50 TIME 3` | Chega em 3 segundos. `TIME 3` define o **“Tempo”** do cabeçalho; `TIME 0` o tira. |
| `5 THRU 8 COPY 1 THRU 4` | Os fixtures do 5 ao 8 recebem os valores e os FX que do 1 ao 4 têm no programador. |
| `UNDO` / `REDO` | Desfaz ou refaz a última alteração do programador. |

É possível encadear: `1 THRU 4 @ FULL COL 2` seleciona, coloca o dimmer no máximo e aplica a paleta de cor 2.

As palavras também funcionam em espanhol: HASTA, GRUPO, TODO, LLENO, TOPE, CERO, INTENSIDAD, POSICION, COLOR, HAZ, PALETA, LIMPIAR, RESALTAR, LOCALIZAR, SIGUIENTE, ANTERIOR, LIBERAR, TIEMPO, DESHACER, REHACER, IR, ATRÁS, GRABAR, ACTUALIZAR, ELIMINAR… e abreviadas: THR, FL, GRP (ou G), CLR, LOC, HI, SIG, ANT, REL.

### Comandos de cuelists

Atuam sobre a **cuelist selecionada**: a do playback selecionado, a que você abriu em Cenas ou a última que você criou.

| Comando | O que faz |
|---|---|
| `GO` | A próxima cue. |
| `BACK` | A cue anterior. |
| `GO CUE 3` | Salta para a cue 3. |
| `CUE 3` | Carrega a cue 3 no programador (o que o palco mostra nela) para alterá-la. |
| `REC` | Grava a próxima cue. `REC CUE 2.5` grava a cue 2.5 (entre a 2 e a 3). |
| `UPD` | Atualiza a cue carregada no programador ou, se não houver nenhuma, a que está rodando. `UPD CUE 4`, a cue 4. |
| `DELETE CUE 4` | Exclui a cue 4 mantendo o visual das seguintes. |
| `PB 3` | Seleciona o playback 3 da página atual (e a cuelist dele). |

Se um comando para no meio (por exemplo, a paleta não existe), o que ele já fez fica feito e na linha fica só a parte que falta corrigir.

### Histórico e teclado na tela

- **↑ ↓** percorrem os últimos comandos.
- **Esc** esvazia a linha (com a linha vazia, Esc é “Parar tudo”; com grupos isolados no plano, o primeiro termina o isolamento; durante o fade de “Parar tudo com fade”, Esc para tudo na hora, mesmo com texto digitado).
- O botão do **teclado** abre um teclado na tela para telas touch, com números, THRU, @, FULL, OUT, GROUP, INT, POS, COL, BEAM, PAL, HIGHLIGHT, REL, CLEAR, NEXT, PREV, ALL, LOCATE, CLR e as teclas de cuelists (CUE, o ponto decimal, REC, UPD, GO, BACK, DELETE, PB). CLR esvazia a linha; CLEAR, o programador. Ele fica aberto enquanto você escolhe fixtures.

## Gravar

### A janela “Gravar”

Pressione **“Gravar…”**:

1. Em **Gravar em**, escolha:
   - **“Nova cena”**: uma cena estática ou, se o programador tiver FX, uma cena FX com seus valores base e seus FX.
   - **“Nova cuelist”**: o programador será a cue 1 de uma nova cuelist. Com **“Colocá-la no primeiro playback livre”** marcada, ela também aparece em Playbacks.
   - **Uma cuelist que já existe**: o programador é gravado como uma cue dela. A cuelist selecionada aparece escolhida por padrão.
2. Digite o **Nome** (e, em uma cue, o número em **Cue**: vazio, o próximo; `2.5` fica entre a 2 e a 3).
3. Para uma cena ou uma cuelist nova: **“Adicionar ao grupo”** (ou “Sem grupo”) e **“Prioridade (0-10)”**.
4. Para uma cue: **“Só esta cue (o que ela muda não passa para as seguintes)”** e **“Todos os valores (cue de bloqueio)”** (também os valores iguais ao que ela herda, para que fique igual façam o que fizerem as cues anteriores). Se o programador tem mais de um tipo de atributo, **“O que gravar”** permite escolher só alguns: **Intensidade**, **Cor**, **Posição**, **Feixe** e **FX** (os FX sem os valores do canal deles, que vão com o atributo). Ao abrir a janela, está tudo marcado. Se você grava ou atualiza só alguns atributos, o programador não é esvaziado e conserva o resto.
5. Pressione **“Gravar”** (ou “Gravar a cue N”).

Uma cue guarda só o que o programador muda em relação ao que as cues anteriores deixam no palco. Se o número de cue já existir, o programa pergunta o que fazer: **“Mesclar”** (o programador entra na cue), **“Substituir”** (a cue guarda só o que está no programador; mantém o nome e os tempos dela) ou **“Inserir depois”** (uma nova cue entre esta e a seguinte).

**“Limpar o programador depois de gravar”** esvazia o programador depois de cada gravação e atualização. A opção fica memorizada.

### Snapshot

O menu **“Snapshot”** tem:

- **“Salvar as edições em uma cena”**: coloca os valores do programador em uma cena estática que já existe. Os FX não entram (uma cena estática não os tem) e um aviso diz isso; para guardá-los, use **“Gravar…”**.
- **“Tudo o que está no palco, em uma nova cena…”**: tudo o que as luzes mostram agora (cenas, edições ao vivo e o mixer, sem o grand master) vira uma nova cena estática, em cada fixture com luz. Se “Destacar” estiver ativo, é preciso desativá-lo antes (“Desativar destaque”). Deixa de fora os efeitos especiais protegidos, mesmo que estejam disparando.
- **“Só as edições, em uma nova cena…”**: também com FX (a nova cena é uma cena FX).

### Editar cenas e cues

- **Uma cena estática ou FX**: na página Ao vivo ou em Cenas, **“Editar no programador”** a carrega no programador. Mude o que quiser e, em [Cenas](escenas.md), pressione **“Salvar o programador nesta cena”**.
- **Uma cue**: ao carregá-la (clique duplo na cue em Cenas, “Carregar”, ou `CUE 3`), aparece uma barra “Editando a cue 3 de “Música 1””. Mude os valores e pressione **“Atualizar ▾”**: **“Atualizar a cue 3 (as seguintes acompanham)”** ou **“Só esta cue (as seguintes mantêm o visual)”**. O **×** para de editar a cue (o programador mantém os valores). **“Só alguns atributos…”** coloca na cue só os que você escolher (a cor, por exemplo), e o resto da cue não muda.

### Atualizar o que está tocando

Com um show em andamento, mude o que quiser em Programar e pressione **“Atualizar…”**, no cabeçalho. Uma janela lista o que está tocando e tem algum dos canais ou FX que você mudou:

- **Cenas** estáticas e FX, com o grupo que as toca.
- **A cue atual** de cada cuelist. Se você marcar uma cue, aparece **“Só estas cues (as seguintes mantêm o visual)”**; sem marcar, a mudança continua nas cues seguintes.
- **As paletas** de onde vêm esses valores. Ao atualizar uma, mudam todas as cenas e cuelists que a usam; a janela diz quantas são.

Aparece marcado o que agora manda nas luzes. O que fica por baixo de outra cena diz “outra aparece por cima” e vem desmarcado, e as paletas também. Cada item recebe só os canais e os FX que já tinha: “Atualizar” nunca acrescenta fixtures nem canais novos. Se você mudou algo que nada do que toca tem, a janela conta isso e ele fica no programador; para guardá-lo, use **“Gravar…”**. Também ficam lá as mudanças em efeitos especiais protegidos (atualizar nunca dispara um) e um FX só de pan ou só de tilt onde toca um de pan/tilt.

As cenas de passos, as super cenas e os Colour FX (também os mapeamentos) não aparecem na lista: mude-os em [Cenas](escenas.md). Com **“Limpar o programador depois de gravar”**, o programador só é esvaziado se tudo o que tinha está salvo no que você atualizou.

## Limpar o programador

- **“Redefinir tudo”** (ou `CLEAR`): libera todo o programador, valores e FX.
- **“Redefinir seleção”** (ou `REL`): só os fixtures selecionados.
- O **×** de um cartão ou de um fader: só esse canal.
- As setas **Desfazer** e **Refazer**, ao lado da linha de comando (também **Ctrl+Z** e **Ctrl+Y**, ou `UNDO` e `REDO`), desfazem e refazem as alterações de valores e de FX, uma a uma, até 100; mover um fader é uma só alteração. Ao passar o mouse elas dizem o que desfazem: “Desfazer: Cor · 6 fixtures”. A seleção fica como está. Começa-se do zero ao carregar uma cena ou uma cue, ao mudar o Patch e ao atualizar ou excluir uma paleta. Se você tinha carregado uma cue e desfaz um **“Redefinir tudo”**, os valores dela voltam, mas para atualizá-la é preciso carregá-la de novo.

O que acontece com a edição ao vivo ao disparar uma cena, e a prioridade dela frente às cenas, é decidido em [Opções](opciones.md#reprodução).

## Estacionar

**“Estacionar”**, no cabeçalho (depois de “Redefinir seleção”), estaciona os valores que o programador tem nos fixtures selecionados: eles passam para a saída com os seus [limites](patch.md#limites) (sem o grand master), acima de tudo, e o programador os solta. Os valores dos outros fixtures continuam no programador, e os FX do programador não são estacionados. Fica desativado se a seleção não tem valores. Se depois você mudar os limites, o que está estacionado não muda. Um efeito especial protegido é estacionado apagado. Para desestacionar, use o menu do fixture no Patch (botão direito): veja [Estacionar canais](patch.md#estacionar-canais).
