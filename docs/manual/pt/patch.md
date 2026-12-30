# Patch

![A página Patch](../img/patch.png)

**Patch** (F5) tem os fixtures da sua montagem: o que são, em qual universo e endereço estão, o número deles, os grupos de fixtures e onde estão no palco.

No cabeçalho você escolhe a vista e tem as ferramentas para adicionar:

- **“Lista”**: todos os fixtures por endereço.
- **“Canais”**: os 512 canais de cada universo, com os fixtures por cima.
- **“Plano 2D”**: o palco visto de cima.
- **“Revisar”**: a [revisão da montagem](patch.md#revisar-a-montagem), com quantos problemas graves (em vermelho) ou avisos (em laranja) há, ou uma marca verde.
- **“Importar”**, **“Matriz de LED”** e **“Adicionar fixtures”**.
- Com fixtures estacionados, **“N estacionados · Desestacionar tudo”**: quantos são e o botão para desestacionar todos (veja [Estacionar canais](patch.md#estacionar-canais)).

## Adicionar fixtures

1. Pressione **“Adicionar fixtures”**.
2. Escolha o **Fabricante** e o **Modelo**. Ou digite em “Buscar fabricante ou modelo…” e busque em toda a biblioteca, sem saber o fabricante: os que já estão no show aparecem primeiro. **“Neste show”**, o primeiro dos fabricantes, mostra só esses.
3. No painel **Patch**:
   - **Nome**: o que você verá em todo o programa (por padrão, o do modelo).
   - **Modo**: o modo DMX, com o número de canais dele.
   - **Quantidade**: quantos iguais.
   - **Universo** e **Endereço**: o endereço é definido sozinho no primeiro livre do universo.
   - **Intervalo**: canais livres entre um fixture e o seguinte.
   - Com mais de um, **“Criar um grupo com eles”** e o nome do **Grupo**.
4. Embaixo aparece quais endereços eles vão usar (“Usa os endereços 1 a 20”). Se não couberem no que resta do universo, eles passam para o seguinte. Se o modo tiver mais *DMX breaks* (um fixture GDTF com duas entradas DMX), um aviso pede para patchear também o modo “(DMX break 2)” dele, no seu próprio endereço.
5. Pressione **“Patchear fixture”** ou **“Patchear N fixtures”**.

A janela fica aberta para continuar adicionando, com o endereço já no próximo livre. Se algo não puder ser patcheado (os endereços estão ocupados, por exemplo), o motivo aparece em vermelho embaixo. Pressione **“Fechar”** ao terminar.

Para dimmers avulsos, escolha **Generic › Generic Dimmer**: em vez de modo, você informa quantos **Canais**.

**“Buscar no GDTF-Share…”**, embaixo, abre o [GDTF-Share](fixtures.md#gdtf-share): baixe o fixture e pressione **“Patchear”** para deixá-lo escolhido aqui.

> **Dica:** se não encontrar seu fixture, busque-o no GDTF-Share, baixe a [Open Fixture Library](fixtures.md#open-fixture-library), importe o GDTF dele ou crie-o na página [Fixtures](fixtures.md).

## A lista

Colunas: caixa de seleção, **#** (número), **NOME**, **ENDEREÇO** (universo . endereço), **CANAIS**, **FIXTURE** (fabricante e modelo), **MODO**, **INVERTER** (pan e tilt) e o botão de identificar. Depois do nome, um **escudo** marca um [efeito especial protegido](patch.md#efeitos-especiais-protegidos) e um **cadeado**, um fixture com canais [estacionados](patch.md#estacionar-canais). Acima, **“Buscar”** deixa na lista só os fixtures que têm tudo o que você digita: parte do nome, o fabricante, o modelo, o modo ou o tipo (“wash”), o número (`12` ou `#12`), o endereço (`101`), o canal de um universo (`2.101`: o fixture que o ocupa) ou um universo inteiro (`2.`). Ao lado, diz quantos há. Enquanto você busca, **“Todos”** seleciona os que aparecem; o que já estava selecionado continua selecionado mesmo que não apareça. **Esc** ou o **×** a esvaziam.

- **“Agrupar por fixture”** os agrupa por modelo, com uma caixa para selecionar todos os de cada modelo. Um clique no cabeçalho de um modelo o recolhe (oculta os fixtures dele) ou o expande.
- **Clique duplo** em um fixture o edita.
- Um fixture **sem a sua definição** (de um show trazido de outro computador, por exemplo) tem um aviso laranja depois do nome, e em **FIXTURE** e **MODO** o modelo e o modo com que foi salvo (o modelo, em laranja); passe o mouse sobre o aviso para ver o que ele faz enquanto isso (veja [Fixtures](fixtures.md#fixtures-sem-a-sua-definição)). Ao agrupar, fica separado dos outros, e o [plano](patch.md#ícones-cores-e-legenda) também o marca. Com vários canais, **“Limites”** não pode ser usado nele.
- No alto, a etiqueta **“Faltam definições”** (laranja) ou **“Fixtures do show”** (cinza; laranja se a sua biblioteca tem outra versão com outros canais) aparece quando o show tem fixtures sem a sua definição, ou tipos que a sua biblioteca não tem ou tem com outros canais; ela abre “Fixtures deste show” (veja [Fixtures](fixtures.md#os-fixtures-viajam-com-o-show)).

## Selecionar

As ferramentas da barra trabalham sobre a seleção:

- **Clique** seleciona; **Ctrl+clique** adiciona ou tira; **Shift+clique** seleciona todos os fixtures desde o último que você clicou até esse (nesse sentido, que é a ordem da seleção), e **Ctrl+Shift+clique** os adiciona. **“Todos”** e **“Nenhum”**. A caixa de seleção de uma linha adiciona ou tira o fixture dela (como Ctrl+clique); com Shift, adiciona todos desde o último que você clicou.
- **“Identificar”**: os fixtures selecionados piscam em branco para que você os encontre no palco. **“Parar de identificar”** interrompe isso (também para ao sair da página). O botão de cada linha identifica só esse fixture. A lista fica onde estava. Os efeitos especiais protegidos nunca são identificados (piscar um CO2 o dispararia), nem os fixtures de vários canais sem a sua definição (não se sabe o que faz cada canal): um aviso diz quantos ficaram de fora. Se todos os selecionados são desses, **“Identificar”** não pode ser usado.
- **Inverter pan** e **inverter tilt** (os ícones de setas): para os fixtures que os têm.
- **“Limites”**, o botão da **chama** (**“Efeito especial”**), **“Editar”**, **“Reendereçar”**, **“Renumerar”**, o botão das **duas folhas** (**“Duplicar…”**, **“Copiar programação de…”** e **“Trocar fixture…”**), **“Criar grupo”** e **“Excluir”**: são explicados a seguir.

**Clique com o botão direito** em uma linha da lista, ou em um fixture do plano 2D sem mover o mouse, para abrir o menu do fixture; se o fixture não estava selecionado, ele é selecionado antes. No topo ele diz sobre o que atua: o fixture (o número, o nome, o endereço e o tipo) ou quantos estão selecionados e quais. Abaixo, com os mesmos ícones da barra: **“Identificar”** (enquanto há fixtures piscando, **“Parar de identificar”**, com quantos são); em **Ajustes**, **“Limites…”**, **“Efeito especial…”** (com o escudo da lista se há efeitos protegidos), **“Editar…”** (com um só fixture; com vários diz “Um de cada vez”), **“Trocar fixture…”** e o interruptor **“Proteger do grand master”**; em **Estacionar**, que à direita diz quantos da seleção estão estacionados, **“Estacionar como está agora”**, **“Estacionar apagado”** e, com algum fixture estacionado na seleção, o interruptor **“Também em blackout”** e **“Desestacionar”**; e em **Todo o show**, com fixtures estacionados, **“Desestacionar tudo”**, que desestaciona todos os do show, não só os selecionados. Um interruptor pela metade, com quantos o têm (3/4), quer dizer que só alguns dos selecionados o têm: ao clicar nele, ele é ativado em todos. Com o mouse parado sobre a maioria das entradas, uma nota ao lado do menu diz o que fazem.

## Endereços e universos

- **Editar um fixture**: selecione um e pressione **“Editar”** (ou clique duplo). Você pode mudar **Nome**, **Modo**, **Universo**, **Endereço** e **Número**, e pressionar **“Aplicar”**. Com outro modo, as cenas, cues, paletas e FX passam para os novos canais; a janela diz antes quantas mudam e o que se perde.
- **Reendereçar vários**: selecione-os e pressione **“Reendereçar”**. Escolha **Universo**, **Endereço inicial** e **Intervalo**: eles recebem endereços consecutivos, na ordem em que você os selecionou (a dos números do plano).
- **Arrastar na vista Canais**: escolha o universo no topo e arraste um fixture para outro endereço. A sombra aparece em verde se couber e em vermelho se os canais não estiverem livres. No topo aparece quantos dos 512 canais estão em uso. Clique duplo em um fixture o edita. O botão direito abre o menu dele. Para levá-lo a outro universo, fique um momento sobre o botão desse universo sem soltá-lo.

Os universos são criados e conectados às interfaces em [Saídas](salidas.md).

## Números de fixture

Cada fixture tem um **número**, que é o que a [linha de comando](programar.md#linha-de-comando) de Programar usa (`1 THRU 8 @ FULL`). Um fixture novo recebe o número seguinte ao último.

- Mude um em **“Editar”** › **Número**.
- Para numerar vários seguidos, selecione-os, pressione **“Renumerar”** e digite o **Primeiro número**: eles são numerados na ordem em que você os selecionou (a dos números do plano).

### Duplicar fixtures e copiar a sua programação

Selecione os fixtures e pressione o botão das **duas folhas** na barra.

**“Duplicar…”** adiciona cópias ao show. Escolha quantas (**“Cópias”**), o **“Universo”** e o **“Endereço inicial”**: elas vão para os próximos endereços livres a partir dali, pulando os ocupados, e universos são adicionados se for preciso. Cada cópia tem o modelo, o modo, os limites, o ícone, a altura e a orientação do seu fixture, recebe o mesmo nome com o número seguinte (“Par 8” → “Par 9”), e fica ao lado dele no plano e nos mesmos grupos (menos os que têm forma de grade). Com **“Copiar também a programação”**, ela também faz o mesmo que ele nas cenas, cues, passos, paletas, FX e nos valores estáticos das super cenas.

**“Copiar programação de…”** é para fixtures que já estão no Patch: os selecionados farão o mesmo que os que você escolher na lista, um a um na ordem em que os marcar (a janela mostra os pares). Se marcar menos, recomeça pelo primeiro. Antes de copiar, a janela diz quantas cenas e cuelists vão mudar e o que se perde. Só mudam aquelas em que está o fixture de origem: ali, o que o outro fazia é substituído. **“Desfazer”**, na mesma janela, deixa tudo como estava.

- **De outro tipo**: a programação passa pelo que cada canal faz. Pan e tilt, por graus; as cores, por mistura ou pela posição mais parecida da roda; os gobos e o estrobo, pelo nome. O que o outro fixture não tem aparece em “Não têm nada parecido”.
- **Efeitos especiais protegidos** e fixtures sem a sua definição: só entre fixtures do mesmo tipo.
- **Não mudam** os Move FX, os Curve FX, os Colour FX (nem os mapeamentos), os mapeamentos de controle nem as seleções salvas. Se o fixture de origem estiver em algum desses efeitos, a janela diz em quantos.

Na linha de comando de Programar, `COPY` faz o mesmo com o que há no programador: veja [Linha de comando](programar.md).

### Trocar o modelo ou o modo sem perder a programação

Se chegar outro aparelho, ou o mesmo em outro modo, não é preciso excluir e patchear de novo. Selecione os fixtures (para todos os de um tipo, clique nele na legenda da planta) e escolha **“Trocar fixture…”** no menu das **duas folhas** ou no do clique direito. A biblioteca se abre: escolha o modelo e o modo novos.

Antes de mudar qualquer coisa, a janela diz quantas cenas e cuelists vão mudar, o que se perde (**“Não têm nada parecido”**) e quantos fixtures vão para outro endereço. **“Trocar”** faz a troca, e **“Desfazer”**, na mesma janela, deixa o patch e a programação como estavam.

- A programação passa pelo que cada canal faz, como em “Copiar programação de…”: pan e tilt, por graus; as cores, por mistura ou pela posição mais parecida da roda; os gobos e o estrobo, pelo nome. Passam também os valores das paletas, os passos, os valores estáticos das super cenas, os limites e as opções dos canais.
- Cada fixture mantém o seu nome, o seu número, os seus grupos e o seu lugar na planta. Se com mais canais não couber no seu endereço, vai para o próximo livre.
- **Efeitos especiais protegidos**: com outro modelo começam sem programação, porque outra máquina pode disparar com outros valores. Com outro modo da mesma, a mantêm.
- **Não mudam** os Move FX, os Curve FX nem os Colour FX (nem os mappings): confira-os.
- Depois da troca, os editores não podem mais desfazer o que foi feito antes dela.

## Grupos de fixtures

Os grupos de fixtures servem para selecionar com um clique no Patch e em Programar (`GROUP 2` na linha de comando), e cada um tem sua tira no [mixer](directo.md#mixer). Eles também são usados no SHOW (roda de cores, grade XY, paletas, dimmer e velocidade de movimento) e nos mapeamentos.

1. Selecione os fixtures.
2. Pressione **“Criar grupo”** e digite o nome (por exemplo, `Wash frontal` ou `Spots`).

O painel **“Grupos de fixtures”** da esquerda os mostra com o número de fixtures de cada um. Um clique em um grupo seleciona os fixtures dele (na vista “Plano 2D”, o isola: veja [Isolar um grupo no plano](patch.md#isolar-um-grupo-no-plano)); **Ctrl+clique** ou **Shift+clique** os adiciona. Botão direito:

- **“Renomear”**.
- **“Mover para cima”** e **“Mover para baixo”**: movem o grupo na lista.
- **“Adicionar a seleção”**: soma ao grupo os fixtures selecionados que ele não tinha.
- **“Substituir pela seleção”**: o grupo passa a ter os fixtures selecionados.
- **“Salvar a seleção aqui…”**: veja [Seleções](patch.md#seleções).
- Padrões de seleção, na ordem do grupo: **“Selecionar os ímpares”**, **“Selecionar os pares”**, **“Selecionar em ordem inversa”**, **“Selecionar a primeira metade”**, **“Selecionar a segunda metade”**, **“Selecionar das pontas para o centro”** e **“Selecionar do centro para as pontas”**.
- **“Excluir grupo”**.

**A ordem dos grupos** quem escolhe é você: arraste um grupo pela alça (à esquerda do nome) até outro lugar da lista, ou use “Mover para cima” e “Mover para baixo”. **“A–Z”**, no cabeçalho do painel, ordena os grupos em ordem alfabética (os números como números: “Truss 2” antes de “Truss 10”). Os grupos novos vão para o final. A ordem é salva com o show e é a mesma em Programar e nos números de `GROUP` da linha de comando.

### Seleções

Uma **seleção** é uma parte ordenada de um grupo: por exemplo, os spots de um grupo de seis tomados das pontas para o centro. A ordem importa, porque os leques e os FX a seguem.

1. Selecione os fixtures na ordem que quiser (ou com um padrão do menu do grupo).
2. Pressione o **+** do grupo (ou “Salvar a seleção aqui…”) e digite um nome.

As seleções aparecem sob o grupo delas. Um clique seleciona os fixtures dela na sua ordem, aqui e em Programar. Botão direito: **“Renomear”** e **“Excluir a seleção”**. A seta à esquerda do grupo oculta ou mostra as seleções dele.

## Plano 2D

O plano mostra o palco visto de cima, com **PÚBLICO** embaixo. Ele serve para selecionar em Programar, para ver o que sai e para os efeitos de cor posicionados no plano. Ao abrir um show ou o plano, os fixtures sem lugar nele são posicionados sozinhos numa grade; os que compartilham um mesmo ponto ou estão no canto do plano ficam onde estão, exceto num show do QLC+. Ao abrir o show, a [revisão da montagem](patch.md#revisar-a-montagem) diz quais foram posicionados sozinhos. **“De frente”**, embaixo à esquerda, mostra a montagem como o público a vê, com o chão embaixo: cada fixture conforme a altura em que está pendurado, não conforme a profundidade. O plano de Programar também tem esse botão.

No cabeçalho do plano:

- **“Largura (m)”** e **“Profundidade (m)”**: o tamanho do palco, até 200 m. Aumentam ou diminuem o palco pela direita e pela frente; um fixture que fique fora de um palco menor fica onde está.
- **“Organizar automaticamente”**: distribui todos os fixtures.

Fora do palco, no meio de cada lado, há um **“−”** e um **“+”**: removem ou adicionam 1 m nesse lado (à esquerda, à direita, no fundo ou na frente, do lado do público); mantenha-os pressionados para vários metros. Os fixtures ficam onde estão no palco: à esquerda e no fundo eles se movem com esse lado, assim como o ponto para onde o [Follow](programar.md#follow-apontar-para-um-ponto) aponta, e a nova faixa aparece nesse lado. Enquanto o mouse está sobre eles, a vista do plano não muda e os botões não se movem, então você pode clicar várias vezes seguidas; ao afastar o mouse, o plano se ajusta de novo (se você tinha dado zoom ou movido a vista, ela fica como está). O **“−”** de um lado só funciona se nenhum fixture estiver a 1 m ou menos dele: mova-o antes (passe o mouse sobre o botão para ver o motivo).

As ferramentas (trabalham sobre a seleção e na ordem dela):

- **“Ao vivo”**: mostra a cor, o dimmer, o strobo e o gobo de cada fixture, e cada pixel das barras e matrizes.
- **“Rótulos”**: o que o plano mostra embaixo de cada fixture: “Nome”, “Número”, “Endereço”, “Número e nome”, “Número e endereço” ou “Sem rótulos”. É lembrado separadamente do plano de Programar.
- **“Selecionar”**: clique para selecionar (**Ctrl+clique** ou **Shift+clique** adiciona ou tira, **Alt+clique** tira) ou arraste sobre o palco vazio com a ferramenta escolhida depois de “Mover”.
- **“Mover”**: arraste os fixtures (a seleção inteira se move) ou a vista. De frente, subi-los ou descê-los muda a altura deles.
- **“Retângulo”**, **“Laço”** e **“Traço”**: o que esse arraste desenha, como no [plano de Programar](programar.md#plano-2d). O retângulo numera os fixtures no sentido em que você o desenha, o laço como se lê o plano (primeiro a fila do fundo) e o traço na ordem em que você os toca (pode começar sobre um fixture). Escolher um volta para “Selecionar”. Enquanto você desenha, os que vão entrar ficam marcados; ao soltar, com **Ctrl** ou **Shift** eles são adicionados à seleção e com **Alt** são tirados.
- **“Grade”**: “Livre”, 10 cm, 25 cm, 50 cm ou 1 m: onde os fixtures caem ao serem movidos.
- **“Aparência”**: como os fixtures selecionados aparecem: “Redondo”, “Quadrado” ou “Retângulo”, e o seu **“Ícone”** (veja [Ícones, cores e legenda](patch.md#ícones-cores-e-legenda)).
- **“Organizar”**: posiciona-os em “Linha”, “Linha, da frente para o fundo”, “Círculo”, “Grade, por linhas”, “Grade, em zigue-zague”, “Grade, por colunas” ou “Grade, em zigue-zague por colunas”, com o **Espaçamento (cm)** e as **Colunas** ao lado. De frente, “Linha, de cima para baixo” no lugar de “da frente para o fundo”.
- **“Alinhar”**: “Esquerda”, “Centro”, “Direita”, “Fundo”, “Meio”, “Frente”, “Distribuir na largura” e “Distribuir na profundidade”. De frente, “Em cima”, “Embaixo” e “Distribuir na altura”.
- **15°** (botão direito: para o outro lado) e **90°**: giram a seleção.
- **“Altura e orientação”**: a que altura estão pendurados os fixtures selecionados e para onde os moving heads estão virados, para o [Follow](patch.md#altura-e-orientação-follow).

Os moving heads têm uma pequena seta na borda (um entalhe, quando o plano os mostra pequenos): para onde eles apontam. Os rótulos dos fixtures muito próximos ficam ocultos para não se sobreporem (um número curto continua à vista se couber): aproxime o zoom para lê-los. Um **escudo** no canto superior esquerdo marca um efeito especial protegido (fraco; vermelho com os efeitos armados; com um anel que pulsa enquanto dispara) e um **cadeado** no canto superior direito, um fixture estacionado.

A **roda** do mouse faz zoom, o **botão direito** ou o do meio arrastam a vista e um clique duplo com eles a centraliza. Os botões do canto também fazem zoom, e **“Enquadrar”** aproxima a vista da seleção (sem seleção, o grupo isolado ou, se não houver nenhum, o palco inteiro; de novo, volta ao palco inteiro). Um clique com o botão direito sem mover o mouse (ou manter o dedo sobre um fixture) abre o [menu do fixture](patch.md#selecionar). Em uma tela touch, **dois dedos** aproximam, afastam e movem a vista.

> **Dica:** posicione os fixtures na ordem em que você quer que os efeitos corram: selecione-os da esquerda para a direita e use “Organizar › Linha”.

### Treliças, telas e uma imagem de fundo

O botão **“Palco”** adiciona ao plano o que não é um fixture: **“Adicionar uma treliça”**, **“Adicionar uma tela de LED”**, **“Adicionar um praticável”** e **“Adicionar um texto”**. São só desenhos: não mudam a saída DMX e não são selecionados com os fixtures. Também aparecem no plano de Programar.

- Eles aparecem no centro do palco. Com **“Mover”**, arraste-os para o lugar (seguem a “Grade”); um clique abre os ajustes: **Nome**, **Comprimento**, **Profundidade**, **Giro** e **“Excluir”**.
- **Distribuir fixtures em uma treliça:** selecione-os em ordem e use **“Organizar” › “Ao longo de…”** com o nome da treliça, ou **“Colocar a seleção aqui”** nos ajustes dela. Se depois você mover a treliça, os fixtures não vão com ela.
- **“Imagem de fundo…”** põe uma imagem embaixo do plano, por exemplo o plano da produção. Não aceita PDF: salve-o antes como imagem.
- **“Escala da imagem…”** a ajusta ao tamanho real: desenhe uma linha sobre uma distância que você conheça e escreva quantos metros ela mede. Depois, com **“Mover”**, arraste-a para o lugar.
- **“Bloqueado”** deixa tudo isso parado enquanto você move os fixtures.

É salvo com o show. A imagem não vai dentro: o show lembra onde está o arquivo, então copie-o junto do show se você o levar para outro computador. Lá, ao abrir o show, encontre-o com “Procurar em uma pasta…”.

### Ícones, cores e legenda

Cada fixture mostra no plano o ícone do que ele é: moving head, scanner, wash ou PAR, barra de LED, strobo, blinder, dimmer ou convencional, laser, fumaça, hazer, jato de CO2, chama, faíscas frias, confete, bolhas, neve, ventilador, efeito ou outro. Quem diz é o tipo do fixture, a não ser que o nome do modelo diga mais: um “Effect” chamado “CO2 Jet” é um jato de CO2 e um dimmer chamado “Blinder” é um blinder, mas um moving head chamado “Beam” ou “Wash” continua sendo um moving head. Um dimmer genérico, que pode estar no lugar de qualquer fixture, recebe o ícone do seu próprio nome (“CO2 1”, “FLAME 3”, “BLINDER1”). As barras de LED e as matrizes mostram as suas células; os outros fixtures com várias células (um blinder de várias lâmpadas, um strobo de vários segmentos) têm o ícone ao lado das suas células.

Para escolhê-lo à mão, selecione os fixtures e use **“Aparência” › “Ícone”**; **“Automático”** volta ao dele. O ícone escolhido é salvo com o show.

Cada tipo de fixture do show tem também a sua cor, no ícone e na borda, a mesma toda vez que você abre o show: dois tipos com o mesmo ícone se distinguem pela cor. Um ícone escolhido à mão em um fixture da biblioteca não muda a sua cor. Ao vivo, os fixtures acesos mostram a sua luz e os apagados, o seu ícone.

A **legenda**, no canto superior esquerdo do plano, lista os tipos de fixture com o seu ícone, a sua cor e quantos são (os dimmers genéricos, pelo que representam). Um clique em um tipo seleciona todos os fixtures dele, também no plano de Programar; **Ctrl+clique** ou **Shift+clique** os adiciona à seleção e **Alt+clique** os tira. Um clique no título dela a recolhe ou a expande, e isso é lembrado. O palco fica ao lado ou abaixo da legenda, para que ela não cubra nenhum fixture.

### Isolar um grupo no plano

Na vista “Plano 2D”, um clique em um grupo do painel “Grupos de fixtures” o **isola**: os outros fixtures ficam bloqueados e esmaecidos no plano, e nada os seleciona nem os move: nem um clique, nem o retângulo, o laço ou o traço, nem a legenda, nem “Mover” (um clique em um deles não faz nada, e o desenho pode começar em cima dele). Assim fica fácil selecionar parte de um grupo em um plano cheio de fixtures e fazer grupos menores com ela. Da seleção ficam só os fixtures do grupo que já estavam selecionados. O grupo isolado tem uma borda grossa e um olho, e ao lado da legenda do plano uma etiqueta diz qual grupo você vê e quantos fixtures ele tem.

- **“Todos”** seleciona todos os fixtures do grupo, assim como **Ctrl+clique** no grupo. **Ctrl+clique** em outro grupo também o isola e adiciona os fixtures dele à seleção: você vê os dois (“Só “Spots” e “Washes” · 8 fixtures”) e “Todos” seleciona os dos dois.
- Na legenda, um clique em um tipo seleciona só os fixtures dele no grupo; os tipos que não têm nenhum aparecem esmaecidos.
- Um clique em outro grupo isola esse no lugar; um padrão de seleção do menu dele isola antes esse grupo. Um clique em uma seleção sempre seleciona todos os fixtures dela: se algum estiver bloqueado, antes isola o grupo da seleção ou, se ela tiver fixtures de outros grupos, termina o isolamento.
- Depois de **“Criar grupo”**, o grupo continua isolado: você pode continuar dividindo-o em mais grupos.
- Para terminar: outro clique em um grupo isolado, o **×** da etiqueta ou **Esc**. Também termina ao passar para “Lista” ou “Canais” ou ao abrir outro show; um grupo excluído sai do isolamento. Não é salvo com o show.

Nas vistas “Lista” e “Canais”, um clique em um grupo continua selecionando os fixtures dele, como sempre.

### Altura e orientação (Follow)

Para que o [Follow](programar.md#follow-apontar-para-um-ponto) aponte bem todos os moving heads para um ponto, cada um precisa saber onde está. Posicione os moving heads no plano onde eles estão de verdade, selecione-os e pressione **“Altura e orientação”**. A altura serve para qualquer fixture (o plano visto de frente a mostra); o resto, só para os moving heads. O que você mudar é aplicado na hora a todos os selecionados e salvo com o show:

| Campo | O que é |
|---|---|
| **Altura** | A quantos metros do chão do palco está o fixture; num moving head, o eixo dele (sem ajustar: 4 m pendurado, 0 m em pé). |
| **Montagem** | **“Pendurada”** (de uma vara ou um truss, de cabeça para baixo) ou **“Em pé”** (no chão). |
| **Orientação** | Para onde vai o feixe com o pan no centro e o tilt inclinado para a frente. 0° é para o público e gira no sentido horário; é o mesmo giro dos botões 15° e 90°, e a seta do plano o mostra. |
| **Curso do pan** / **do tilt** | Os graus que cada eixo percorre. “A da definição” usa os da definição do fixture; se ela não os traz, são usados 540° e 270°, e há um aviso em laranja. |
| **Pan invertido** / **Tilt invertido** | Se com o Follow uma cabeça gira ou se inclina para o lado contrário. Só afeta o Follow; as inversões do Patch estão em [Limites](patch.md#limites). |

“(diferentes)” indica que os moving heads selecionados não têm o mesmo valor; ao alterá-lo, todos recebem o novo.

## Limites

Selecione fixtures e pressione **“Limites”**:

- **Dimmer**, **Pan** e **Tilt**: a faixa permitida, de 0 a 100 %. Por exemplo, um dimmer que não passe de 80 % ou um tilt que não aponte para o público. Mova as extremidades ou digite os números.
- **“Inverter pan”**, **“Inverter tilt”** e **“Trocar pan e tilt”** (para moving heads pendurados ao contrário ou girados). É uma correção física: faz esses moving heads se moverem como os outros, e o espelho de um FX não a leva em conta (consulte [O espelho](programar.md#o-espelho)). Com vários fixtures dos quais só alguns estão invertidos, aparece desligado com “(só alguns)”, como o botão da barra, e ao ativá-lo todos se invertem.
- **“Redefinir”**: sem limites nem eixos invertidos ou trocados.
- **“Proteger do grand master”**: o grand master não baixa nenhum dos canais dele, atue só sobre a intensidade ou sobre todos: a luz da plateia, um servidor de mídia, um hazer. Os masters de grupo, os dimmers de cena, o Blackout e o [fade para preto](directo.md#fade-para-preto) ainda o baixam. Com vários fixtures dos quais só alguns estão protegidos, aparece desligado com “(só alguns)”, e ao ligá-lo todos ficam protegidos. Também está no [menu do fixture](patch.md#selecionar), em **Ajustes**, como interruptor: ligado quando todos os selecionados estão protegidos e pela metade, com quantos (3/4), quando só alguns estão; ao clicar nele pela metade, todos são protegidos. Na lista, uma **âncora** depois do nome (“Protegido do grand master: não desce com ele”); no plano 2D, do Patch e de Programar, uma âncora no canto inferior esquerdo (numa barra, à direita dela). “Redefinir” não tira a proteção. Ela é salva com o show, em cada fixture, e [importar o patch de outro show](patch.md#importar-de-outro-show) a traz. O QLC+ não a lê: lá o grand master baixa o fixture.

Com um só fixture, a lista **Canais** permite decidir para cada canal:

- **Fades**: se ele segue os tempos de fade. Desligado, salta direto para o valor (útil em rodas de cor e de gobos).
- **Dimmer**: se o grand master, os masters de grupo e os dimmers de cena o escalam. O grand master, além disso, só escala a luz (veja [Masters](directo.md#masters)). Se o fixture está protegido do grand master, só os masters de grupo e os dimmers de cena o escalam.

Os limites atuam na saída: cenas, efeitos e edição ao vivo mantêm seus valores, mas o que sai os respeita. Em um pan ou tilt de 16 bits, o limite vai sobre os dois canais juntos, então um movimento lento continua suave. Com vários fixtures aparecem os valores do primeiro que tem cada controle, e o que você mudar é aplicado a todos os que o têm.

## Efeitos especiais protegidos

Um **efeito especial protegido** só dispara com os efeitos armados, a partir de cenas, cuelists e chasers, e cada disparo dura no máximo o seu tempo máximo. Como armá-los e o que os dispara está em [Ao vivo](directo.md#efeitos-especiais-protegidos).

**Quais são.** As máquinas de **CO2**, **chamas**, **faíscas frias** e **confete** são protegidas sozinhas; as de **bolhas** e **neve**, não (proteja-as manualmente se quiser). A classe vem do tipo de fixture, das palavras da definição dele, do nome de um dimmer genérico (“CO2 1”, “FLAME 3”, “FOGO 2”, “PIRO 1”) ou do ícone escolhido no plano. As regras automáticas só protegem, nunca tiram a proteção: mudar o nome ou o ícone nunca desprotege um fixture; um fixture que passa a ser de uma dessas classes é protegido, e um aviso diz isso (“CO2 4 agora é um efeito especial protegido”); um CO2 que você desprotegeu manualmente continua desprotegido mesmo que o chame de “CO2 9”.

> **Limites:** “C02” escrito com um zero não é reconhecido, e “FOCO2” não é um CO2. Uma máquina que não é reconhecida não está protegida: confira o escudo na lista e proteja-a manualmente.

**“Efeito especial”** (o botão da chama, ao lado de “Limites”, ou “Efeito especial…” no menu do fixture) abre os ajustes para a seleção:

- **“Efeito especial protegido”**: desligá-lo pergunta antes (“Tirar a proteção?”). Sem ela, o fixture sai como qualquer outro canal: sem armar, sem tempo máximo e também a partir do programador, de Identificar, do mixer e dos FX.
- **“Tempo máximo de disparo”**: de 0,1 a 30 s (por padrão: CO2 3 s, chamas 2 s, faíscas 5 s, confete 2 s, os outros 3 s).
- **“Espera mínima entre disparos”**: de 0 a 60 s (1 s por padrão), desde que se solta.
- **“Canal de segurança”**: **“Nenhum”** ou o canal do fixture de que a máquina precisa para disparar, com os seus **“Valores de / até”** (de 0 a 255; “de” não pode ser maior que “até”). Esse canal só sai dentro desses valores enquanto o efeito está armado e disparando (“de”, se a cena não lhe dá valor); senão, 0. Só pode ser escolhido quando os fixtures selecionados têm os mesmos canais, e um fixture de um só canal não pode ter um (“… precisa de outro canal para poder disparar”). Se o fixture muda de modo ou de definição e fica outro canal no lugar dele, o canal de segurança é tirado, e um aviso diz isso (“O canal de segurança de … foi tirado”). Se o canal tem uma função chamada “Armed”, como nas máquinas genéricas de efeitos, seus valores são preenchidos ao escolhê-lo.
- **“Conforme a sua classe (…)”**: volta à proteção e aos tempos da sua classe, sem canal de segurança.

**Quais canais disparam.** Todos menos o pan, o tilt e o de segurança, seja qual for o tipo (intensidade, efeito, altura…): a eles se aplica o tempo máximo. O pan e o tilt só saem com os efeitos armados e a partir de cenas, sem limite de tempo, e em 0 desarmados: uma cena que só aponta a máquina não a dispara. Uma máquina que só tem pan e tilt dispara com todos os canais menos o de segurança. Um fixture entre dois universos (de um show do QLC+) nunca dispara: a janela avisa; mova-o para um só universo.

Na lista, um **escudo** depois do nome; no plano, um escudo no canto superior esquerdo: fraco normalmente, vermelho com os efeitos armados e com um anel que pulsa enquanto dispara. **Identificar** nunca os acende. [Níveis DMX](salidas.md#níveis-dmx) e o plano ao vivo mostram o que sai de verdade: um CO2 desarmado aparece em 0 mesmo com a cena dele tocando.

A proteção é salva com o show, na seção do DMX Total Control, e [importar o patch de outro show](patch.md#importar-de-outro-show) a traz. Ao abrir um show anterior ou do QLC+, um aviso diz uma vez quais fixtures agora são efeitos protegidos pela classe (“2 fixtures deste show agora são efeitos especiais protegidos: …”); também uma máquina de fumaça cujo modelo diz “CO2” ou um dimmer genérico chamado “Fuego…” ou “Fire…”. Para mudar, use “Efeito especial”. O QLC+ não lê essa proteção: aberto no QLC+, o show dispara esses fixtures de qualquer lugar, sem armar e sem tempo máximo. As versões anteriores do DMX Total Control também não a leem: disparam esses fixtures sem armar e, ao salvar o show, tiram a proteção feita à mão, os tempos e o canal de segurança. Use esta versão em todos os computadores do show. A partir desta versão, um show salvo com uma versão mais nova avisa ao abri-lo e antes de salvá-lo por cima (veja [Opções](opciones.md#um-show-salvo-com-uma-versão-mais-nova)).

## Estacionar canais

Um canal **estacionado** sai sempre com um valor fixo, acima das cenas, das cuelists, dos FX, do programador, do mixer (Full, Flash…), do grand master e de Parar tudo: o hazer a 30 % a noite toda, uma cabeça quebrada apagada e parada, a luz da plateia. Esc e Blackout nunca o desestacionam.

No [menu do fixture](patch.md#selecionar) (botão direito na lista ou no plano), em **Estacionar**, que à direita diz quantos da seleção estão estacionados:

- **“Estacionar como está agora”**: todos os canais no que sai agora, então o grand master, o mixer e os limites desse momento ficam incluídos. Não é possível durante a parada de show nem durante um fade para preto (a luz deles ficaria estacionada para sempre).
- **“Estacionar apagado”**: os canais de intensidade (dimmers e cores) em 0 e os outros como estão agora; um fixture sem canais de intensidade (uma máquina de fumaça ou um hazer da biblioteca), tudo em 0. Durante a parada de show ou um fade para preto, os outros canais são estacionados no que o show envia por baixo.
- **“Também em blackout”** (um interruptor, com algum fixture estacionado na seleção): ligado, com o Blackout as intensidades estacionadas mantêm o valor. Desligado, apagam-se com o Blackout; o pan, o tilt, o gobo e os outros canais que não são luz continuam sempre estacionados.
- **“Desestacionar”** (com algum fixture estacionado na seleção) e, em **Todo o show**, **“Desestacionar tudo”**: todos os estacionados do show, não só os selecionados (como o botão do cabeçalho do Patch).

Em [Programar](programar.md#estacionar), **“Estacionar”** estaciona os valores que o programador tem nos fixtures selecionados.

Com fixtures estacionados, o cabeçalho do Patch mostra **“N estacionados · Desestacionar tudo”** (em uma janela estreita, o cadeado, o número e o botão só com o ícone). Na lista, um **cadeado** depois do nome (“Estacionado: N canais com um valor fixo na saída”); no plano 2D, do Patch e de Programar, um cadeado no canto superior direito. Em [Níveis DMX](salidas.md#níveis-dmx), um cadeado em cada canal estacionado.

- Um efeito especial protegido só pode ser estacionado **apagado**: “Estacionar como está agora” ou “Estacionar” de Programar o estacionam em 0 e dizem isso (“Um efeito especial protegido só pode ser estacionado apagado”). Estacionado, nunca dispara, mesmo armado; um disparo cortado por estacioná-lo aparece no registro como “estacionado”. Um fixture estacionado aceso que passa a ser protegido é estacionado apagado; se depois for desprotegido, continua estacionado em 0 até você desestacioná-lo. Desestacionado, só dispara depois de soltar a cena dele e pressioná-la de novo.
- Os canais estacionados seguem o fixture se você o reendereçar. Mudar o modo de um fixture remove os canais estacionados dele (“Os canais estacionados de Spot 3 foram retirados: o modo mudou”), menos em um efeito protegido, que continua estacionado apagado. Excluir um fixture remove os dele. Um pan estacionado de um fixture com pan e tilt trocados sai pelo canal do tilt, como o pan.
- A [parada de show](directo.md#parada-de-show) ganha dos canais estacionados: um fixture estacionado apagado também se ilumina, e um hazer estacionado continua estacionado. Um [fade para preto](directo.md#fade-para-preto) desce os estacionados sem “Também em blackout”.

Os canais estacionados são salvos com o show, na seção do DMX Total Control (importar o patch de outro show não os traz). Ao abrir um show com canais estacionados, eles se aplicam na hora, e um aviso diz quais (“2 fixtures estacionados: HAZER, Spot 3 (Patch)”). Abrir outro show ou um novo os remove. Ao fechar o programa eles são soltos (o palco fica em repouso), mas continuam no show. O QLC+ não estaciona canais: lá eles tocam como as cenas disserem, e a cópia para o QLC+ avisa (“2 fixtures estacionados: o QLC+ não estaciona canais”). As versões anteriores do DMX Total Control não os aplicam e, ao salvar o show, os tiram, assim como os ajustes da parada de show. A partir desta versão, um show salvo com uma versão mais nova avisa (veja [Opções](opciones.md#um-show-salvo-com-uma-versão-mais-nova)).

> **Não testado com equipamento real:** estacionar não foi testado com interfaces, nós nem hazers reais.

## Matrizes e fitas de LED

**“Matriz de LED”** patcheia de uma vez uma matriz ou uma fita de pixels:

1. **Nome**, **Largura (pixels)** e **Altura (pixels)** (altura 1 para uma fita).
2. **Cores**: a ordem de cada pixel (RGB, GRB, BGR, BRG, GBR, RBG ou RGBW).
3. **Cabeamento**: “Linhas”, “Linhas, em zigue-zague”, “Colunas” ou “Colunas, em zigue-zague”.
4. **Pixel 1**: o canto onde ela começa (“Canto superior esquerdo” etc.).
5. **Universo** e **Endereço**.
6. Confira o resumo e a prévia da **ordem dos pixels**, e pressione **“Patchear”**.

É criado um fixture por linha de pixels, um grupo para os efeitos de cor e o lugar deles no plano. Se uma linha precisar de mais de um universo, deixe-a mais curta ou faça o cabeamento no outro sentido.

## Importar de outro show

**“Importar”** traz para este show parte de outro (do DMX Total Control ou do QLC+):

- **“Patch de outro show…”**: os fixtures dele. Vão para os mesmos endereços se estiverem livres; se não, para os seguintes. Eles trazem a proteção de efeito especial, os tempos, o canal de segurança, o ícone do plano e a altura (o que o outro show diz nunca desprotege um CO2), mas não os canais estacionados. No plano eles mantêm o seu lugar, exceto os que cairiam sobre um fixture deste show e, de um show do QLC+, os que compartilham um ponto ou estão no canto: esses vão para um lugar livre. Os fixtures deste show não se movem.
- **“Cenas de outro show…”**: as cenas dele, atribuídas aos fixtures deste show que coincidem (por endereço e modelo, por nome ou por modelo). Entram em grupos com o mesmo nome, com as suas opções no grupo (tamanho, fase e velocidade ao vivo, liberação, flash, dimmer…). Um grupo novo traz também o seu crossfade e o seu master; um que já existe neste show mantém os seus.
- **“Patch e cenas de outro show…”**: as duas coisas.
- **“Escolher o que trazer de outro show…”**: marque o que você quer: patch, cenas, **paletas**, **páginas de playbacks**, **páginas do SHOW** e **mapeamentos**. São adicionados ao que já há neste show; nada é apagado. Usam o que vem com eles (as suas cenas, os seus grupos, os seus fixtures) e, se você não o trouxer, o que aqui tem o mesmo nome; o que não estiver fica sem atribuir e o aviso diz quantas coisas faltam. Uma paleta com a mesma classe e o mesmo nome de uma deste show não vem: usa-se a daqui. Um mapeamento de um controle que este show já usa também não: fica o daqui, e o aviso os conta. As páginas do SHOW entram depois das suas, sem serem fixadas na barra de abas.
- **“Patch de um programa de visualização (MVR ou CSV)…”**: a montagem ou a tabela de fixtures que o seu programa de visualização exporta; veja [Importar um patch de um programa de visualização](patch.md#importar-um-patch-de-um-programa-de-visualização).

Os tipos de fixture que o outro show traz e que não estão na sua biblioteca vêm com ele (o aviso diz quantos), e este show os guarda a partir de então. Um tipo que a sua biblioteca tem com outro número de canais nesse modo entra como fixture sem a sua definição, com o seu modelo. O outro show pode ser uma [versão anterior](opciones.md#versões-anteriores) deste, para recuperar uma cena apagada sem voltar atrás o show inteiro; se uma versão mais nova do programa o salvou, o aviso diz isso (“salvo com uma versão mais nova (1.3.0): pode faltar algo”).

## Importar um patch de um programa de visualização

Se você desenha a montagem num programa de visualização, exporte-a como MVR (o melhor: os tipos de fixture vão dentro) ou exporte a tabela de fixtures dele (CSV) e importe o arquivo: o DMX Total Control patcheia os mesmos fixtures, nos mesmos universos e endereços, com os seus nomes, números e lugar na planta.

1. Clique em **“Importar” › “Patch de um programa de visualização (MVR ou CSV)…”** e escolha o arquivo.
2. A janela **“Importar um patch”** diz quantos fixtures a tabela traz, de quantos tipos e em quais universos. Nada muda até você clicar em **“Importar”**.
3. Em **“Tipos de fixture”**, cada tipo da tabela (fixture, modo e canais) diz no que se transforma e como foi encontrado na biblioteca: **“Exato”** (o mesmo modelo e modo), **“Pelo número de canais”** (o modo com esses canais), **“Nome parecido”**, **“Lembrado”** ou **“Escolhido à mão”**. Um MVR traz também os seus: **“No arquivo”** é um tipo que a sua biblioteca não tem e que é adicionado a ela ao importar, sem substituir nenhum. Um **“Nome parecido”** aparece em laranja para você conferir: é um modelo com um nome parecido, não o mesmo. Se não está na biblioteca, é patcheado como **“Dimmer genérico”** com os seus canais, em laranja: tudo fica nos seus endereços do mesmo jeito. Cada tipo mostra também o ícone que os seus fixtures terão no plano; se for patcheado como dimmer genérico, recebe o que o nome dele na tabela diz (um “CO2 Jet” aparece como jato de CO2; um “Flame”, como chama).
4. **“Alterar”** escolhe outro fixture e modo (**“Escolher da biblioteca…”**), um dimmer genérico ou **“Não importar”**. O que você escolhe à mão é lembrado na próxima vez que importar esse tipo.
5. Em **“Opções”**:
   - **“Colocá-los na planta do palco”**, com a **Vista** em que ela abre: **“De cima”** (o público embaixo da planta) ou **“De frente”** (como o público vê a montagem: os fixtures mais altos no alto). A vista de frente é proposta quando a montagem está pendurada em alturas diferentes, e a última que você usou é lembrada. A planta cresce para caber a montagem (nunca encolhe). Cada importação que os coloca centraliza de novo a montagem na planta, também depois de mudar os lados dela com “−” e “+”.
   - **Grupos**: um para cada tipo de fixture, um para cada camada (se a tabela tiver mais de uma) e os da coluna “Groups” da tabela.
6. Embaixo dos tipos ficam os problemas, antes de importar: endereços que outro fixture ou outra linha já usa (essas linhas não são importadas), linhas sem universo ou endereço, universos acima de 128, endereços que passam de 512, um segundo DMX break (não é importado), números de fixture que outro fixture já tem ou altos demais (recebem outro), um pan ou tilt invertido que não é nem sim nem não, e os universos adicionados ao show.
7. Clique em **“Importar N fixtures”**. Um aviso diz quantos são novos e quantos foram atualizados, e se ficou algum problema.

**De um MVR** vêm o tipo e o modo, o endereço da primeira entrada DMX, o nome, o número, o lugar, a altura, o giro, se está em pé ou pendurado e o pan ou tilt invertido; as camadas e os grupos do arquivo podem virar grupos aqui. Os truss, as telas e os modelos 3D não são importados. **De cada linha** de uma tabela são importados o fixture e o seu modo, o universo e o endereço, o nome (a coluna “Unit”) e o número de fixture: o da coluna “Channel”, senão o da outra coluna de número de fixture, senão um automático. A altura de cada fixture e, nos moving heads, se estão em pé (virados ao contrário na tabela) ou pendurados e o pan ou tilt invertido vão para a sua [altura e orientação](patch.md#altura-e-orientação-follow), colocando-os na planta ou não.

**Importar de novo** a tabela (depois de mudar a montagem no programa de visualização) atualiza os mesmos fixtures: ele os reconhece pelo identificador de cada linha da tabela, ou pelo mesmo nome e fixture, e muda o modo, o endereço, o nome, o número e o lugar na planta. Se mudar o fixture ou o modo, a sua programação passa para os novos canais, como com [“Trocar fixture…”](patch.md#trocar-o-modelo-ou-o-modo-sem-perder-a-programação), e a mensagem diz quantas cenas foram adaptadas. Os que não estão mais na tabela ficam, a não ser que você marque **“Remover os N fixtures importados antes que não estão mais na tabela”** (embaixo aparecem os nomes deles). Um ícone que você escolher à mão depois é mantido, a não ser que mude o fixture com que o tipo dele é patcheado.

> **Limites:** de cada fixture só se importa o primeiro DMX break, e das rotações só se usa se a cabeça está virada ao contrário (a orientação não é importada). Vistos de cima, os fixtures pendurados um sobre o outro ficam juntos na planta: para vê-los separados, pressione “De frente”.

## Folha de patch

O botão da folha com uma seta, no cabeçalho de Patch, salva a **folha de patch**: o número, o nome, o fixture, o modo, o endereço (**universo.endereço**), os canais, os grupos e as chaves DIP de cada fixture.

1. Escolha quais fixtures: todos, a seleção, um universo, um tipo ou um grupo.
2. Pressione **“PDF…”** para imprimir, com mais uma página com o **plano 2D** e a legenda se os fixtures estiverem posicionados nele. Com **“No PDF, uma etiqueta para colar em cada fixture”**, acrescenta no final as etiquetas para recortar.
3. Ou pressione **“CSV…”** para abrir em uma planilha.
4. Ou pressione **“MVR…”** para levar a montagem a um programa de visualização: cada fixture com o seu tipo, o seu modo, o seu endereço, o seu nome, o seu número, o seu lugar na planta, a sua altura e o seu giro.

> **Chaves DIP:** são contadas com a 1 como a que vale 1 (o endereço 101 é 1 + 3 + 6 + 7). Alguns fabricantes as ordenam ao contrário: confira no manual do fixture. O endereço 512 não cabe em nove chaves.

> **O MVR:** leva dentro um GDTF de cada tipo, feito com a definição da sua biblioteca: canais, cores, gobos e percurso, com uma forma simples em vez do modelo 3D do fabricante. Se um tipo não está na sua biblioteca, vai só o nome dele. O primeiro grupo de cada fixture é a sua camada. Cada fixture leva um identificador que é salvo com o show: ao importar a montagem de volta, ele é atualizado em vez de repetido. As treliças, as telas e a imagem de fundo não são exportadas. Não o salve com o nome do show na mesma pasta: o [visualizador 3D](opciones.md#visualizador-3d) o abriria no lugar do show. Falta testar com programas de visualização reais.

## Excluir fixtures

Selecione-os e pressione **“Excluir”**. O programa pergunta antes: os valores deles são removidos de todas as cenas. Se foi um engano, [desfaça](patch.md#desfazer-e-refazer).

## Desfazer e refazer

As duas setas do cabeçalho (**Ctrl+Z** e **Ctrl+Y**) desfazem e refazem as últimas 100 alterações do Patch. Com o mouse em cima, elas dizem qual é a alteração: “Desfazer: Excluir 12 fixtures”.

Entram adicionar, excluir, duplicar, trocar e editar fixtures; os endereços, números, limites e opções deles; os efeitos especiais; os grupos e as seleções; o plano, o tamanho do palco e o que você colocou nele; e importar o patch de um programa de visualização. Um fixture excluído volta com o que fazia nas cenas, cues, passos, paletas e FX.

- Uma cena, cuelist ou paleta que você alterou depois fica com o que tem, e um aviso diz isso. Se um fixture volta ao modelo ou modo de antes, o que você programou com ele desde então é adaptado.
- Um efeito especial protegido continua protegido ao desfazer e ao refazer, e um aviso diz isso: a proteção é tirada em “Efeito especial”.
- Um grupo excluído volta, mas nos botões do SHOW, nos mapeamentos e nos mappings que o usavam é preciso escolhê-lo de novo.
- Os universos que foram adicionados ficam.
- Ao abrir outro show, ou ao importar fixtures de outro, começa do zero.

## Revisar a montagem

![A revisão da montagem no Patch](../img/revisar.png)

**“Revisar”**, no cabeçalho do Patch, de [Saídas](salidas.md) e de [Mapeamentos](mapeos.md), abre ao lado da página a **revisão da montagem**: o que vai falhar no palco com este show neste computador. O botão mostra quantos problemas graves há (em vermelho); se não há, quantos avisos (em laranja), ou uma marca verde. A revisão só olha, sem internet: não muda nada nem abre nenhuma interface.

No alto, o painel diz o show e a que horas foi revisado, com **“Revisar de novo”** (lê de novo as placas de rede, os dispositivos e os arquivos que faltam) e o **×**; embaixo, quantos há de cada nível. A lista vem em três partes, cada uma só quando há algo a dizer:

| Nível | O que olha |
|---|---|
| **Graves** | Universos com fixtures sem saída, aguardando a sua interface ou o seu endereço de rede, com uma saída que não abre ou de um tipo que não está instalado; um endereço de rede que não está mais ou cuja placa não tem conexão; um controlador com mapeamentos que não está, não está ativado ou não abre; fixtures do arquivo que não foram carregados (ao salvar se perdem, e a linha some); fixtures de vários canais sem a sua definição. |
| **Avisos** | Fixtures de um canal sem a sua definição; os LEDs de um controlador que saem pela saída de outro aparelho (a do show não está neste computador); arquivos do show que faltam; fixtures fora do palco ou no mesmo ponto do plano (a menos de 5 cm e na mesma altura); dimmers genéricos de vários canais deixados por uma tabela importada. |
| **Informação** | Moving heads sem o seu percurso de pan/tilt ou a sua altura para o Follow; canais que Programar entende como outra coisa (um “CTC” programado como branco); nomes repetidos (fixtures, grupos de fixtures, cenas de um mesmo grupo de Ao vivo, grupos de Ao vivo); fixtures que o plano posicionou sozinho ao abrir; mapeamentos que não movem mais nada; tipos de fixture do show com uma revisão mais recente no GDTF-Share. |

Cada linha diz o que acontece, a quantos afeta e o que fazer. Um clique na linha, ou no seu botão, leva você aonde se conserta: o universo em Saídas, os fixtures selecionados na lista ou no plano, “Altura e orientação”, o dispositivo em Mapeamentos, a cena, a definição em Fixtures, os arquivos que faltam ou o GDTF-Share. O painel fica aberto (fecha ao ir para o SHOW ou para Ao vivo, onde cobriria os botões) e a lista se atualiza sozinha: você conserta algo e a linha some. O seu **“⋯”** tem as outras ações (“Ativar” um controlador, “Desligar os LEDs”, “Aumentar o palco”, “Usar” outro endereço de rede, “Fixtures deste show…”, “Buscar no GDTF-Share…”) e:

- **“Está bom assim”**, para o que é do show (o plano, o Follow, os canais, os nomes, os mapeamentos, o GDTF-Share): não avisa mais neste show, e é salvo com ele. Outro caso (outro fixture nesse ponto, uma revisão mais recente) é avisado. Embaixo, **“Marcados como corretos”** os lista, com **“Avisar de novo”**.
- **“Ocultar por enquanto”**, para qualquer um: até você abrir o show de novo ou este computador mudar (os seus endereços de rede, as suas interfaces DMX USB ou MIDI, ao voltar da suspensão). Nunca é salvo: o que você oculta em casa volta a aparecer no festival. Embaixo, **“Ocultos por enquanto”**, com **“Mostrar de novo”**.

Sem nada a dizer, o painel mostra **“Tudo em ordem”** com o que revisou (“24 fixtures, 2 universos com saída, 1 controlador conectado, 0 arquivos faltando”): olha o show e este computador, não a luz no palco. Com algo grave ou um aviso oculto por enquanto não diz “Tudo em ordem”: diz quantos estão ocultos e quantos são graves. Esc não fecha o painel: continua sendo Parar tudo; feche-o com o seu **×** ou com “Revisar”. Com as telas bloqueadas, o que muda o show (“Ativar”, “Aumentar o palco”, “Está bom assim”…) não pode ser usado, e ir para uma página bloqueada pede a senha.

**Ao abrir um show**, alguns segundos depois (quando as interfaces DMX USB tiveram tempo de aparecer, e depois das perguntas do início), se resta algo grave, uma barra diz isso nas páginas de montagem: “Ao abrir Festival: 2 problemas graves · …”, com os fixtures de vários canais sem a sua definição primeiro, **“Revisar”** e o **×**; ela é laranja, e vermelha no [Modo show](directo.md#modo-show). Some sozinha quando não resta nada grave, com o × ou ao abrir outro show. No SHOW, em Ao vivo e com o SHOW bloqueado não há barra, que moveria os botões sob a sua mão: uma mensagem diz isso uma vez. Não avisa de um show novo nem de um exemplo, nem se você desligar **“Revisar a montagem ao abrir um show”** em [Opções](opciones.md#geral); o botão continua contando.

Nada sai para a internet exceto **“Verificar agora”**, na linha do GDTF-Share, que pede uma lista nova ao ser pressionado (veja [Revisões mais recentes](fixtures.md#revisões-mais-recentes)); a janela do GDTF-Share que as suas linhas abrem mostra a lista salva. Os arquivos que faltam são procurados ao abrir o show e com “Revisar de novo”. Os controladores MIDI que você conecta ou desconecta com o programa aberto são vistos sozinhos (veja [Se um controlador for desconectado](mapeos.md#se-um-controlador-for-desconectado)).

> **Não testado com equipamento real:** placas de rede que se desconectam, nós Art-Net e sACN, e controladores e interfaces reais.
