# Controle remoto

O **controle remoto** mostra as páginas do [SHOW](show.md) no navegador de um celular ou de um tablet conectados à mesma rede Wi-Fi que o computador. Não é preciso instalar nada: funciona nos dois sentidos, então o que você toca no celular muda no computador e o que muda no computador aparece no celular.

## Ativá-lo

1. No computador, abra **Opções** (F9) › **Controle remoto**.
2. Ative **“Controle remoto ativado”**.
3. Se quiser, digite um **PIN**. Sem PIN, qualquer pessoa na rede pode usá-lo.
4. Embaixo aparecem os **endereços** do computador (por exemplo `http://192.168.1.20:8800/`), um para cada rede a que ele está conectado, com o nome da rede na frente. O Wi-Fi vem primeiro. O botão de copiar coloca o endereço na área de transferência. Se o computador tiver **nome na rede**, o primeiro é o do nome, por exemplo `http://dmxtotalcontrol.local:8800/` (mais abaixo).

## Conectar o celular ou o tablet

1. Conecte o celular à **mesma rede Wi-Fi** que o computador.
2. Abra o navegador e digite um dos endereços, ou escaneie o código QR (mais abaixo).
3. Se houver PIN, digite-o e pressione **OK**. Ele é pedido uma só vez em cada dispositivo.

Em Opções aparece quantos dispositivos estão conectados.

> **Dica:** adicione a página à tela inicial do celular: ela abre como um aplicativo, com o ícone do programa.

> **Dica:** se o celular não conecta, verifique se os dois estão na mesma rede e se o firewall do Windows permite que o DMX Total Control use a rede. Se outro programa usa a porta, altere-a em Opções (o aviso aparece em vermelho).

> **Dica:** na primeira vez que você ativa o controle remoto, o Windows pergunta se o DMX Total Control pode usar a rede. Permita nas redes **privadas**. Se o Windows tiver o Wi-Fi como rede **pública**, o celular não chega ao computador: mude-a para privada nas configurações de rede do Windows.

> **Dica:** se o Wi-Fi do local não deixa os dispositivos se verem, ative no computador o **hotspot móvel** do Windows e conecte o celular a ele. O remoto fica sempre em `http://192.168.137.1:8800/`.

## Escanear o código QR

Com o controle remoto ativado, embaixo dos endereços aparece um **código QR**. Com ele, o remoto abre sem digitar nada:

1. Conecte o celular ou o tablet à **mesma rede Wi-Fi** que o computador.
2. Aponte a câmera para o código.
3. Toque no link que aparece.

- O código leva o endereço que tem a borda colorida: no início, o primeiro endereço numérico, que funciona em todos os celulares. Para usar outro, clique na linha dele ou no botão de código QR dele.
- Se houver PIN, o código também o leva: o celular entra sem pedi-lo. O PIN não fica na barra de endereços do navegador.
- Por isso, com PIN, qualquer pessoa que tirar uma foto do código pode entrar.
- **“Maior”** mostra o código em tamanho grande, para escaneá-lo a alguns metros.
- No tema **Noite** o código fica mais suave, para não ofuscar.

## Perfis: um PIN para cada pessoa

Em Opções › Controle remoto, **“Adicionar um perfil”** cria outro PIN que abre só uma parte do remoto: o diretor de palco vê o temporizador e o que está tocando, quem cuida dos efeitos tem a sua página e o seu armar, e o PIN de cima continua abrindo tudo.

- **Páginas:** escolha quais páginas do SHOW ele recebe, ou **“Todas as páginas”**. **“Playbacks”** é a página de playbacks do remoto.
- **“Tocar”:** desativado, o celular vê as suas páginas, mas não pode mudar nada.
- **“Blackout, parada de show e “Recuperar””** e **“Armar os efeitos especiais”:** os botões da barra do remoto. Sem eles, não aparecem, e o computador também não os aceita desse celular.
- **“Afinar as luzes”:** adiciona a página [“Afinar”](remoto.md#afinar-do-palco). Precisa também de “Tocar”.
- Os perfis são salvos neste computador, não no show. As páginas vão pelo **nome**, então um perfil serve para todos os shows que tenham uma página com o mesmo nome. Se você mudar o nome de uma página, o perfil deixa de vê-la.
- Com o PIN de cima vazio e algum perfil com PIN, o remoto pede um PIN e só entram os perfis.
- Um perfil sem PIN, ou com um que outro já usa, não deixa ninguém entrar: ele avisa embaixo.
- Se você mudar um perfil, os celulares que o usam mudam na hora. Se mudar o PIN dele, eles saem.
- Embaixo dos endereços você pode escolher para quem é o **código QR**: ele leva o PIN desse perfil.

> **Importante:** um botão do SHOW faz no celular o mesmo que no computador. Se uma página do perfil tiver um botão de Blackout ou de armar, esse botão funciona mesmo que o perfil não tenha a permissão.

## Encontrá-lo pelo nome

O roteador pode dar outro endereço ao computador de um dia para o outro. O nome não muda: com o controle remoto ativado, o celular abre `http://dmxtotalcontrol.local:8800/` mesmo que o endereço seja outro. Assim, o ícone da tela inicial continua funcionando.

Se você abrir o remoto com o código QR ou com um endereço numérico, o celular verifica em segundo plano se chega ao computador pelo nome. Se chegar, ele passa sozinho para `http://dmxtotalcontrol.local:8800/`, na mesma página e sem pedir o PIN. Adicione o ícone à tela inicial depois dessa mudança: a barra de endereços já mostra o nome.

- Em Opções, o endereço **“Pelo nome”** vem primeiro na lista.
- O nome é alterado em **Nome na rede**. Aceita letras, números e hifens; as maiúsculas viram minúsculas e os espaços viram hifens. Vazio, não há nome.
- Funciona no iPhone e no iPad, e em celulares com Android 12 ou posterior. Nos mais antigos, use um endereço numérico ou o código QR.
- Não funciona se o celular estiver com uma VPN ativada ou usando os dados móveis.
- Se o celular não chegar pelo nome, fica no endereço numérico sem avisar.
- Se depois o nome parar de responder, o celular volta ao endereço numérico, desde que esse endereço responda.
- Se outro computador da rede já usa o nome (por exemplo, outro DMX Total Control), este fica com o seguinte, `dmxtotalcontrol-2`, e Opções o indica embaixo do nome.
- Se a porta de rede 5353 não estiver disponível, ou se outros computadores já usam o nome e do `-2` ao `-9`, aparece um aviso em vermelho. Os endereços numéricos continuam funcionando.

## O que aparece

No topo fica a barra do remoto:

- O **nome do show** e as **abas** das páginas do SHOW. O celular lembra a última página que você abriu. Em um celular estreito o nome fica mais curto, e só some se as abas não tiverem espaço (em um show com efeitos especiais, cujo botão de armar fica na barra).
- O **estado do computador** (um triângulo com um número): só quando o [piloto de saúde](directo.md#piloto-de-saúde) vê algo, em laranja (avisos) ou em vermelho (erros), com quantos problemas há; pisca três vezes com um erro novo. Um toque mostra a lista “Estado do computador”, com a hora e um texto curto de cada problema (sem números nem endereços; os cinco primeiros, e quantos mais há), e “Corrija no computador.”; um toque fora a fecha. Enquanto tudo vai bem não aparece.
- Um **ponto** que indica se há conexão com o computador.
- **BO**: blackout.
- **Armar** (com uma chama): só se o show tem efeitos especiais protegidos; em vermelho, “ARMADOS”, com os efeitos armados. Em um celular na vertical (480 px de largura ou menos) mostra só a chama.
- A **mão**: a [parada de show](directo.md#parada-de-show). Mantenha-a pressionada por um segundo (uma faixa se enche); em vermelho enquanto está ativa.
- O botão de **tela cheia**.

Embaixo, a página com suas seções, como no computador:

- **Botões**: são pressionados com o dedo, também os de flash (enquanto o dedo está em cima). Eles se iluminam quando estão ativos.
- **Faders**: são arrastados; os que têm botão **Flash** o têm embaixo.
- **Dials e rodas**: movem-se arrastando o dedo para cima e para baixo. Os faders e os dials seguem a mesma [faixa](show.md#faders) que no computador e mostram o valor real.
- **Grupos**: as cenas deles como botões e o master.
- **Playbacks**: as tiras com o nome, a cue que roda e a próxima, **GO**, **Voltar**, o fader e **Flash**. Um fader A/B mostra “A/B” e quanto o seu fade já andou, com a borda tracejada. As seções que acompanham a página atual têm ◀ ▶ para mudá-la.
- **Roda de cores** e **grade XY**, com os botões **Liberar** e **Centro**.
- **Paletas**: os grupos em cima e as paletas por classe. Um toque aplica ou tira a paleta no grupo escolhido, e **Tirar todas** tira todas. O grupo escolhido é o mesmo no computador e nos celulares.
- **Relógio**, **Ritmo** (**GO**, **Stop** e **BeatGO**; os botões de cenas com passos, cuelists ou FX em “BPM do show” têm dentro a barra do ritmo), **notas**, **rodando agora** e **imagem**.
- **Temporizador**: é o mesmo do computador, com **Iniciar** / **Pausar** e **Zerar**. Se você o inicia no celular, ele conta também no computador. Se você o pausa no computador, ele para em todos os celulares. Na contagem regressiva fica laranja no último minuto e vermelho ao chegar a zero.
- **Níveis DMX**: os 512 canais do universo escolhido, como no computador: quanto maior o valor, mais a célula brilha. O celular os recebe cerca de 8 vezes por segundo, só enquanto essa página está na tela.
- **Mixer ao vivo**: as mesmas tiras do [mixer](directo.md#mixer) do computador, uma ao lado da outra: “Todos os fixtures” e uma para cada grupo de fixtures. Se não couberem, deslize-as para o lado. Cada tira tem o dimmer, **Full**, **Blackout**, **Matiz**, **Saturação**, **Redefinir cor**, **Strobo** com sua velocidade, **Flash**, **Flash excl.** e **Full excl.**
  - **Flash** e **Flash excl.** funcionam enquanto o dedo está em cima. Eles são soltos se o celular perde a conexão, é bloqueado ou você muda de aplicativo.
  - Ao soltá-los, eles se apagam, mesmo que estivessem fixos no computador (Ctrl+clique).
  - A borda da tira fica laranja com um flash ou um full, e vermelha com blackout.
  - O que você muda no celular muda no computador, e vice-versa.

Se algum playback tiver algo atribuído, o remoto adiciona uma página **“Playbacks”** com as tiras da página de playbacks atual.

O remoto usa o mesmo [tema](opciones.md#geral) que o programa e aparece no idioma do celular se for espanhol, português, francês, italiano ou alemão (se não, em inglês).

## Afinar do palco

Uma página do celular para mover as luzes enquanto você está no palco. Ative-a em **Opções › Controle remoto › “Página para afinar as luzes”**, ou no perfil de quem afina. O remoto a adiciona no final, com o nome **“Afinar”**:

1. Escreva o **número** de um fixture e pressione **OK**, ou toque em um **grupo**.
2. Com **◀** e **▶** você passa ao anterior e ao seguinte: um a um dentro do grupo ou, com um só fixture, pelo número. **“Todos”** volta ao grupo inteiro.
3. **“Destacar”** o deixa branco e no máximo, para encontrá-lo.
4. Arraste o ponto da **grade** para movê-lo. Com **“Fino”**, o dedo o move de onde está e dez vezes mais devagar. **“Centro”** o leva ao centro.
5. Nas barras estão o zoom, o foco, a íris, o gobo e o que mais dá forma ao feixe, se o fixture tiver. **−** e **+** vão passo a passo; em uma roda, de gobo em gobo.
6. Toque em uma **paleta de posição** para levar as luzes até lá. Corrija a posição e mantenha por um segundo **“Mantenha para atualizar”**: a paleta guarda a nova.

- É a **mesma seleção** e o mesmo programador que em Programar: o que você faz no celular aparece no computador, e vice-versa. Duas pessoas afinando ao mesmo tempo movem as mesmas luzes.
- O que você move fica no programador até pressionar **“Liberar”** ou gravar no computador. “Liberar” solta tudo o que o programador tem desses fixtures, também a cor ou o dimmer definidos no computador.
- Atualizar uma paleta muda todas as cenas que a usam, e não pode ser desfeito.
- Funciona mesmo com Programar bloqueado com senha no computador: a permissão é esta opção ou o perfil.
- Se Programar está em Cego, as luzes não se movem, e a página avisa.
- Os efeitos especiais protegidos não podem ser movidos daqui.

## Segurança no celular

- **Armar**: um toque pede o contrário do que o celular mostra, então uma mensagem que chega atrasada ou duas vezes nunca arma o que acabou de ser desarmado. Armados, uma barra vermelha **“EFEITOS ARMADOS”** diz o que dispara e tem **“Desarmar”** (veja [Efeitos especiais protegidos](directo.md#efeitos-especiais-protegidos)).
- **Parada de show**: a mão da barra, ou um botão “Parada de show” do SHOW, mantidos por um segundo. Ativa, uma barra vermelha **“PARADA DE SHOW”** com **“Mantenha para tirar”**. Um celular que se desconecta enquanto a mantém a solta sem mudar nada, e dois celulares ao mesmo tempo contam como um só toque (veja [Parada de show](directo.md#parada-de-show)).
- **Recuperar o que estava tocando**: depois de Parar tudo, uma barra azul com **“Recuperar”** e uma faixa de 10 s (um toque no seu primeiro meio segundo não conta). Depois de um fechamento inesperado, a mesma barra diz “Antes do fechamento: voltar ao que estava tocando”: mantenha pressionado por 1 s **“Mantenha para voltar”** (veja [Após um fechamento inesperado](directo.md#após-um-fechamento-inesperado)).
- Essas barras ficam sob a barra do remoto, e a página fica mais curta. Os botões do SHOW “Armar efeitos”, “Parada de show”, “Recuperar” e “Fade para preto” funcionam a partir do celular e acendem também nele.

> **Não testado com equipamento real:** o remoto não foi testado em um celular real em um wifi com quedas; só o lado do computador e a página em um navegador.

## Se a conexão cair

Se o celular perde a conexão, aparece “Sem conexão com o DMX Total Control. Tentando de novo…” e ele se reconecta sozinho. O que o dedo estava pressionando (um flash, um botão) é solto no computador, para que nada fique ligado. Uma parada de show que estava sendo mantida também é solta, sem mudar nada.
