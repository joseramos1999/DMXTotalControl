# Monitor

**Monitor** reúne em uma página o que sai por DMX, o que está tocando e o que entra dos controladores, para ter tudo à vista durante o show. Serve só para olhar: nada nesta página muda o show nem o que sai.

## Como abrir

O Monitor não tem tecla F. Como chegou com uma atualização, ele fica fora da [barra de abas](index.md#a-barra-de-abas), marcado “Nova” no menu dela e em **Personalizar a barra**:

- **Abas ocultas › Monitor** o abre sem colocá-lo na barra.
- **Adicionar aba › Monitor**, ou o interruptor **Na barra** dele em Personalizar a barra, o coloca na barra, antes de Opções.
- **Ctrl+1** … **Ctrl+9** o abrem se ele estiver entre as nove primeiras abas da barra. Colocado na barra de sempre, ele é a décima aba: suba-o se quiser uma dessas teclas.
- Um mapeamento [“Ir para uma aba”](mapeos.md#ir-para-uma-aba) (de uma tecla, um pad ou OSC) o abre mesmo fora da barra, e em [Opções](opciones.md#geral) ele pode ser a **Página ao iniciar**.

Ele nunca é bloqueado, porque não muda nada: abre também com a Configuração bloqueada. Com o SHOW bloqueado (veja [Tela cheia e bloqueio](show.md#tela-cheia-e-bloqueio)) ele não aparece: só fica o SHOW.

Ele só lê enquanto você o vê: em outra página, com o SHOW bloqueado ou com a janela minimizada, não lê nada e não custa nada ao computador.

## Saída DMX

Os 512 canais de um universo tal como saem do programa, como em [“Níveis DMX”](salidas.md#níveis-dmx) de Saídas: escolha o **Universo** na lista suspensa e, se quiser, **“Mostrar em %”**. Só o universo que você vê é lido, então com muitos universos custa o mesmo que com um. O Monitor escolhe o universo dele independentemente de Saídas, e essa escolha não é salva.

**“Nomes dos fixtures”** já vem ligado: o nome de cada fixture aparece em uma faixa acima dos canais dele, uma vez em cada linha (se um fixture continua na linha seguinte, leva o nome nas duas), com um traço onde ele começa. Passe o mouse sobre um canal para ver o fixture dele e o que diz a marca.

As marcas são as de Níveis DMX: um **cadeado** em um canal [estacionado](patch.md#estacionar-canais), um **escudo** em um [efeito especial protegido](directo.md#efeitos-especiais-protegidos) e uma **mão vermelha** no que a [parada de show](directo.md#parada-de-show) põe. Enquanto houver alguma, a legenda aparece embaixo dos canais: “Estacionado”, “Efeito especial protegido” e “Parada de show”.

## O que está tocando

Uma linha para cada cena que toca por conta própria: as mesmas que **“Parar tudo”** para (veja [Pausar, liberar e parar](directo.md#pausar-liberar-e-parar)), e também as que um fader do SHOW segura. As que tocam dentro de outra (os passos de uma cena com passos, as faixas de uma super cena) não aparecem: aparece a que as leva. O programador também não aparece. A lista é atualizada quatro vezes por segundo.

Cada linha tem a cor e o ícone do tipo dela, o nome e, embaixo, o tipo (seguido de “Em pausa”, se estiver em pausa) e de onde vem: “Grupo …” (o grupo onde toca), “Playback”, “Fader do SHOW” (um fader do SHOW levantado a segura) ou “Flash” (enquanto um flash é mantido); e em uma cuelist, a cue que está em cena e o nome dela (“Cue 2 · Refrão”). À direita, o nível dela: o do playback ou do fader, o master do grupo e o dimmer da cena, antes do grand master.

As linhas não têm botões: para parar algo, use “Parar tudo”, o grupo ou o playback. Sem nada tocando, a lista diz “Nada está rodando”.

## Entradas

É o mesmo monitor da aba [“Monitor” de Mapeamentos](mapeos.md#monitor): a hora, **IN** ou **OUT**, o dispositivo (ou “Teclado”), a mensagem e o valor dela, as mais novas em cima. **“Limpar”** esvazia a lista aqui e em Mapeamentos. Aqui ele aparece também com a Configuração bloqueada. Com muitas mensagens seguidas, a lista é atualizada dez vezes por segundo; em uma janela estreita, a hora aparece sem milissegundos.

> **Não testado com equipamento real:** quanta CPU o Monitor usa na tela com a saída DMX USB rodando e com muitos universos Art-Net ou sACN, e as entradas com muitas mensagens seguidas de um controlador ou de uma mesa DMX.
