# Fixtures

![A página Fixtures](../img/fixtures.png)

Para patchear um aparelho, o programa precisa da **definição** dele: quais canais ele tem, o que cada um faz e em quais modos ele trabalha. Esta página explica de onde vêm as definições e como criar as suas na página **Fixtures** (F6).

## A biblioteca de fixtures

Ao adicionar fixtures no [Patch](patch.md#adicionar-fixtures) você escolhe entre todas estas definições:

- **A biblioteca incluída**: milhares de fixtures de muitos fabricantes, no formato `.qxf`.
- **Os genéricos**: 36 fixtures no fabricante **Generic**: os básicos (PAR LED RGB, RGBA, RGBW, RGBWA, RGBWA+UV e branco, barra de LED de 8 segmentos, moving heads spot, beam e wash, scanner, strobo, blinder, laser, máquina de fumaça e hazer), além do **Generic Dimmer**, e as máquinas de efeitos especiais do visualizador 3D, com os mesmos canais: jato de CO2 (também com LED de cor), máquina de chamas, máquina de faíscas frias, canhão e soprador de confete, laser de varredura RGB e pirotecnia (gerb, cascata, cometa, mina, airburst, flash, pote de fumaça, bolo, leque e linha de gerbs, e uma bateria de fogos de artifício de 24 canais). A pirotecnia tem “Pyro” no nome e é um efeito protegido, como as chamas.
- **A Open Fixture Library**, se você baixá-la.
- **Os fixtures GDTF** que você baixar do GDTF-Share ou importar.
- **Seus fixtures**: os que você cria nesta página ou importa.

Em [Opções › Biblioteca de fixtures](opciones.md#biblioteca-de-fixtures) aparece quantas definições estão disponíveis e está tudo o que é preciso para ampliá-la.

> **Dica:** para que Programar, os FX e as paletas reconheçam a função de cada canal (dimmer, vermelho, pan, gobo…), a definição tem que trazer o grupo ou o preset do canal. As da biblioteca trazem; nas suas, escolha bem o preset de cada canal.

## Os fixtures viajam com o show

Ao salvar, o show leva dentro a definição de cada tipo de fixture que os fixtures dele usam: os seus, os GDTF (com as imagens das rodas), os da Open Fixture Library e também os da biblioteca incluída. Só ficam de fora o Generic Dimmer e os painéis RGB genéricos, que o programa cria sozinho. Assim, o show aberto em outro computador, em um notebook reserva ou com outra versão do programa tem os fixtures como você os programou, mesmo que essa biblioteca não os tenha. Basta copiar o arquivo do show (`.qxw`): não é preciso nenhum arquivo à parte, e ele não leva nenhum caminho do seu computador.

Ao abrir um show, cada definição que ele traz é comparada com a da sua biblioteca:

- Se a sua biblioteca não a tem, usa-se a do show.
- Se a sua biblioteca tem uma com os mesmos canais nos modos que o show usa, usa-se a sua. Contam o número, o nome, a função e as faixas de cada canal: um canal com outro nome é outro canal.
- Se a sua tem outros canais, o show usa a dele enquanto está aberto, porque as cenas dele têm valores para esses canais. A sua biblioteca não muda.
- Se o show não a traz (um salvo com uma versão anterior ou com o QLC+), usa-se o `.qxf` com o nome dela que estiver junto ao show, como faz o QLC+, mas só se a sua biblioteca não tem esse modelo; se ele também não estiver, o fixture fica [sem a sua definição](fixtures.md#fixtures-sem-a-sua-definição).

Nada disso abre uma janela sozinho. Se faltam definições de fixtures de vários canais, o aviso da [revisão da montagem](patch.md#revisar-a-montagem) diz isso ao abrir o show, antes do resto; as de fixtures de um canal (e todas, com a revisão desligada em Opções ou com o SHOW bloqueado) são ditas por um aviso próprio. No [Patch](patch.md#a-lista), a etiqueta **“Faltam definições”** (laranja) ou **“Fixtures do show”** (cinza; laranja se a sua biblioteca tem outra versão com outros canais) abre **“Fixtures deste show”**, que também se abre em [Opções › Biblioteca de fixtures](opciones.md#biblioteca-de-fixtures). Tem três partes, cada uma só quando há algo a dizer:

- **“Faltam as suas definições”**: os fixtures sem a sua definição, por modelo e modo, e por quê: não está na sua biblioteca, a sua versão não tem esse modo, ou a sua versão do modo tem outro número de canais. **“Buscar no GDTF-Share…”** abre o [GDTF-Share](fixtures.md#gdtf-share) com o modelo já escrito (precisa de internet e da sua conta), e **“Importar arquivos de fixtures…”** importa um `.qxf`, um `.gdtf` ou um `.zip`. Assim que a definição chega, o fixture a recebe e a linha dele some; salve o show para mantê-lo assim.
- **“Trazidos com o show”**: os tipos que o show traz e a sua biblioteca não tem, com a origem deles. **“Adicionar à minha biblioteca”** adiciona os marcados: os GDTF aos seus fixtures GDTF (com as imagens das rodas e o registro do GDTF-Share, para que apareçam as [revisões mais recentes](fixtures.md#revisões-mais-recentes) deles), os da Open Fixture Library à pasta dela se você a baixou, e os outros a “Meus fixtures”. Se já há outro arquivo com esse nome, o novo se chama `-2`, `-3`… Os fixtures do show continuam iguais. **“Agora não”** os deixa só no show, e este computador se lembra disso para cada tipo.
- **“Diferentes da sua biblioteca”**: os tipos que o show usa na versão dele porque a sua tem outros canais, com a diferença (por exemplo, “Modo Basic: o canal 5 é ‘Gobo’ no show e ‘Color’ na sua biblioteca”). **“Usar a da minha biblioteca”**, depois de perguntar, passa todos os fixtures dele para a sua versão, para um modo com o mesmo nome e o mesmo número de canais. Se um modo que eles usam tem outro número de canais na sua versão (por exemplo, “Modo Basic: 26 canais no show, 24 na sua biblioteca”), nenhum muda, porque o show só pode levar uma versão de cada modelo: patcheie de novo esses fixtures antes (Patch › Editar). As cenas, cues e paletas deles continuam nos mesmos números de canal: verifique que fazem o mesmo.

A cópia para o QLC+ (veja [Cuelists e QLC+](escenas.md#cuelists-e-qlc)) também salva, junto a ela, um `.qxf` de cada tipo que o QLC+ não traz.

## Fixtures sem a sua definição

Se ao abrir um show falta a definição de um fixture (não está o modelo ou o modo dele, ou esse modo tem canais diferentes dos que o show guardou), o fixture fica no seu endereço com os seus canais, esperando a sua definição. As cenas e as cues dele continuam enviando os seus valores, e ao salvar, o show guarda o fabricante, o modelo e o modo dele.

Enquanto isso, se ele tem **vários canais**, só se apaga, porque o programa não sabe o que cada canal faz (um pan, um strobo, um gobo…): o Blackout, o grand master, os masters, os faders do SHOW, o dimmer e o Blackout do mixer, o fade para preto e Parar tudo baixam todos os canais dele, e a [parada de show](directo.md#parada-de-show) os deixa em 0. Nada mais o acende: nem o programador (`@`, o fader **Dimmer** do painel Rápido, “Beam on”, “Localizar”, as paletas), nem Identificar, Destacar, o [mixer](directo.md#mixer) (Full, Flash, cor, strobo), os FX e suas macros, os Move FX, os Colour FX ou os Curve FX; os efeitos novos o deixam de fora e Programar não mostra os canais dele. Com **um só canal**, é um dimmer normal.

Quando a definição dele chega (você a importa, baixa do GDTF-Share ou da Open Fixture Library, cria nesta página, ou outro show que você importa a traz), o fixture a recebe na hora, no seu endereço, se ela tem um modo com o mesmo nome e os mesmos canais (com “(GDTF)” no modelo ou sem): os limites e as outras opções dos canais dele continuam nos mesmos canais. Se não, ele continua esperando.

Se muda uma definição que o show aberto usa (você a edita nesta página, importa de novo, atualiza), com os mesmos canais nos modos que o show usa, o show usa a nova; com outros canais, o show fica com a sua até você fechá-lo, e a salva consigo, porque as cenas dele têm valores para esses canais. O aviso diz isso.

## Criar um fixture

A página **Fixtures** é o criador de fixtures. À esquerda, **“Meus fixtures”** lista os que você criou; à direita, o editor.

1. Pressione **“Novo fixture”**, ou **“Partir da biblioteca…”** para começar a partir de uma cópia de um que já existe (ele recebe o mesmo nome com “(cópia)”).
2. Em **Fixture**, digite o **Fabricante** (por exemplo `Generic` ou a marca), o **Modelo** (`PAR 18x10W RGBWA`) e escolha o **Tipo**.
3. Adicione os **canais** (veja abaixo).
4. Prepare os **modos**.
5. Pressione **“Salvar fixture”**.

O fixture fica disponível na hora no Patch, dentro do seu fabricante. No topo aparece o estado dele: “Alterações não salvas”, “Salvo nos seus fixtures” ou “Ainda não salvo”. Se você abrir outro fixture com alterações não salvas, o programa pergunta se quer descartá-las (“Continuar editando” / “Descartar alterações”).

### Canais

Em **Canais**, o botão **“Adicionar”** oferece os canais mais comuns (dimmer, vermelho, verde, azul, branco, âmbar, UV, pan e pan fino, tilt e tilt fino, strobo, roda de cores, roda de gobos, velocidade de pan/tilt) e **“Canal personalizado”**.

Em cada canal:

- O **nome** e o **preset** dele (a lista suspensa): o preset diz o que o canal faz. Mudar de preset muda também o nome, a não ser que você tenha dado um nome próprio a ele.
- A lixeira o exclui.

Um canal **“Personalizado”** tem ainda:

- **Grupo**: a função geral dele (intensidade, cor, gobo, feixe…).
- **Cor**: em um canal de intensidade, qual cor ele é (vermelho, verde…) ou “Nenhum” para um dimmer.
- **Fino**: é o canal fino (16 bits) de outro.
- **“Faixas (N)”**: o que cada faixa de valores DMX faz, por exemplo 0-7 Fechado, 8-255 Strobo. Pressione **“Adicionar faixa”** e digite a **Descrição** dela. As faixas não podem se sobrepor. Elas são os presets que depois você verá como botões em Programar.

Os canais novos são adicionados no final do modo que estiver aberto.

### Modos

Em **Modos**, **“Adicionar”** cria um modo com todos os canais. Cada aba é um modo:

- **Nome** do modo e a lixeira para excluí-lo (sempre fica um).
- A lista é a **ordem DMX** do modo: marque os canais que ele usa e mova-os com **▲ ▼** até a posição deles. O número da esquerda é o canal DMX dele dentro do modo.
- Se o modo tem vários dimmers (canais de intensidade com **Cor** “Nenhum”), coloque primeiro o principal e chame-o de “Dimmer” ou “Master dimmer”: ele é o **Dimmer** do fixture em Programar e nos seus FX. Cada um dos outros tem o seu próprio FX, com o seu nome. Se um deles não é luz que deva subir com o dimmer, e sim o flash de um strobo, um efeito, fumaça ou um controle de lâmpada, coloque essa palavra em inglês no nome dele (“Flash”, “Strobe”, “Effect”, “Fog”, “Lamp”): assim o fader **Dimmer** do painel Rápido, `@` e **“Beam on”** não mexem nele.

### Excluir um fixture seu

Abra o fixture em “Meus fixtures” e pressione **“Excluir”**. Ele some da biblioteca na próxima inicialização. Os shows que você salvou com ele continuam trazendo-o.

Seus fixtures são salvos como arquivos `.qxf` na pasta de fixtures do usuário (em Opções › “Pasta de fixtures do usuário” › “Abrir pasta”).

## Open Fixture Library

A Open Fixture Library é uma biblioteca aberta com milhares de fixtures adicionais (licença MIT).

1. Abra **Opções** (F9).
2. Em **Biblioteca de fixtures › Open Fixture Library**, pressione **“Baixar”**. É preciso internet.
3. Espere a barra de progresso terminar (“Cancelar” a interrompe).

Ao terminar, o programa diz quantos fixtures foram baixados e quantos são novos. Depois, no mesmo lugar aparece quantos ela tem e quando foi baixada.

Para atualizá-la, pressione **“Atualizar”** (o mesmo botão). Se em Opções estiver ativado “Procurar atualizações ao iniciar”, o programa verifica uma vez por dia no GitHub se a biblioteca tem fixtures novos ou melhorados desde o seu download, avisa você e destaca o botão; “Procurar atualizações” verifica na hora. A atualização:

- adiciona os fixtures novos (eles são listados abaixo);
- altera os que melhoraram, inclusive os que já estão patcheados (se o novo modo deles não couber onde estão, eles ficam com a versão anterior até você patcheá-los de novo);
- mantém os que a biblioteca não tem mais, caso um show os use;
- não mexe nos seus fixtures nem nos da biblioteca incluída: se tiverem o mesmo fabricante e modelo, fica o seu (ou o incluído).

Um download que não pode ser lido, ou que é interrompido, não muda nada.

## GDTF-Share

O GDTF-Share é o site onde os fabricantes publicam os fixtures deles em GDTF. O programa o consulta com a sua própria conta gratuita.

Ele abre com **“GDTF-Share…”** em **Opções › Biblioteca de fixtures › Fixtures GDTF**, ou com **“Buscar no GDTF-Share…”** em **Patch › Adicionar fixtures**. Embaixo, **“gdtf-share.com”** abre o site.

### A conta

Pressione **“Entrar”** e digite seu usuário e sua senha do gdtf-share.com. Eles só são enviados ao gdtf-share.com. Se você não tem conta, **“Criar uma conta gratuita”** abre o site.

- Sem **“Lembrar neste computador”**, a senha fica só na memória, até você fechar o programa: ela é pedida uma vez por sessão.
- Com ela, a senha é salva criptografada para o seu usuário do Windows: quem usar essa conta do Windows pode entrar com ela.
- O usuário é sempre lembrado.

Com a sessão iniciada, o botão mostra seu usuário. O menu dele tem **“Sair”** (a senha salva fica para a próxima vez) e, se você a salvou, **“Esquecer a senha salva”**, que a apaga do computador. Depois de sair com a senha salva, o botão **“Entrar”** abre esse menu: **“Entrar”** e **“Esquecer a senha salva”**.

### Buscar

A lista do GDTF-Share é salva no computador e funciona sem internet. A data dela aparece em cima (“Lista de…”). Ela é baixada de novo quando tem mais de 20 horas (aberta pela [revisão da montagem](patch.md#revisar-a-montagem), não: usa a salva), ou com **“Atualizar a lista”** (as setas). Se o GDTF-Share enviar uma lista vazia, a anterior continua.

- Digite parte do fabricante ou do nome, em qualquer ordem.
- Os filtros: **“Todos”**, **“De fabricantes”** (enviados pelo próprio fabricante), **“Na minha biblioteca”** e **“Atualizações”** (os da sua biblioteca com uma revisão mais recente).
- À esquerda, os fabricantes do que você encontra e quantos fixtures cada um tem.
- Cada fixture mostra quem o enviou (**Fabricante** ou **Usuário**), a avaliação, e se está **Na biblioteca**, tem uma **Revisão mais recente** ou você o importou **De um arquivo**.
- Aparecem no máximo 400: digite mais para restringir a lista.

### Baixar e importar

Escolha um fixture: os detalhes aparecem à direita (quem o enviou, a revisão, a versão do GDTF, o tamanho e os canais de cada modo).

1. Para uma revisão anterior, escolha-a em **Revisões**.
2. Pressione **“Baixar e importar”**. Ele é baixado e convertido como com “Importar GDTF”, com uma barra de progresso. **“Cancelar”** o para. Se você baixa vários de uma vez, os que já chegaram são importados mesmo assim. O `.gdtf` original é guardado (veja “Converter de novo”, abaixo).
3. A partir de Adicionar fixtures, **“Patchear”** deixa o fixture escolhido para patchear (também um que já estava na sua biblioteca).

Se o fixture já está na sua biblioteca, o botão é **“Atualizar para esta revisão”** ou **“Baixar de novo”**. Se você tem outro envio do mesmo fixture, um aviso diz isso: o novo o substitui.

### Revisões mais recentes

Um fixture da sua biblioteca tem uma revisão mais recente quando o GDTF-Share tem uma revisão posterior do mesmo fixture. Contam os que você baixou do GDTF-Share e os importados de um arquivo cuja última revisão tem o mesmo texto que uma única revisão do GDTF-Share.

- No GDTF-Share, **“Atualizações”** os lista e **“Atualizar todos”** baixa a revisão mais recente de cada um. Os fixtures patcheados com eles a recebem.
- Em **Opções › Biblioteca de fixtures**, a linha **“Revisões mais recentes no GDTF-Share”** diz quantos são, e **“Atualizar”** abre o GDTF-Share em “Atualizações”.
- A [revisão da montagem](patch.md#revisar-a-montagem) diz quais tipos de fixture do show têm uma revisão mais recente, pela lista salva e sem internet; **“Verificar agora”**, na sua linha, pede uma lista nova ao GDTF-Share.
- Com a senha salva e **“Procurar atualizações ao iniciar”** ativado ([Opções](opciones.md#atualizações)), o programa entra sozinho uma vez por dia ao iniciar, baixa a lista e avisa se os fixtures que você baixou do GDTF-Share têm revisões mais recentes. Cada revisão é avisada uma vez. Se não conseguir, não diz nada.

### Converter de novo

O programa guarda o `.gdtf` de cada fixture que você baixa do GDTF-Share. **“Converter de novo”**, em **Opções › Biblioteca de fixtures › Fixtures baixados do GDTF-Share**, os converte outra vez com a versão do programa que você tem, sem baixá-los: assim eles recebem as melhorias de uma versão nova. Os fixtures patcheados com eles recebem a mudança. A linha aparece quando há fixtures baixados do GDTF-Share.

## Importar GDTF

GDTF é o formato aberto que os fabricantes publicam no GDTF-Share (com uma conta gratuita).

1. Baixe os `.gdtf` dos seus aparelhos do gdtf-share.com (ou o `.zip` do download múltiplo dele). Para buscá-los e baixá-los pelo programa, veja GDTF-Share, acima.
2. Em **Opções › Biblioteca de fixtures › Fixtures GDTF**, pressione **“Importar GDTF…”** e escolha os arquivos, as pastas ou o `.zip`.
3. Eles são convertidos em segundo plano, com uma barra de progresso. **“Parar”** interrompe a importação.

Ao terminar, o programa indica quantos foram convertidos e, se algum não pôde ser lido, por quê. Se o mesmo fixture já estiver em outra biblioteca, o do GDTF é adicionado como “(GDTF)” e você pode usar os dois. Importá-lo de novo o atualiza.

Um modo com vários *DMX breaks* (duas entradas DMX, ou uma parte em outro universo) vira vários modos. O primeiro break mantém o nome do modo. Cada um dos outros é outro modo, por exemplo “Standard (DMX break 2)”, só com os canais dele, a partir do endereço 1. Patcheie-o como outro fixture, no seu próprio endereço: **“Adicionar fixtures”** lembra você disso ao escolher o modo.

Os canais virtuais (sem DMX) são omitidos. Não fazem falta: um fixture RGB sem dimmer acende pelas cores dele, e o grand master as abaixa.

Alguns canais mudam de função conforme o valor de outro canal (por exemplo, a rotação do prisma só gira com o prisma em “rotação”). Neles são omitidas as funções que não fazem nada e, onde há várias, cada trecho leva os nomes delas juntos (por exemplo, “0 deg / Stop”).

Para ver essas mudanças em um fixture importado antes, importe o `.gdtf` dele novamente. Para os baixados do GDTF-Share, pressione “Converter de novo”.

## Importar arquivos de fixtures

**Opções › Importar arquivos de fixtures › “Importar…”** aceita definições `.qxf` (o formato do QLC+), arquivos `.gdtf` ou um `.zip` que os contenha. Eles são adicionados à biblioteca e o programa indica quantos são novos.

### Importar meus fixtures do QLC+

Se você criou fixtures no QLC+ neste computador, **Opções › “Importar meus fixtures do QLC+” › “Importar”** os copia para os seus fixtures.

## Formatos que não são importados

As bibliotecas de outros programas em formatos fechados ou criptografados não podem ser importadas. A maioria dos fixtures está na Open Fixture Library ou no GDTF-Share, que você pode consultar pelo programa; os que faltarem, crie-os nesta página.
