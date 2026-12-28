# Manual do DMX Total Control

DMX Total Control é um programa livre para controlar iluminação DMX a partir de um computador com Windows. Ele foi pensado para o ao vivo: você dispara cenas por grupos, programa rápido com o programador, opera cuelists com GO nos playbacks e, se quiser, monta sua própria tela touch (o SHOW) e a usa também pelo celular.

Com o DMX Total Control você pode:

- Patchear os fixtures da sua montagem com uma biblioteca de milhares de definições, mais a Open Fixture Library, o GDTF-Share, a importação de GDTF e seus próprios fixtures.
- Dar dimmer, cor, posição, gobos e qualquer outro canal aos fixtures selecionados, com paletas, FX e uma linha de comando.
- Gravar cenas estáticas, passos, FX, super cenas com linha do tempo e áudio, e cuelists com tracking.
- Dispará-las na página Ao vivo por grupos, nos Playbacks com GO ou a partir do seu SHOW.
- Enviar DMX por interfaces DMX USB, Art-Net ou sACN, e controlar tudo por MIDI, OSC, entrada DMX ou o teclado.
- Revisar a montagem antes do show: saídas, rede, controladores, fixtures sem a sua definição, o plano e mais, com um clique até onde se conserta.

Os shows são salvos em arquivos `.qxw`, o mesmo formato que o QLC+ usa, então você pode abrir shows feitos com o QLC+. O QLC+ não lê cuelists: para levá-las ao QLC+, salve uma cópia para o QLC+ (veja [Cenas](escenas.md#cuelists-e-qlc)). Se o programa já estiver aberto e você abrir um show pelo Explorador de Arquivos (clique duplo no arquivo), ele abre nessa mesma janela, que vem para a frente (antes pergunta pelas alterações não salvas). Se ele ainda estiver abrindo, espera até uns 30 s; se até lá não responder, avisa você numa mensagem e não abre um segundo programa: nunca há dois ao mesmo tempo enviando para a mesma interface. Se não conseguir gravar na pasta de dados dele, a mensagem diz isso.

## Como abrir este manual

Pressione **F12** ou o botão **“?”** da barra superior. O manual abre no lado direito da janela, na página que explica a página em que você está: se você está em Programar, ele abre em [Programar](programar.md). Os links levam a outras páginas do manual; no painel você pode voltar à página anterior ou a este “Índice”. Ele também abre em Opções › Ajuda › **“Abrir o manual”**.

## O guia e os shows de exemplo

- **O guia de primeiros passos**: um cartão no canto inferior direito que leva você pelas páginas em cinco passos (os fixtures, um visual, uma cena, Ao vivo e os playbacks). Ele aparece na primeira vez que você abre o programa; depois, em Opções › Ajuda › **“Iniciar o guia”**. As páginas podem ser usadas enquanto ele está aberto. Veja [Primeiros passos](primeros-pasos.md).
- **Os shows de exemplo**: shows prontos para abrir e testar. Ficam na seta **▾** ao lado de “Abrir”, em **“Exemplos”**:
  - **Primeros pasos** (primeiros passos): o show de prática do guia, com 4 PAR, 2 moving heads e o grupo “Mis escenas” vazio.
  - **Bolo pequeño** (um show pequeno): PAR na frente e atrás, strobos e máquina de fumaça. Cores, efeitos e gerais em três grupos, e uma página de SHOW feita com eles.
  - **Concierto con cabezas móviles** (concerto com moving heads): paletas de cor e de posição, um círculo em espelho e uma música como cuelist nos playbacks.
  - **Sala con playbacks** (casa de shows com playbacks): uma cuelist por música na primeira página de playbacks e um SHOW com esses playbacks.

Os exemplos abrem como qualquer show: se você salvar alterações, use “Salvar como…” para deixar o exemplo como estava.

## A janela do programa

A janela tem três partes: a barra superior, a barra lateral com as páginas e a página que você está usando.

### As páginas

| Página | Tecla | Para que serve |
|---|---|---|
| Ao vivo | F1 | Disparar as cenas por grupos e usar o mixer |
| Show | F2 | Sua tela de show: botões, faders, dials, grupos, relógio… |
| Playbacks | F10 | Faders com GO, pausa e flash para cuelists e cenas |
| Programar | F3 | Selecionar fixtures, dar valores a eles, FX e paletas, e gravar |
| Cenas | F4 | Criar e editar cenas, efeitos, super cenas e cuelists |
| Patch | F5 | Os fixtures da montagem, seus endereços, grupos e plano 2D |
| Fixtures | F6 | Criar suas próprias definições de fixtures |
| Saídas | F7 | Universos e interfaces DMX |
| Mapeamentos | F8 | Controladores MIDI, OSC, entrada DMX e teclado |
| Monitor | — | O que sai por DMX, o que entra e o que está tocando |
| Plano | — | O plano de Programar em página inteira, com os grupos |
| Opções | F9 | Ajustes do programa, biblioteca de fixtures e atualizações |

**F11** coloca a janela em tela cheia ou a devolve ao seu tamanho. Se uma página está bloqueada, ela tem um cadeado na barra lateral e, ao abri-la, a senha é pedida, se houver (veja [Opções](opciones.md#show-e-bloqueio)).

Na parte de baixo da barra lateral ficam a versão do programa e a **CPU** que ele usa (“CPU 12 %”, de todos os núcleos do computador juntos). A partir de 70 % ela fica laranja e, a partir de 90 %, vermelha: a saída pode perder o ritmo. Feche outros programas ou pare alguns efeitos. Com o mouse em cima, ela diz também quanto usa o computador inteiro. O [piloto de saúde](directo.md#piloto-de-saúde) avisa quando a CPU continua alta ou os quadros chegam atrasados, também com o SHOW bloqueado, quando a barra lateral não aparece.

### A barra de abas

As abas da barra lateral podem ser ordenadas e ocultadas em cada computador. Clique com o botão direito na barra, ou mantenha uma aba pressionada, para abrir o menu: **Ocultar**, **Mover para cima**, **Mover para baixo**, as **Abas ocultas** (para abrir uma sem colocá-la na barra), **Adicionar aba**, **Personalizar a barra…** e **Redefinir a barra** (as abas como quando o programa foi instalado). **Personalizar a barra** (também em [Opções](opciones.md#geral)) mostra todas as páginas em ordem, cada uma com suas setas e o interruptor **Na barra**. As mudanças aparecem na hora e são salvas neste computador, não no show. As abas só mudam de ordem com as setas ou com Mover para cima e Mover para baixo, nunca arrastando.

- **Opções** nunca é ocultada: é o caminho de volta para esta lista.
- Ocultar não é bloquear: uma página oculta continua abrindo com sua tecla F, um link de “Revisar” ou um mapeamento [“Ir para uma aba”](mapeos.md#ir-para-uma-aba), e o que está mapeado continua funcionando. Enquanto está na tela, sua aba aparece atenuada no fim da barra, e o menu dela tem **Voltar para a barra**. Para protegê-la, bloqueie a tela dela.
- **Páginas do SHOW na barra**: uma página do [SHOW](show.md#páginas) pode ter sua própria aba. Fixe-a com o botão direito no nome dela › **“Fixar na barra de abas”**, ou em **Adicionar aba › Páginas do SHOW**. As abas delas ficam juntas no fim, depois das abas do programa, e são salvas com o show, não neste computador: assim as abas de sempre não mudam de lugar de um show para outro. **Mover para cima** e **Mover para baixo** as ordenam entre si; **Tirar da barra** tira a aba, e a página continua no SHOW. Em **Personalizar a barra** elas aparecem à parte, sob “Páginas do SHOW”.
- A aba **Show** (e **F2**) abre o SHOW em uma página que não está fixada: a que está à vista, ou a última delas que você viu (se todas estão fixadas, o SHOW como está). Enquanto uma página fixada está à vista, acende a aba dela, não a do Show.
- **Adicionar aba › Nova página do SHOW** cria uma página, fixa-a na barra e a abre: **“Página em branco”** (para montá-la no modo de edição), **“Diretor de cena”** (o relógio, uma contagem regressiva, notas e o que está tocando), **“Efeitos especiais”** (armá-los, a parada de show e o fade para preto, e um botão de flash para cada cena que dispara um efeito protegido), **“Mixer”** (o mixer ao vivo, o grand master e os masters dos grupos) ou **“Paletas”** (as paletas em botões grandes com os grupos de fixtures em cima, para aplicá-las e tirá-las ao vivo; veja [Paletas](show.md#paletas)).
- Com a Configuração bloqueada, mudar a barra (ocultar, adicionar, mover, personalizar ou redefinir) pede a senha. Fixar, tirar ou mover uma página do SHOW, ou criar uma, muda o show: pede a senha também com a Edição do SHOW bloqueada.
- **Ctrl+1** a **Ctrl+9** abrem da primeira à nona aba da barra, na ordem dela, também as das páginas do SHOW. As teclas F abrem sempre sua página, esteja onde estiver a aba.
- Se as abas não cabem, a barra rola com a roda do mouse ou com o dedo. Quando ela se move sozinha (você abriu uma página com uma tecla, um link ou um mapeamento, ou as abas mudaram), ignora os toques por meio segundo.
- As páginas novas que uma atualização trouxer chegam ocultas, marcadas “Nova” no menu e em Personalizar a barra, como o [Monitor](monitor.md) e o [Plano](programar.md).

### A barra superior

![A barra superior com o piloto de saúde: tudo certo, e um erro](../img/piloto.png)

Da esquerda para a direita:

- **O piloto de saúde**: o ícone do programa leva um ponto verde enquanto tudo vai bem. Se algo falha, o nome do programa é trocado pelo que está acontecendo, em laranja (um aviso) ou sobre fundo vermelho (um erro), também com o SHOW bloqueado. Clique para ver a lista e abrir a página onde se resolve (veja [Piloto de saúde](directo.md#piloto-de-saúde)).
- **O show**: o nome dele. Um ponto **●** na frente avisa que há alterações não salvas; se o salvamento automático estiver ativo, também aparece a hora da última cópia de recuperação (“cópia de recuperação…”). Com a [segunda cópia](opciones.md#segunda-cópia), **“· sem segunda cópia”** em laranja diz que o último Salvar ainda não está na sua pasta (o pendrive não está conectado); o piloto também diz isso.
- **Arquivo**: “Novo show (Ctrl+N)”, “Abrir (Ctrl+O)”, a seta **▾** com os shows recentes, as versões anteriores do show, as cópias de recuperação e os “Exemplos”, “Salvar (Ctrl+S)” e “Salvar como…” (Ctrl+Shift+S).
- **O cubo**: o [visualizador 3D](opciones.md#visualizador-3d), só se estiver neste computador (com o SHOW bloqueado não aparece). Abre-o com este show e envia a ele a saída DMX; conectado, fica destacado.
- **Ritmo**: **“GO”** e **“Stop”** mudam o que os botões das cenas fazem (na página Ao vivo, no SHOW, nos mapeamentos e no celular). Com **GO** ligado, tocar uma cena a dispara e os toques seguintes marcam o ritmo dela, sem nunca pará-la; com **Stop** ligado, tocar uma cena a para. Sempre há um dos dois ligado, e o programa inicia em **GO** ([Ao vivo](directo.md#ritmo-de-uma-cena-com-passos)). Cada botão de uma cena com passos, de uma cuelist ou de um FX em “BPM do show” que está rodando (na página Ao vivo, no SHOW, nos playbacks e no celular) tem dentro uma **barra dividida em duas** que acende um lado e depois o outro a cada passo (em um FX, a cada batida): assim você vê o ritmo de cada uma. Depois, **“BeatGO”** (próxima divisão das cenas comandadas pelo BeatGO, também com a tecla G) e **“Pulso”**, que escuta a entrada de áudio do computador (escolhida em [Opções](opciones.md#áudio)): cada pico que passa a linha do medidor avança as cenas comandadas pelo Pulso. Arraste a linha do medidor para mudar o limiar. O tempo do show, o dos FX e das cenas em modo BPM, é alterado com um fader ou um dial de BPM do [SHOW](show.md) ou com os [mapeamentos](mapeos.md).
- **O cadeado**: bloqueia telas para que nada mude por engano (veja [Opções](opciones.md#show-e-bloqueio)).
- **O escudo**: o [Modo show](directo.md#modo-show). Ligado (laranja), fechar o programa ou abrir outro show pede para manter um botão pressionado.
- **O alvo**: o modo Mapear, para atribuir controles MIDI, OSC ou teclas (veja [Mapeamentos](mapeos.md#modo-mapear)). A luz verde dele pisca a cada mensagem que chega.
- **“N rodando”**: quantas cenas e efeitos estão rodando.
- **GM**: o grand master. Abaixo de 100 % ele fica laranja. Com fixtures protegidos dele, uma **âncora** ao lado (veja [Masters](directo.md#masters)).
- **“Armar efeitos”**: só se o show tem efeitos especiais protegidos (CO2, chamas, faíscas, confete). Arma-os ou desarma-os; a seta **▾** dele mostra os últimos disparos (veja [Ao vivo](directo.md#efeitos-especiais-protegidos)).
- **“Blackout”** (Ctrl+B): leva tudo ao preto enquanto está ligado. Também desarma os efeitos especiais.
- **“Parar tudo”** (Esc): para tudo o que está rodando. O programador não é limpo. As cenas que um fader do SHOW levantado segura continuam: só descer esse fader as para. Também desarma os efeitos especiais, e durante 10 s é possível [recuperar o que estava tocando](directo.md#recuperar-o-que-estava-tocando).
- **“?”**: abre este manual (F12).

Em uma janela estreita ou uma tela pequena, a barra fica compacta: o nome do show é cortado (e o que o piloto de saúde diz, que com o SHOW bloqueado ocupa também o lugar dos botões de arquivo: com o mouse em cima se lê inteiro), “Salvar como…” vira um ícone, “N rodando” fica só no número e, nas mais estreitas, “Blackout” e “Parar tudo” ficam só com o ícone (com efeitos especiais no show, também “Armar efeitos”, abaixo de 1450 px de largura). Passe o mouse sobre um ícone para ver o que ele é. Se tudo parecer pequeno ou grande, mude o **Tamanho da interface** em [Opções](opciones.md#geral).

Ao fechar o programa, ou ao abrir ou criar outro show, se houver alterações não salvas aparece a pergunta “Salvar as alterações?” com “Cancelar”, “Não salvar” e “Salvar”; com o [Modo show](directo.md#modo-show) ligado, antes é preciso manter um botão pressionado. Ao fechar, o programa desarma os efeitos especiais, solta os canais estacionados, para todas as cenas, os playbacks e o programador, e deixa as saídas enviarem o palco em repouso: muitos aparelhos ficam com o último sinal que receberam.

Se o show que você abre usa arquivos que não estão lá (os sons, vídeos ou imagens dele; por exemplo, um show trazido de outro computador), um aviso mostra a lista. O show funciona sem eles. Com **“Procurar em uma pasta…”** você escolhe a pasta onde eles estão: são procurados pelo nome, também nas subpastas, e o show passa a usá-los (salve-o para mantê-lo assim).

As definições dos fixtures viajam dentro do show: um show trazido de outro computador tem os seus fixtures mesmo que a sua biblioteca não os tenha. Se falta alguma (um show salvo com uma versão anterior ou com o QLC+), um aviso diz isso ao abrir o show (o da [revisão da montagem](patch.md#revisar-a-montagem), se são de vários canais), e no Patch a etiqueta **“Faltam definições”** os mostra (veja [Fixtures](fixtures.md#os-fixtures-viajam-com-o-show)).

> **Dica:** se o programa fechou de forma inesperada, ao abri-lo de novo ele diz como fechou e oferece **“Voltar ao que estava tocando”** e as alterações não salvas; o palco fica em repouso até você escolher (veja [Após um fechamento inesperado](directo.md#após-um-fechamento-inesperado)).

## Como este manual está organizado

Comece por **Primeiros passos** se é a primeira vez. As outras páginas explicam cada página do programa e podem ser lidas em qualquer ordem.

1. [Primeiros passos](primeros-pasos.md): uma primeira sessão completa, do patch até salvar o show.
2. [Ao vivo](directo.md): grupos, exclusivo ou mistura, crossfade, masters, liberações, flash, mixer e a segurança durante o show (Modo show, efeitos especiais protegidos, parada de show, recuperar o que estava tocando e fade para preto).
3. [Show](show.md): a tela touch, suas seções, botões, faders, dials, roda de cores, grade XY, edição e bloqueio.
4. [Playbacks](playbacks.md): páginas de playbacks, GO, Pausa/Voltar, Flash, níveis, gravar em um playback e controladores APC.
5. [Programar](programar.md): seleção, grupos, plano 2D, dimmer, cor, posição, features, faders, paletas, FX, leque, cego, destacar e localizar, linha de comando, gravar e atualizar.
6. [Cenas](escenas.md): todos os tipos de cena, super cenas, cuelists com tracking, pastas, importar e exportar.
7. [Patch](patch.md): adicionar fixtures, endereços, universos, números, grupos de fixtures, plano 2D, limites, matrizes de LED, importar de outro show, efeitos especiais protegidos, estacionar canais e revisar a montagem.
8. [Fixtures](fixtures.md): a biblioteca, os fixtures que viajam com o show, o criador de fixtures, a Open Fixture Library, o GDTF-Share, GDTF e seus fixtures.
9. [Saídas](salidas.md): universos, interfaces DMX USB, Art-Net e sACN, e o monitor de níveis DMX.
10. [Mapeamentos](mapeos.md): MIDI, OSC, entrada DMX e teclado, o modo Mapear e os modelos para Akai APC e SMC-PAD.
11. [Monitor](monitor.md): os níveis DMX de saída com os nomes dos fixtures e os canais estacionados, o que está tocando e o que entra dos controladores.
12. [Opções](opciones.md): idioma, tema, tamanho, inicialização, bloqueio, segurança durante o show, salvamento automático e fechamentos inesperados, versões e segunda cópia, prioridades, controle remoto, biblioteca, atualizações.
13. [Controle remoto](remoto.md): o SHOW no celular ou no tablet.
14. [Atalhos de teclado](atajos.md): todas as teclas e combinações.

## Palavras que você verá com frequência

- **Fixture**: cada aparelho de luz patcheado (um PAR, um moving head, uma fita de LED…).
- **Universo**: 512 canais DMX. Cada universo sai por uma interface.
- **Programador**: onde você dá valores aos fixtures selecionados. O que está no programador manda sobre tudo até você limpá-lo.
- **Cena**: o que você grava para reproduzir depois. Há vários tipos: estática, passos, FX, super cena, cuelist… (veja [Cenas](escenas.md)).
- **Grupo**: uma coluna de cenas na página Ao vivo. Em um grupo exclusivo só uma cena roda por vez.
- **Grupo de fixtures**: um conjunto de fixtures para selecioná-los de uma vez (são criados no [Patch](patch.md#grupos-de-fixtures)).
- **Cuelist**: uma lista de cues que avançam com GO. Cada cue guarda só o que muda.
- **Playback**: um fader com seus botões (GO, Pausa/Voltar, Flash) que reproduz uma cuelist ou uma cena.
- **Paleta**: um valor guardado (uma cor, uma posição…) que as cenas seguem por referência: se você muda a paleta, mudam as cenas que a usam.
- **Prioridade**: de 0 a 10. Se duas cenas controlam o mesmo canal, vence a de maior prioridade.
- **SHOW**: a tela de operação que você monta.
- **Efeito especial protegido**: uma máquina de CO2, de chamas, de faíscas ou de confete que só dispara com os efeitos armados (veja [Ao vivo](directo.md#efeitos-especiais-protegidos)).
- **Estacionar**: deixar canais com um valor fixo na saída, acima de todo o resto (veja [Patch](patch.md#estacionar-canais)).
