# Mapeamentos

![A página Mapeamentos](../img/mapeos.png)

**Mapeamentos** (F8) serve para controlar o show de fora: controladores **MIDI**, **OSC** a partir de outro aplicativo, uma mesa por **entrada DMX** ou o **teclado**. Um mapeamento une um controle do seu dispositivo (um pad, um fader, uma tecla…) a algo do programa (uma cena, um master, um GO…). Os mapeamentos são salvos com o show.

A página tem três abas: **“Mapeamentos”**, **“Dispositivos”** e **“Monitor”**, e os botões **“Revisar”** (a [revisão da montagem](patch.md#revisar-a-montagem)) e **“Aprender”**.

## Dispositivos

Em **“Dispositivos”** aparecem os dispositivos de entrada que o programa encontra, com o tipo (MIDI, OSC ou DMX), o nome e o universo que eles usam. Primeiro aparecem os controladores (MIDI e OSC) e os dispositivos que você já usa, em **“Controladores e dispositivos em uso”**; depois, em **“Entradas DMX: interfaces e rede”**, as demais entradas DMX, com uma linha para cada placa de rede.

1. Conecte o controlador: ele aparece sozinho (se não aparecer, pressione **“Buscar novamente”**).
2. Ative a **“Entrada”** dele.
3. Se o dispositivo tiver saída, ative **“Feedback (LEDs)”** para que o programa acenda os LEDs dele ou mova os faders motorizados dele.

Numa Akai APC (APC mini, APC mini mk2 ou APC40 mkII) ou num SMC-PAD por USB, com a entrada e o feedback ativados aparece **“Preparar”**. Ele coloca o controlador no modo que os mapeamentos usam e envia de novo todos os LEDs. Ao reconectá-lo, isso é feito sozinho; use se os LEDs não estiverem certos ou depois de mudar o modo dele.

Um dispositivo **OSC** ativado mostra embaixo **“Escuta na porta”** e **“Feedback para”**, com o IP e a porta dele. Você pode mudá-los: eles são salvos no show. Se você não mexer neles, as portas dependem do universo do dispositivo. `127.0.0.1` só chega a este computador: para enviar o feedback a um tablet ou a outro computador, ative o dispositivo com o endereço da sua placa de rede e escreva em “Feedback para” o IP do outro.

Um mapeamento de um dispositivo que não está conectado é mantido e volta a funcionar quando você conecta o dispositivo (veja [Se um controlador for desconectado](mapeos.md#se-um-controlador-for-desconectado)). Um controlador com mapeamentos que não está conectado, não está ativado ou não abre aparece como grave em [“Revisar”](patch.md#revisar-a-montagem); se só os LEDs dele saem pela saída de outro aparelho, como aviso. Desativar o dispositivo que ficou com o número dele não o tira do show: ao salvar, o controlador do show continua salvo.

A entrada de um dispositivo MIDI também traz o timecode MIDI (MTC) dele para as [cuelists “Timecode”](escenas.md#opções-da-cuelist) que o seguem. Basta ativar a **“Entrada”** dele; não é preciso nenhum mapeamento. A de Art-Net traz do mesmo modo o timecode da rede.

### A música

Abaixo dos dispositivos, **“A música (entrada de áudio)”** funciona como mais um controlador: os **graves**, os **médios**, os **agudos** e o **volume** dela movem o que você escolher. Por exemplo, os graves movem o master de um grupo, uma batida do bumbo faz o flash dos blinders e os agudos aumentam a velocidade de um FX.

1. Pressione **“Mapear”** e clique no que você quer mover.
2. Na barra de cima, ao lado de **“Ou com a música:”**, pressione **Graves**, **Médios**, **Agudos** ou **Volume**.

- Um **fader** segue o nível. Com o **mínimo** e o **máximo** dele você escolhe entre quais valores ele se move.
- Um **botão** fica pressionado enquanto o nível passa do **limiar** (a linha do medidor). Ele começa no modo **Flash**.
- **Ganho**: quanto o nível sobe. O programa já se ajusta sozinho à força com que a música chega.
- **Queda**: quanto ele demora para descer depois de uma batida.
- **“Entrada”** desliga a música para todos os mapeamentos dela: é como se ela se calasse. No SHOW ela também está na seção [Ritmo](show.md#tipos-de-seção), com **“A música move as luzes”**.

**Parar tudo** não desliga a música: a próxima batida volta a lançar o que é dela. O armar dos efeitos especiais, a parada de show, o Blackout, Parar tudo e o fade para preto não podem ser mapeados para a música. Enquanto os **efeitos especiais estão armados**, a música não pressiona nenhum botão nem move os masters, os dimmers das cenas e os faders dos playbacks e do SHOW (ficam onde estavam): só a mão os dispara. A entrada é escolhida em [Opções › Áudio](opciones.md#áudio); estes ajustes são do computador, não do show.

### Se um controlador for desconectado

Se você desconectar um controlador MIDI ativado com o programa aberto (ou o cabo se soltar, ou um hub USB ficar sem energia), a linha dele em “Dispositivos” continua, com o universo e os mapeamentos dele, e diz em laranja **“Aguardando a conexão”**. O que você estava pressionando nele é solto, como se você levantasse o dedo: um flash se apaga, um disparo de um efeito especial para e uma parada de show que você estava mantendo não chega a ser ativada (uma já ativada continua ativada). Os faders ficam onde estavam e os efeitos especiais armados continuam armados. Um aviso vermelho diz isso (“APC mini mk2 foi desconectado. O que estava pressionado foi solto; seus mapeamentos voltam sozinhos ao conectá-lo de novo.”) e, se ele tiver mapeamentos, o [piloto de saúde](directo.md#piloto-de-saúde) fica vermelho até ele voltar. Enquanto isso, nada é enviado a ele, nem a outro dispositivo no lugar dele.

Ao conectá-lo de novo, o programa o abre sozinho em um ou dois segundos e envia de novo todos os LEDs dele; uma Akai APC também volta ao seu modo: “APC mini mk2 conectado de novo: seu modo e seus LEDs, prontos”. Um fader com “Pegar o fader” que você moveu enquanto ele estava desconectado não faz nada saltar: primeiro ele tem que passar pelo seu valor. Se só a entrada dele voltar, ele funciona e diz **“LEDs: aguardando a conexão”** até a saída voltar. Os demais dispositivos MIDI não são tocados: nem ao desconectar ou conectar este, nem ao conectar ou desconectar uma interface DMX USB.

Um show aberto sem o seu controlador o aguarda: nunca usa outro dispositivo MIDI no lugar dele, avisa (“APC mini mk2 não está conectado: seus mapeamentos funcionarão quando for conectado”; se ele tiver mapeamentos e “Revisar a montagem ao abrir um show” estiver ativado, o aviso da revisão diz isso) e, ao salvá-lo, conserva o nome dele. Funciona assim que você o conectar.

Se, ao voltar, o Windows lhe der o nome de um segundo aparelho igual (“2- APC mini mk2”), o programa o usa como se fosse o dele e avisa (“APC mini mk2 conectado como “2- APC mini mk2””); o show continua salvando o nome dele. Se ele voltar com qualquer outro nome, a linha dele aguarda: pressione **“Usar outro…”** e escolha o dispositivo; o universo e todos os mapeamentos dele passam para esse dispositivo (o show muda). O botão também está nos controladores MIDI que o programa não conhece, para passar os mapeamentos deles para outro dispositivo que ainda não tenha nenhum. Dois controladores com exatamente o mesmo nome não se distinguem: se você desconectar um, o outro pode ficar com o lugar dele até ele voltar.

Um controlador conectado que não abre (outro programa o usa) aparece em vermelho, **“Não abre: talvez outro programa o esteja usando”**, com um aviso: feche esse programa e o controlador abre sozinho em alguns segundos. **“Buscar novamente”** busca os que faltam e também fecha e abre por um momento os controladores conectados e envia a eles de novo o modo e os LEDs deles, caso algum tenha parado de responder; ao voltar de uma suspensão, o programa faz isso sozinho. Um controlador novo que o show não usa aparece sozinho na lista; se for uma Akai APC ou um SMC-PAD por USB, ou se tiver mapeamentos neste show, uma barra diz isso nas páginas de montagem, **“Novo controlador MIDI: …”**, com **“Ativar”**. No SHOW, em Ao vivo e com o SHOW bloqueado não há barra, que moveria os botões sob a sua mão: uma mensagem embaixo diz isso, “Novo controlador MIDI: … · ative-o em Mapeamentos › Dispositivos”, e a barra espera nas páginas de montagem. Nunca é ativado sozinho.

> **Não testado com equipamento real:** só que o Windows vê uma APC mini mk2 desconectada e conectada de novo na mesma porta USB. Falta testar o programa com ela, outra porta USB, desconectá-la e conectá-la muito rápido, a volta da suspensão, outro programa usando-a, dois controladores iguais, a APC40 mkII e os pads MIDI por Bluetooth.

## Modo Mapear

A forma mais rápida de criar mapeamentos é o **modo Mapear** (aprender):

1. Ative a entrada do seu dispositivo em “Dispositivos”.
2. Pressione o **alvo** da barra superior (ou **“Aprender”** nesta página). Os controles que podem ser mapeados ficam marcados em **roxo**; um número no canto diz quantos mapeamentos eles já têm.
3. Clique em um controle do programa: uma cena de Ao vivo, um master, um botão do mixer, um playback…
4. A barra roxa diz “Mova um controle do seu dispositivo ou pressione uma tecla para: …”. Mova o fader, pressione o pad ou pressione uma tecla.
5. O programa avisa “Mapeado: …”. Continue com o próximo controle.
6. Pressione **“Concluído”** (ou Esc) para sair.

No modo Mapear, **Shift+clique** continua usando o controle em vez de mapeá-lo. **Esc** cancela o controle pendente; outro Esc sai do modo. O botão “Mapeamentos” da barra roxa traz você a esta página.

Um controle do programa pode ter vários mapeamentos (por exemplo, um pad de um controlador e uma tecla).

> **Dica:** ao aprender um botão de uma Akai APC ou um pad de um SMC-PAD por USB, o mapeamento já vem com os LEDs em verde enquanto roda. Se você o aprende a partir de um botão do SHOW ou de um playback, em vez do verde ele usa a cor deles (veja [As cores do SHOW nos pads](mapeos.md#as-cores-do-show-nos-pads)).

### O que pode ser mapeado

- **Barra superior**: o [piloto de saúde](directo.md#piloto-de-saúde), GO, Stop, BeatGO, grand master, Blackout, Parar tudo e “Armar efeitos”.
- **Ao vivo**: cada cena, ◀ ▶, Pausar e Liberar grupos do cabeçalho, e em cada grupo o liberar, o anterior, o próximo e o master.
- **Mixer**: em cada tira, o dimmer, o matiz, a saturação, o strobo e sua velocidade, e os botões Full, Blackout, Flash, Flash excl. e Full excl.
- **Programar**: as paletas.
- **Playbacks**: os nomes de página, ◀ ▶ de página, “Liberar tudo”, “Voltar”, o GO grande, e em cada playback o ×, o nome (selecionar), os três botões e o fader.
- **SHOW**: os botões e os faders (o fader inteiro, com todos os seus elementos), ◀ ▶ das seções de playbacks e as paletas das seções [Paletas](show.md#paletas) (sobre o grupo escolhido naquele momento).
- **A barra de abas** não: no modo Mapear ela continua mudando de página. Para abrir uma aba com um pad ou uma tecla, crie nesta página um mapeamento [“Ir para uma aba”](mapeos.md#ir-para-uma-aba), e para uma página do SHOW, um [“Página do SHOW”](mapeos.md#página-do-show).

## A lista de mapeamentos

Em **“Mapeamentos”**, cada linha mostra o controle do dispositivo, o que ele controla e o comportamento dele. Um ponto roxo indica um botão e um azul, um fader. Clique em um mapeamento para editá-lo à direita, ou pressione **“Adicionar”** para criar um vazio.

As teclas e os botões do controlador das listas de cues do QLC+ podem vir como mapeamentos, e os das suas cuelists vão para a cópia para o QLC+ (veja [Cenas](escenas.md#cuelists-e-qlc)).

## Editar um mapeamento

### Controle

- **O tipo**: **MIDI**, **OSC**, **“Entrada DMX”**, **“Teclado”** ou **“A música”** (os graves, médios, agudos ou volume dela).
- **Dispositivo**: um específico ou **“Qualquer dispositivo”**.
- **MIDI**: **CC** ou **Nota**, o número (0–127) e o **Canal** MIDI (1–16).
- **OSC**: o caminho, por exemplo `/scene/1`.
- **Entrada DMX**: o **Canal** (1–512).
- **Teclado**: a tecla, por exemplo `Q` ou `F9`.
- **“Aprender o controle”**: pressione e mova o controle do dispositivo para preencher tudo o que está acima.

### Controla

O que o mapeamento faz. Os **botões**:

| Destino | O que faz |
|---|---|
| Disparar uma cena | A cena escolhida (ou “A cena selecionada”), no grupo dela. **“Macro de FX em um grupo…”** cria uma nova com uma [macro de FX](programar.md#macros-de-fx). |
| Cena N de um grupo | A cena que está nessa posição do grupo (**Número da cena**). |
| Liberar um grupo / Próxima cena de um grupo / Cena anterior de um grupo | Em um grupo ou em “Todos os grupos”. |
| Blackout, Parar tudo, Pausar tudo, Tap tempo, No 1, BeatGO, GO, Stop | Como os botões deles (GO e Stop escolhem o modo, como na barra superior: sempre há um ligado). O LED do Tap tempo pisca no tempo do show. |
| Entrada DMX | Coloca e retira das luzes o [DMX que entra](salidas.md#misturar-o-dmx-que-entra). Apagado se o show não tem entradas. |
| Paleta | A paleta nos próprios fixtures dela ou em um grupo de fixtures, com o seu tempo de entrada e de saída. |
| Mixer: full, blackout, flash, flash exclusivo, full exclusivo, strobo | Na tira escolhida do mixer. |
| Playback: GO, voltar, pausa / voltar, flash, liberar, selecionar | Em um playback. |
| Playback: ir para uma cue | Salta para a **Cue** indicada (1 é a primeira da lista). |
| GO do playback selecionado / Voltar do playback selecionado | Como o GO grande e “Voltar” de Playbacks. |
| Página de playbacks N / próxima / anterior | Muda a página de playbacks. |
| Liberar todos os playbacks | Como “Liberar tudo”. |
| Armar os efeitos especiais | Arma ou desarma os [efeitos especiais protegidos](directo.md#efeitos-especiais-protegidos). |
| Parada de show (manter 1 s) | Mantido por um segundo, ativa ou tira a [parada de show](directo.md#parada-de-show). |
| Recuperar o que estava tocando | Durante 10 s depois de Parar tudo ou Liberar grupos (em “Todos os grupos”, não em um só), dispara de novo o que eles pararam; depois de um fechamento inesperado, também volta ao que estava tocando antes do fechamento (o seu LED acende enquanto é oferecido). |
| Fade para preto | Desce a luz no seu **Tempo** (3 s por padrão; na lista aparece “Fade para preto — 3 s”) e depois liga o Blackout. |
| Estado do ao vivo | Diz que você viu os problemas do [piloto de saúde](directo.md#piloto-de-saúde): o pad para de piscar. Não muda mais nada, e as ações das cues nunca o pressionam. |
| Ir para uma aba | Abre a página que você escolhe embaixo, também se estiver oculta na barra. Veja [Ir para uma aba](mapeos.md#ir-para-uma-aba). |
| Página do SHOW / Próxima página do SHOW / Página anterior do SHOW | O SHOW na tela nessa página, também bloqueado. Veja [Página do SHOW](mapeos.md#página-do-show). |
| Shift: ao mantê-lo, os controles fazem outra coisa | Enquanto você o mantém, os controles fazem os seus mapeamentos **“Com Shift pressionado”**. Consulte [Shift e bancos](mapeos.md#shift-e-bancos). |
| Banco: os próximos 8 grupos / Banco: as próximas 8 cenas | Os mapeamentos que seguem os bancos passam para os 8 seguintes; depois dos últimos, para os primeiros. |
| Enviar OSC / Enviar MIDI | Manda uma mensagem para outro programa, como o de vídeo. Veja [Enviar OSC e MIDI](mapeos.md#enviar-osc-e-midi). |

Os **faders**:

| Destino | O que move |
|---|---|
| Grand master | O GM. |
| Master de um grupo | O master desse grupo. |
| Velocidade ao vivo de um grupo | A velocidade ao vivo das cenas que rodam nesse grupo (×1 no meio). |
| Dimmer ao vivo de uma cena / Velocidade ao vivo de uma cena / Tamanho ao vivo de uma cena / Fase ao vivo de uma cena | Os controles deslizantes ao vivo da cena escolhida (ou “A cena selecionada”). O tamanho (0–200 %, 100 % no meio) e a fase (0–359°) são os dos FX dela. |
| BPM | O tempo. |
| Mixer: dimmer, matiz, saturação, velocidade do strobo | Na tira escolhida. |
| Fader do SHOW | Um fader do SHOW inteiro. |
| Playback: fader | O fader de um playback. |
| Velocidade das cues (todas as cuelists) | A [velocidade de todas as cuelists](playbacks.md#velocidade-das-cues): ×0,1 embaixo, ×1 no meio, ×10 em cima. |
| Tempo ao vivo de um playback / Tempo ao vivo do playback selecionado | O [tempo da cue](playbacks.md#tempo-ao-vivo) que está em fade. Como fader: no meio, o tempo com que ela começou; embaixo ×0,1 e em cima ×10. Como encoder ou com toques: 10 % a mais ou a menos por passo. |

Para os playbacks escolhe-se a **página** (“Página atual (acompanha)”, que acompanha a página que está à vista, ou uma fixa) e o número do **Playback**. Com **“Ou uma cuelist ou uma cena, onde estiver”** o mapeamento atua sobre essa cuelist ou cena em qualquer playback onde ela estiver. Em “ir para uma cue” aparece para qual cue ele leva agora (“Agora: cue 3 de Música 1”).

### A cena selecionada

Em “Disparar uma cena”, “Dimmer ao vivo de uma cena”, “Velocidade ao vivo de uma cena”, “Tamanho ao vivo de uma cena” e “Fase ao vivo de uma cena”, a lista de cenas começa com **“A cena selecionada”**. Esse mapeamento atua sobre a última cena que você tocou.

- **Selecionam uma cena**: tocá-la em Ao vivo, em um botão do SHOW, em um controlador ou no celular, e dispará-la com “Próxima cena de um grupo” ou “Cena anterior de um grupo”.
- **Não a mudam**: os faders do SHOW, os playbacks, as ações das cues nem “Testar” em Cenas.
- Ela continua selecionada quando para. Não é salva: ao abrir um show ou começar um novo não há nenhuma.
- Embaixo da lista aparece qual é agora (“Agora: Verso”). Sem nenhuma, o mapeamento não faz nada e o LED dele fica apagado.
- Um botão dispara, para ou faz flash da cena selecionada no momento em que você o toca, no grupo dela e conforme GO / Stop. O LED dele mostra o estado dessa cena.
- Em um fader absoluto, **“Pegar o fader (sem motor)”** é ativado: ao mudar de cena, o nível não salta. O fader assume quando alcança o nível da nova cena. Você pode desativá-lo.
- Em Ao vivo, a cena selecionada tem uma barra fina na borda inferior, enquanto algum mapeamento usar “A cena selecionada” ou no modo Mapear.

Exemplo: os pads da APC disparam cenas e, assim, as selecionam. Um botão giratório vai para “Velocidade ao vivo de uma cena” › “A cena selecionada”. Ele muda a velocidade da última cena que você tocou.

### Ir para uma aba

**“Ir para uma aba”** abre uma página do programa com um pad, uma tecla, OSC ou uma entrada DMX, também se estiver oculta na [barra de abas](index.md#a-barra-de-abas). Escolha a aba embaixo de **Controla**. Assim qualquer aba pode ter uma tecla, também as que não têm tecla F, como o [Monitor](monitor.md). E uma fileira de pads de uma APC pode virar uma barra de abas.

- Age ao pressionar e não tem **Comportamento**.
- Nunca pede a senha: se a tela dessa página está bloqueada, a página não muda e um aviso diz isso.
- Não faz nada com o SHOW bloqueado nem com um diálogo ou um menu abertos: nenhuma página muda atrás deles.
- No modo Mapear, com um controle pendente, pressionar o pad o aprende e não muda de página.
- Seu LED acende **“Na tela”** enquanto essa página está à vista e **“Outra página”** se não.
- Não pode ser levado ao SHOW nem pressionado pelo celular ou por uma cue: o celular nunca muda a página deste computador.
- Um mapeamento para uma aba que esta versão não tem (de um show feito com uma versão mais nova) é guardado como está e não faz nada: a lista mostra “(não está nesta versão)” e “Revisar” o conta entre os mapeamentos que não fazem mais nada.

Não foi testado nos controladores.

### Página do SHOW

**“Página do SHOW”** põe o SHOW na tela na página que você escolhe embaixo de **Controla**. **“Próxima página do SHOW”** e **“Página anterior do SHOW”** vão para a página ao lado da que o SHOW tem agora. Assim uma fileira de pads muda as páginas do SHOW sem tocar na tela, também no quiosque.

- Age ao pressionar e não tem **Comportamento**.
- Funciona também com o SHOW bloqueado (o quiosque), sem desbloqueá-lo, e nunca pede a senha.
- Não faz nada com um diálogo ou um menu abertos. Depois da última página, “próxima” não faz nada, e antes da primeira, “anterior” também não: não dá a volta.
- Segue a sua página mesmo se você a mover ou renomear. Se você a apagar, a lista mostra “página apagada”, ele não faz nada e “Revisar” o conta entre os mapeamentos que não fazem mais nada.
- No modo Mapear, com um controle pendente, pressionar o pad o aprende e não muda de página.
- Seu LED: em “Página do SHOW”, **“Na tela”** enquanto o SHOW está à vista nessa página e **“Outra página”** se não; em “próxima” e “anterior”, aceso enquanto há uma página para onde ir.
- Não pode ser levado ao SHOW nem pressionado pelo celular ou por uma cue.

Não foi testado nos controladores.

### Enviar OSC e MIDI

**“Enviar OSC”** e **“Enviar MIDI”** mandam uma mensagem para outro programa, como o de vídeo ou o de som, junto com as luzes. Podem enviá-las um controle mapeado, um botão do SHOW, uma cue nas ações ao começar dela e uma cena quando começa ou quando para (em Ao vivo, nas propriedades dela, **“Mensagens…”**).

- **OSC**: o **endereço** (por exemplo, `/camada1/clip2`), o **valor**, e o **IP** e a **porta** do outro programa. No valor, `1` é um número inteiro, `0.5` um decimal e qualquer outra coisa um texto; vazio, a mensagem vai sem valor. O IP `127.0.0.1` é este mesmo computador.
- **MIDI**: o **dispositivo**, a **mensagem** (nota, controle ou program change), o **canal**, o **número** e o **valor**. O dispositivo precisa da entrada e do feedback dele ativados em **Dispositivos**. Uma nota se solta sozinha em seguida.
- **“Enviar agora”** a manda, para testar.

Um controle ou um botão envia quando você o pressiona; ao soltá-lo não envia nada. As mensagens de uma cena são salvas no show, mas não são copiadas quando você a duplica. Ao recuperar o que estava tocando, as mensagens de início são enviadas de novo; ao atualizar uma cena que está tocando, não.

### Enviar o tempo do show

Um dispositivo MIDI pode receber o BPM do show como **relógio MIDI**: assim o programa de vídeo ou uma bateria eletrônica vão junto com as luzes. Em **Dispositivos**, ative a entrada, o feedback e **“Enviar o tempo”** dele. Isso é salvo no show. Os controladores que o programa conhece não têm essa opção.

- Para outro programa deste computador é preciso uma porta MIDI virtual. Nesse programa, escolha a porta como relógio de entrada.
- Ao ativá-lo, ele recebe um “Start” no primeiro tempo do compasso seguinte. **“No 1”** envia outro nesse momento.
- Se você usa o **Tap**, o relógio chega ao pulso novo em um par de tempos, sem saltos.

Não foi testado com um programa de vídeo.

### Shift e bancos

Com **Shift**, um pad ou um fader pode fazer duas coisas. Mapeie um botão do controlador para “Shift: ao mantê-lo, os controles fazem outra coisa”. Enquanto você o mantém:

- Os controles que têm um mapeamento **“Com Shift pressionado”** fazem só esse. Os outros continuam iguais.
- Os LEDs deles mostram o que fazem agora, e os faders com “Pegar o fader” têm que alcançar de novo o seu nível.
- Ao soltar um pad, solta-se o que ele pressionou, mesmo que você tenha soltado Shift antes.

Para aprender um mapeamento com Shift, mantenha Shift e mova o controle: na lista ele aparece como “Shift + …”. Há um só Shift para todos os controladores.

Os **bancos** vão além dos 8 primeiros grupos e cenas. Cada toque em “Banco: os próximos 8 grupos” ou “Banco: as próximas 8 cenas” passa para o banco seguinte, e um aviso diz qual está visível. Mudam os mapeamentos com **“Segue os bancos”**: no segundo banco, o do grupo 1 é do 9 e o da cena 3, da 11. Onde não há grupo ou cena, o pad se apaga.

Não foi testado nos controladores.

### Comportamento

Nos **botões**:

- **“Alternar: cada toque liga / desliga”**: cada toque liga ou desliga. Em uma cena, ele se chama **“Pressionar: conforme GO / Stop”**: ele a dispara ou a para conforme GO e Stop da barra superior.
- **“Flash: enquanto pressionado”**.
- **“Só ligar”** / **“Só desligar”**.

Os botões de playback atuam ao pressionar, exceto o flash, e não têm esta opção.

Em **“Armar os efeitos especiais”**, “Alternar: cada toque liga / desliga” arma ou desarma, “Só ligar” arma, “Só desligar” desarma e “Flash: enquanto pressionado” os deixa armados enquanto você o mantém. **“Parada de show”**, **“Recuperar o que estava tocando”** e **“Fade para preto”** não têm esta opção: a parada de show conta quanto tempo você mantém e quando solta (se a mensagem de soltar se perder, ela muda mesmo assim depois do segundo, e na vez seguinte funciona como sempre); os outros dois atuam ao pressionar. As ações das cues nunca armam os efeitos, nem ativam a parada de show, nem recuperam, nem fazem um fade para preto.

O flash de um playback usa o ataque e a queda desse playback (veja [Propriedades de um playback](playbacks.md#propriedades-de-um-playback)). Com “Ou uma cuelist ou uma cena, onde estiver”, usa os do primeiro playback que a tem; se ela não está em nenhum playback, é na hora. Com “Alternar”, um toque durante a queda o faz subir de novo.

Nos **faders**:

- **“Absoluto: segue o fader”**.
- **“Incremental: um passo por toque”** (para botões que sobem ou descem).
- **“Relativo: encoder sem fim”** e **“Relativo: encoder, 1 sobe e 127 desce”** (encoders sem fim).
- **“De”** … **“a”**: a faixa, de 0 a 100 %. **“Inverter”** a inverte.
- **“Passo %”** e **“Em loop”** (incremental e relativo).
- **“Pegar o fader (sem motor)”** (absoluto): o fader do controlador só move o nível depois de alcançá-lo, sem saltos. Com um fader motorizado não é necessário. No fader A/B de um playback, o primeiro valor que chega só diz onde ele está; depois, o fader do controlador tem que alcançar o da tela.

### Feedback

Com MIDI ou OSC, **“Feedback”** faz o programa **acender o botão do dispositivo** ou **mover o fader motorizado dele**. Só é enviado o que muda.

Um fader motorizado (absoluto) não se move enquanto você o move. O programa espera até que você o deixe parado por 0,4 s e só o corrige se o destino dele ficou em outro valor, por exemplo porque outra coisa o mudou. Enquanto você não o toca, a tela, outra página de playbacks ou outro controle o movem na hora. Os encoders e os botões não esperam.

Para os LEDs dos botões MIDI:

1. Em **“LEDs de”**, escolha **“Qualquer controlador (números)”** ou o seu controlador: **Akai APC mini**, **Akai APC mini mk2**, **Akai APC40 mkII** ou **SMC-PAD**.
2. Para **“Ligado”**, **“Desligado”**, **“Em pausa”** e, nas cenas, **“Em fade”**, escolha a cor nas amostras (em uma APC) ou digite o valor (0–127) para qualquer outro controlador.
3. Nos pads RGB, escolha também como eles acendem: **“Fraco”**, **“Máximo”**, **“Pulsando”** ou **“Piscando”** na APC mini mk2 e no SMC-PAD, e **“Fixo”**, **“Pulsando”** ou **“Piscando”** na APC40 mkII. Pulsando ou piscando, o pad alterna entre a cor e apagado. Sem escolher nada, “Ligado” acende em **“Máximo”** (**“Fixo”** na APC40 mkII), “Desligado” em **“Fraco”** (**“Fixo”** na APC40 mkII) e “Em fade” em **“Pulsando”**.

**“Em fade”** (em “Disparar uma cena” e “Cena N de um grupo”): ative **“Cor própria durante o fade”** e o botão mostra essa cor enquanto a cena entra com o fade dela e enquanto sai com o seu. Em uma cuelist, mostra enquanto a cue dela faz o fade. Sem ela, ao entrar o botão fica como “Ligado” e ao sair como “Desligado”. Uma cena em pausa ou esperando fica como “Em pausa”.

Ao aprender um pad de uma Akai APC: **“Armar os efeitos especiais”** acende em vermelho enquanto estão armados e fica apagado senão (vermelho a 100 % na APC mini mk2); **“Parada de show”**, em vermelho enquanto está ativa e em vermelho piscando enquanto você a mantém; **“Recuperar o que estava tocando”**, em amarelo enquanto é possível (pulsando na APC mini mk2 e na APC40 mkII); **“Fade para preto”** acende durante o fade. Os botões de um só LED acendem como sempre (a parada de show pisca enquanto você a mantém). Não foi testado nos controladores.

**“Estado do ao vivo”** tem quatro estados: **“Erro novo”**, **“Tudo certo”**, **“Aviso”** e **“Erro visto”** (este, sempre com a sua cor: não tem interruptor). Ao aprendê-lo em um pad de uma APC mini mk2 ou de uma APC40 mkII: magenta piscando com um erro novo, magenta com um erro visto, laranja só com avisos e apagado com tudo certo (um pad verde aceso é “tocando” nos modelos). Em um pad de uma das duas feito à mão (escolhendo-o em **“Controla”**, também em um pad que controlava outra coisa), sem escolher nada, “Erro novo” acende em **“Piscando”** e “Erro visto” em **“Máximo”** (**“Fixo”** na APC40 mkII) com a cor de “Erro novo” (ou a de “Em fade”, se ele a trazia de uma cena) se você não escolher outra; o que você escolher nas linhas dele prevalece. Um pad que controlava outra coisa fica com as suas cores e com o jeito de acender de “Aviso”, a menos que assim ele fique igual a “Erro novo” ou a “Erro visto”: nesse caso “Aviso” passa para **“Pulsando”**; se ele era verde, escolha outras cores, porque verde aceso é “tocando”. A APC mini de primeira geração não tem mais cores: vermelho piscando com um erro novo, vermelho com um visto e amarelo piscando com avisos; deixe-o longe do pad de “Armar os efeitos especiais”. Em um pad da APC mini de primeira geração feito à mão, piscar é só mais uma amostra (as marcadas com “~”, como “Vermelho, piscando”), e em outro controlador, só mais um número: cada estado acende com a amostra ou o número que tiver, e “Erro visto”, sem um próprio, como “Erro novo”. Pressioná-lo vale como “entendido”: os problemas de agora, também os avisos, ficam vistos e o pad para de piscar; um novo o faz piscar de novo. O pad de um controlador desconectado não pode mostrar nada. Não foi testado nos controladores.

Os LEDs do controlador se apagam ao fechar o programa, ao apagar um mapeamento ou movê-lo para outro controle, ao abrir outro show ou ao desativar o dispositivo ou o feedback dele.

### As cores do SHOW nos pads

Um pad RGB de uma Akai APC (APC mini mk2 ou APC40 mkII) que você aprende a partir de um **botão do SHOW** acende com a cor desse botão: no máximo enquanto toca, fraco enquanto está desligado (na APC40 mkII, um tom mais escuro da mesma cor) e pulsando em pausa. Se você muda a cor do botão, o pad muda junto, e se você move o botão dentro da seção dele, o pad o acompanha. Um botão em **“Flash: enquanto pressionado”** dá um pad em flash. A APC mini de primeira geração só tem verde, vermelho e amarelo: o pad pega a mais parecida e se apaga quando nada toca; com um botão azul, ciano, violeta, branco ou cinza, ele fica com as próprias cores. Um botão sem cor própria dá ao pad o azul que tem no tema “Escuro” e no celular, mesmo que você use outro tema.

Os pads que você aprende a partir dos botões de um **playback** (GO, Pausa/Voltar, Flash) usam a cor do playback: a dele ou, se não tiver, a do tipo de cena dele. Eles acompanham o playback que está nessa posição: se você muda de página de playbacks, usam a cor do playback da nova página; com a posição vazia, ficam como estavam.

No editor do mapeamento, **“Cor do LED”** diz de onde ela vem (“Do botão do SHOW: Vermelho · Principal”):

- **“Procurar no SHOW”**: os botões do SHOW que fazem o mesmo que o mapeamento, com a cor deles. Escolha um e o pad usa a cor dele.
- **“Cores próprias”**: tira o vínculo. O pad fica com as cores que tem e você pode escolhê-las nas amostras.
- **“Desligado”**: **“A sua cor, fraca”** ou **“Escuro”**.

Se o botão dele não está mais lá (por exemplo, você apagou a seção dele), o pad usa a cor do botão que faz o mesmo em outro lugar do SHOW; se houver vários de cores diferentes, fica com as que tinha até você escolher um. Parar tudo, tap e BeatGO não têm estado: o pad deles acende fraco e fica no máximo enquanto você o mantém pressionado. Os pads de **“Armar os efeitos especiais”**, **“Parada de show”**, **“Recuperar o que estava tocando”**, **“Fade para preto”** e **“Estado do ao vivo”** ficam sempre com as próprias cores; os botões de um só LED e as teclas não têm cor.

Para os pads de um controlador que já tem mapeamentos (por exemplo, de “Mapear tudo”), abra **“Mapear tudo”** na linha dele em “Dispositivos” e escolha **“Usar as cores do SHOW”**. Cada pad que faz o mesmo que um botão do SHOW usa a cor dele, e os botões de um playback sem botão no SHOW, a do playback. Um aviso diz quantos pads pegaram uma cor e quantos fazem o mesmo que botões de várias cores: nesses, escolha um com “Procurar no SHOW”. Os pads que já usam uma cor não mudam.

Na lista de mapeamentos, um quadrado mostra a cor com que cada pad acende, com um elo se for a de um botão do SHOW ou de um playback. O vínculo é salvo com o show.

> **Não testado com equipamento real:** o quanto as cores dos pads se parecem com as da tela, se o fraco se distingue bem do apagado, os tons escuros da APC40 mkII e os tempos das mensagens MIDI. As cores vêm da tabela de cores de cada controlador.

### Duplicar e excluir

**“Duplicar”** cria uma cópia do mapeamento (útil para outro dispositivo ou canal) e **“Excluir”** o apaga. Antes ele pergunta. Na lista, **↑** e **↓** passam de um mapeamento a outro, **Del** exclui o selecionado e **“Buscar…”** a filtra.

## Teclado

Os mapeamentos de teclado funcionam em qualquer página e têm preferência sobre os atalhos do programa que usem a mesma tecla. Eles não disparam enquanto você digita em um campo de texto (em Programar, enquanto a linha de comando tem o teclado) nem com Ctrl ou Alt pressionados. Os botões do SHOW têm também sua própria tecla, que funciona só na página Show (veja [Show](show.md#opções-de-um-botão)). A tecla **Pause** é a da [parada de show](directo.md#parada-de-show) (pressionada duas vezes) e não pode ser aprendida. Se um show já tinha um mapeamento em Pause, Pause continua fazendo o desse mapeamento e não a parada de show, que continua com um botão do SHOW, um pad ou o celular: ao abri-lo um aviso diz isso uma vez (“Este show tem a tecla Pause mapeada: …”), a linha dele aparece em laranja (“Tecla PAUSE (em vez da parada de show)”) e o editor avisa embaixo da tecla. Exclua-o ou dê outra tecla a ele para ter a parada de show em Pause. Um mapeamento de teclado para “Parada de show” em outra tecla é mantido por 1 s, como um pad (em um notebook sem Pause); se o programa perde o teclado enquanto você a mantém (outra janela, um aviso do Windows), ela é solta e nada muda.

## Modelos para Akai APC

**“Mapear tudo”** atribui de uma vez um controlador inteiro. Ele fica em cada dispositivo MIDI da aba “Dispositivos”:

1. Pressione **“Mapear tudo”** no seu controlador.
2. Escolha o modelo:
   - **“Akai APC mini → Grupos”** / **“Akai APC mini mk2 → Grupos”**
   - **“Akai APC mini → Playbacks”** / **“Akai APC mini mk2 → Playbacks”**
   - **“Akai APC40 mkII → Playbacks”**
   - **“SMC-PAD → Grupos”** (veja [O SMC-PAD por USB](mapeos.md#o-smc-pad-por-usb))
3. Leia o que cada controle faz e pressione **“Mapear”**. Os mapeamentos que esse dispositivo tinha são substituídos; se a entrada dele estava desligada, ela é ativada.

**→ Grupos** (APC mini e mk2): cada coluna de pads dispara as cenas de um grupo (verde: rodando; amarelo: pronta; apagado: não há cena). Os faders são os masters dos grupos e o último, o grand master. Os botões abaixo dos pads liberam os grupos; os da direita são banco de grupos, banco de cenas, pausa, tap, BeatGO, anterior, próxima e flash. Com Shift pressionado, cada pad faz o flash da sua cena, cada fader é a velocidade do seu grupo, e o primeiro botão da direita é blackout e o último, parar tudo. Os faders pegam o nível.

**→ Playbacks** (APC mini e mk2): cada coluna é um playback 1-8 da página de playbacks atual: o fader dele (pega o nível) e, de baixo para cima, GO, Pausa/Voltar, Flash e as 5 primeiras cues dele (a cue 1 no topo). O botão abaixo dos pads o libera. O último fader é o grand master; os botões da direita são página anterior e próxima, GO e Voltar do playback selecionado, blackout (com Shift), tap, BeatGO e parar tudo (com Shift). Se o fader de um playback estiver em A/B (veja [O fader](playbacks.md#o-fader)), cada percurso do fader da APC é um GO cujo fade você faz à mão.

**→ Playbacks** (APC40 mkII): cada faixa é um playback 1-8 da página atual: o fader dele, GO no botão da faixa, Pausa/Voltar no S, Flash no botão de armar gravação, selecionar e liberar, e as 5 primeiras cues dele nos clipes (verde: rodando; verde pulsando: a próxima; azul fraco: as outras). Os botões de cena vão para as páginas 1-5, os de banco mudam a página e o grupo, e Play e Record são GO e Voltar do playback selecionado. Os knobs de device são os faders dos playbacks 9-16 e os knobs de faixa, os masters dos primeiros grupos.

A APC mini mk2 entra sozinha no modo Session, e a APC40 mkII no modo Ableton: quando o programa inicia, quando você abre um show, quando ativa o feedback dela, quando você a conecta de novo e com “Mapear tudo”. Nos modos Nota ou Bateria, os pads da mk2 não chegam aos mapeamentos.

> **Dica:** depois de “Mapear tudo”, cada controle aparece como um mapeamento normal na lista: você pode mudar qualquer um, ou apagá-lo, sem mexer nos outros.

**Os seus modelos:** no mesmo menu, **“Salvar os mapeamentos dele como modelo…”** salva em um arquivo `.dtcmap` os mapeamentos do controlador, com as cores dos LEDs. **“Com um modelo meu…”** aplica o modelo a qualquer controlador, neste show ou em outro, e substitui os mapeamentos desse dispositivo. Cada controle vai para o que nesse show tem o mesmo nome (a sua cena, o seu grupo, a sua paleta ou a sua página do SHOW); os playbacks vão pela página e pelo número. O que não estiver fica sem fazer nada, e um aviso diz quantas coisas faltam. Os mapeamentos de faders do SHOW só passam entre shows com as mesmas páginas, como duas versões do mesmo show. Use-o em um controlador do mesmo modelo: cada modelo tem as suas notas e as suas cores.

## O SMC-PAD por USB

O **SMC-PAD** (16 pads coloridos, 8 botões giratórios e 5 botões) recebe as cores do programa **conectado por USB**: ative-o em “Dispositivos” com o nome dele, **SMC-PAD** (as outras portas, “MIDIIN2 (SMC-PAD)” e “MIDIIN3 (SMC-PAD)”, não são necessárias). Os pads têm as mesmas cores dos da APC mini mk2 e acendem das mesmas formas, também com as [cores do SHOW](mapeos.md#as-cores-do-show-nos-pads). Os botões giratórios e os botões podem ser mapeados, mas não têm luz.

- **Por Bluetooth** ele é mapeado do mesmo jeito, mas os pads não recebem cores. Se você já o tinha mapeado por Bluetooth, conecte-o por USB e, na linha da porta Bluetooth dele, pressione **“Usar outro…”** e escolha **SMC-PAD**: todos os mapeamentos passam para o USB, já com cores.
- **“Mapear tudo” › “SMC-PAD → Grupos”**: cada coluna de pads dispara as 4 primeiras cenas de um grupo, de cima para baixo (verde: rodando; amarelo: pronta; apagado: não há cena): os grupos 1-4 com PAD BANK aceso e os 5-8 com ele apagado. Os botões giratórios são os masters dos grupos e pegam o nível. ◀ muda o banco de grupos, ▶ o de cenas, play é BeatGO, stop é parar tudo e gravar é Shift. Com Shift pressionado, os pads disparam as cenas 5-8, os botões giratórios são a velocidade dos grupos, play é tap e stop é blackout.
- **Com PAD BANK apagado**, as notas dos pads mudam com a oitava do aparelho. O modelo usa a que ele tem ao ser conectado.
- **Enquanto você pressiona um pad**, o aparelho muda a luz dele por conta própria; ao soltar, volta a cor do programa.
- **As cores próprias dele não se perdem**: o programa não salva nada na memória dele. Elas voltam ao desativá-lo, ao desligar o feedback, ao fechar o programa e ao desconectá-lo.

> **Não testado com equipamento real:** em um SMC-PAD real foram vistas as cores, os brilhos e a pulsação, com um teste à parte. Falta usá-lo com o programa em um show, durante horas e com outra versão do aparelho.

## Monitor

**“Monitor”** mostra as **mensagens de entrada e saída**: a hora, **IN** ou **OUT**, o dispositivo (ou “Teclado”), a mensagem e o valor dela. Mova um controle de um dispositivo ativado para ver o que ele envia. **“Limpar”** esvazia a lista. O mesmo monitor, com a mesma lista, está na página [Monitor](monitor.md#entradas), junto com a saída DMX e o que está tocando.

O Monitor mostra como **OUT** as mudanças de modo que o programa envia: “SysEx · modo Session” na APC mini mk2 e “SysEx · modo Ableton” na APC40 mkII.

A luz verde do alvo, na barra superior, pisca a cada mensagem que chega.

## Alt+clique

Fora do modo Mapear, **Alt+clique** em um controle que pode ser mapeado o leva para o SHOW: veja [Show](show.md#levar-qualquer-controle-para-o-show).
