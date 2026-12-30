# Opções

![A página Opções](../img/opciones.png)

**Opções** (F9) reúne os ajustes do programa. À esquerda ficam os ajustes gerais, a inicialização, o bloqueio, a segurança durante o show, o salvamento automático e os fechamentos inesperados, as versões e a segunda cópia, a reprodução e o áudio; à direita, o controle remoto, a biblioteca de fixtures, as atualizações, a ajuda e “Sobre”. Os botões no topo levam a cada seção.

Os ajustes desta página são do computador, não do show: valem para todos os shows que você abrir. Só a parada de show (em [Segurança durante o show](opciones.md#parada-de-show)) é salva com o show.

## Geral

- **Idioma**: “Idioma do sistema”, Español, English, Português, Français, Italiano ou Deutsch. É aplicado na próxima vez que o programa iniciar.
- **Tema**: **Escuro**, **Claro**, **Alto contraste** ou **Noite (atenuado)**. Muda na hora. Claro, para salas iluminadas; Alto contraste, para ler de longe; Noite, muito escuro e em vermelho, para uma cabine no escuro sem ofuscar você. O [controle remoto](remoto.md) segue o mesmo tema.
- **Tamanho da interface**: de 80 % a 150 %, menor para notebooks pequenos e maior para telas touch. É aplicado na próxima vez que o programa iniciar.
- **Abrir o último show ao iniciar**.
- **Página ao iniciar**: a página que abre ao iniciar, uma das abas ou **A última que usei**. Depois de um fechamento inesperado abre sempre Ao vivo, e também se a tela dessa página estiver bloqueada (ao iniciar a senha nunca é pedida). Não conta se o SHOW abre em tela cheia ao iniciar.
- **Barra de abas**: **Personalizar…** escolhe quais abas ficam na barra lateral e em que ordem, neste computador. Veja [A barra de abas](index.md#a-barra-de-abas).
- **Revisar a montagem ao abrir um show** (ligado): alguns segundos depois de abrir um show, se a [revisão da montagem](patch.md#revisar-a-montagem) encontra algo grave, uma barra diz isso nas páginas de montagem (no SHOW, em Ao vivo e com o SHOW bloqueado, uma mensagem). Desligado, não avisa e os fixtures sem a sua definição são avisados à parte (os de um canal, sempre à parte); “Revisar” continua contando.

> **Dica:** o tema Claro funciona melhor em ensaios de dia ou ao ar livre; Alto contraste, quando há muita luz em volta da tela.

## SHOW e bloqueio

- **Abrir o SHOW em tela cheia ao iniciar**: para instalações e quiosques. O programa inicia na página Show em tela cheia.
- **…e bloqueado**: além disso, inicia bloqueado: só o SHOW, sem navegação. Para sair, mantenha pressionado o botão do cadeado (com a senha, se houver). Veja [Show](show.md#tela-cheia-e-bloqueio).
- **Bloquear telas**: **“Bloquear…”** / **“Desbloquear…”**. É o mesmo que o cadeado da barra superior.

### Bloquear telas

O bloqueio evita que algo mude por engano durante o show. A página Ao vivo e o SHOW continuam funcionando, e os playbacks continuam rodando.

1. Pressione o **cadeado** da barra superior (ou “Bloquear…” aqui).
2. Escolha o que bloquear:
   - **Configuração**: Patch, Fixtures, Saídas, Mapeamentos e Opções. Também não é possível abrir nem criar outro show.
   - **Programação**: Programar e Cenas. Em Playbacks não é possível gravar, atualizar nem atribuir.
   - **Edição do SHOW**: as páginas do SHOW são usadas, não alteradas.
3. Se quiser, digite uma **senha** (é opcional).
4. Pressione **“Bloquear”**.

As páginas bloqueadas têm um cadeado na barra lateral. Ao abrir uma, a senha é pedida (se houver) e tudo é desbloqueado. Para desbloquear, pressione o cadeado da barra superior. **“Remover a senha”** fica na mesma janela, ao bloquear.

## Segurança durante o show

O que protege o show durante o ao vivo (veja [Segurança durante o show](directo.md#segurança-durante-o-show)):

- **Manter o computador acordado** (ligado por padrão): enquanto o programa está aberto, o Windows não suspende o computador nem desliga a tela. Ao fechar o programa, ou ao desligar esta opção, o Windows volta a fazer isso como sempre. Nada muda na configuração do Windows.
- **Modo show** (desligado por padrão): fechar o programa ou abrir outro show pede para manter um botão pressionado. Bloquear o SHOW o liga; desbloqueá-lo não o desliga. O escudo da barra superior também o liga e o desliga (veja [Modo show](directo.md#modo-show)).
- **Parar tudo com fade**: de 0 a 5 s (0 por padrão: na hora, como sempre). As funções descem nesse tempo; Esc duas vezes, na hora. Durante 10 segundos, Ctrl+Z recupera o que parou (veja [Parar tudo com fade](directo.md#parar-tudo-com-fade)).
- **Desarmar os efeitos sem uso após**: de 0 a 120 minutos sem disparos (10 por padrão; 0, “Nunca”). Nunca enquanto um dispara (veja [Efeitos especiais protegidos](directo.md#efeitos-especiais-protegidos)).
- **Funcionando na bateria** e **A suspensão seletiva de USB está ligada** só aparecem quando acontece. A primeira diz quanta bateria resta; a segunda tem **“Como desligá-la”**, que abre a seção [Suspensão seletiva de USB](opciones.md#suspensão-seletiva-de-usb), mais abaixo.

### Parada de show

O que a [parada de show](directo.md#parada-de-show) ilumina e em que nível. Isto sim é salvo com o show, na seção do DMX Total Control (o QLC+ não lê isso).

- **Fixtures**: **“Todas as luzes”** (padrão) ou **“Estes grupos…”**, que abre a lista dos grupos de fixtures do show para marcá-los (“Grupos que a parada de show ilumina”). Sem nenhum marcado, todas as luzes. Um grupo excluído sai sozinho da lista. Dos grupos escolhidos só as luzes se iluminam: a fumaça, os hazers, os strobos e os lasers deles, nunca.
- **Nível**: de 0 a 100 % (100 por padrão).

Iluminam-se os moving heads, os scanners, os PARs e washes, as barras de LED, os blinders e os dimmers. Um dimmer genérico (Generic › Generic Dimmer) só quando o nome diz que é uma luz (PAR, FRESNEL, DIMMER, BLINDER, REFLETOR, LUZ, SPOT, CONTRA, LATERAL, PC, PÚBLICO…) ou o ícone dele no plano é o de uma luz. Os que se chamam VIDEO, TRIGGER, DISPARADOR, RELÉ, MOTOR, KABUKI… ficam como estão, também dentro de um grupo escolhido; um PIRO… é um efeito especial protegido e se apaga. Para iluminar um deles, dê a ele um ícone de luz em Patch › “Aparência” › “Ícone”. Os dimmers da biblioteca se iluminam como sempre.

<a id="usb-selective-suspend"></a>

### Suspensão seletiva de USB

O Windows pode suspender uma porta USB que parece ociosa para economizar energia, e com ela a interface DMX: a saída para no meio do show. É uma configuração do plano de energia do Windows. O programa só a lê ao iniciar (e avisa com uma barra azul e nesta página): nunca a muda. Para desligá-la:

1. Abra o **Painel de Controle** › **Hardware e Sons** › **Opções de Energia**.
2. Ao lado do plano que você usa, clique em **“Alterar configurações do plano”** e depois em **“Alterar configurações de energia avançadas”**.
3. Abra **“Configurações de USB”** › **“Configuração de suspensão seletiva de USB”** e escolha **“Desabilitado”** em **“Na bateria”** e em **“Conectado”** (sem bateria, há só um valor).
4. Clique em **“OK”**.

Se a interface continuar parando, abra o **Gerenciador de Dispositivos** e, nas propriedades de cada **“Hub raiz USB”**, na aba **“Gerenciamento de Energia”**, desmarque **“Permitir que o computador desligue o dispositivo para economizar energia”**. Os nomes podem mudar um pouco conforme a versão do Windows.

> **Não testado com equipamento real:** as mudanças de bateria e de energia, a porcentagem da bateria, o efeito real de manter o computador acordado e a leitura da suspensão seletiva de USB.

## Salvamento automático e fechamentos inesperados

- **Salvar uma cópia de recuperação**, **A cada (minutos)**: de 1 a 60.
- **Abrir o programa de novo após uma falha** (ativado): depois de uma falha, o programa abre de novo sozinho em poucos segundos, em repouso, e pergunta; não depois de uma sessão de menos de 60 s nem duas vezes em 10 minutos (veja [Após um fechamento inesperado](directo.md#após-um-fechamento-inesperado)).

O salvamento automático não mexe no arquivo do show: a cada poucos minutos, se houver alterações não salvas, ele salva à parte uma cópia de recuperação, e o ponto **●** continua lá. Só **Salvar** grava o arquivo; a versão que havia antes do primeiro salvamento de cada sessão é mantida como `.bak`. Além disso, cada Salvar guarda o arquivo que substitui na pasta “Versões” (veja [Versões anteriores](opciones.md#versões-anteriores)). A cópia é apagada quando você salva, quando fecha (salvando ou não) e quando abre outro show. Se o programa fechar de forma inesperada, ao abri-lo de novo ele oferece o que estava tocando e a cópia num só aviso (“O programa fechou de repente”, com “Recuperar também as alterações não salvas”), ou só a cópia se nada estava tocando (“Recuperar o show não salvo?”): ao recuperá-la, abre-se esse show com as alterações, ainda não salvas; salve-o para mantê-las. Uma cópia que você não usa não é apagada: fica guardada à parte, em “Cópias de recuperação” (a seta **▾** ao lado de “Abrir”), até você salvar de novo o seu show ou por 30 dias. “Descartar”, em “Recuperar o show não salvo?”, a apaga. Na barra superior aparece a hora da última cópia (“cópia de recuperação…”); se ela falhar (um disco cheio), aparece um aviso em vermelho, e o [piloto de saúde](directo.md#piloto-de-saúde) o lembra em laranja até a próxima cópia boa ou até você salvar. “Abrir Opções”, na lista dele, traz você a esta seção, que também o diz.

## Versões e segunda cópia

Além do salvamento automático, mais duas proteções do arquivo do show: as versões anteriores, ao lado do show, e uma segunda cópia em outra pasta (um pendrive ou o notebook reserva).

### Versões anteriores

Cada **Salvar** guarda o arquivo do show que substitui, tal como estava, numa pasta **“Versões”** ao lado do show, com a data e a hora em que esse arquivo foi salvo: `Versões\EDC 2026-11-21 23.15.07.qxw`. O mesmo vale para salvar por cima de outro arquivo com “Salvar como…” (o que havia é guardado, na sua própria pasta), para a cópia para o QLC+ por cima de um arquivo e para “Voltar a esta versão”. Se nada mudou, não há versão; o salvamento automático, as importações e as cópias de recuperação não fazem versões. A pasta recebe o nome no idioma do programa quando é criada (Versiones, Versions, Versões, Versioni, Versionen) e todas são lidas. O `.bak` continua como sempre.

- **Guardar versões anteriores** (ligado por padrão). Desligado, não se fazem versões novas, mas as que existem continuam visíveis e podem ser abertas.
- **Guardar as mais novas**: de 5 a 100 (20 por padrão), e **…e a mais nova de cada dia, durante (dias)**: de 0 a 365 (30 por padrão; 0, só as mais novas). No máximo 50 por show, ou o número de cima quando for maior. As que sobram são removidas ao salvar e vão para a Lixeira (se a unidade não tiver, são apagadas). Se você baixar os números, um aviso diz quantas o próximo Salvar vai remover (“No próximo Salvar, 6 versões de “EDC” serão removidas”).

As versões ficam na seta **▾** ao lado de “Abrir”, em **“Versões anteriores”**, a mais nova em cima: “Hoje 18:40”, “Ontem 23:15”, “qui. 19 nov. · 21:02”, com “· 1.1.0” se outra versão do programa a salvou, e uma marca na que está aberta; no topo, antes da lista, **“Abrir a pasta de versões”**. Sem versões (um show sem título ou ainda não salvo duas vezes), a entrada aparece apagada (e, com as versões desligadas, diz isso). Abrir uma substitui o show aberto como “Abrir” (antes pergunta se salva as alterações e, com o Modo show, pede para manter um botão pressionado): ela abre sem título, como “EDC (versão 2026-11-21 23.15)”, com os sons, vídeos e imagens da pasta do show, e o arquivo do show não é tocado. Uma barra azul diz isso nas páginas de montagem (todas menos Ao vivo e o SHOW), com **“Voltar a esta versão”** (pergunta antes; o show que havia vira uma versão, também com as versões desligadas; se ele não está mais na sua pasta, a versão é salva lá com o nome dele), **“Salvar como…”** (na pasta do show, com esse nome) e **“Abrir o show atual”**. Em Ao vivo, no SHOW e com o SHOW bloqueado a barra não aparece, porque moveria os botões debaixo da sua mão: um aviso diz isso uma vez ao abri-la, com onde estão os botões dela, e a barra aparece ao passar para uma página de montagem. Um arquivo de uma pasta de versões sempre abre assim, também pelo Explorador, e nunca se salva por cima dele. Para recuperar só uma cena apagada, importe-a da versão (veja [Patch](patch.md#importar-de-outro-show)).

### Segunda cópia

Com **“Copiar também para outra pasta”**, cada **Salvar** também copia o show para outra pasta: um pendrive ou uma pasta compartilhada do notebook reserva. É uma cópia só de ida: o que muda lá nunca volta para este computador, e as versões anteriores ficam aqui. O show vai para uma pasta com o nome da pasta do show (`E:\DTC\DMXTotalControl\EDC.qxw`; “Shows” para um show na raiz de uma unidade), assim os sons e os vídeos continuam no lugar no outro computador. Os fixtures vão dentro do arquivo do show. As cópias nunca entram nos shows recentes.

- **Copiar também para outra pasta** (desligado por padrão) e **Pasta da cópia**, com **“Escolher…”**: uma pasta para todos os shows. Ela aparece com o nome da sua unidade: “E:\DTC (“KINGSTON”)”. Não é possível escolher a pasta do show aberto (nem uma dentro dela) nem uma pasta de versões.
- **Copiar também sons, vídeos e imagens** (ligado por padrão): os que estão dentro da pasta do show, só quando faltam lá ou mudaram. Os que estão fora não são copiados, e embaixo se diz quantos e quais (“1 arquivo do show está fora da sua pasta e não é copiado: Outro.wav”). O SHOW guarda as suas imagens pelo caminho completo: elas não serão vistas em outro computador se a pasta mudar (embaixo aparecem os nomes).
- Embaixo, como vai: “Última cópia: “EDC” às 19:09”, “Copiando “EDC” · Intro.wav (42 %)”, em laranja a pasta que não está disponível ou não responde, em vermelho um erro (a unidade cheia, protegida contra gravação, um arquivo de mais de 4 GB numa unidade FAT32…; um arquivo que não pode ir, como esse, deixa os outros irem). **“Copiar agora”** tenta de novo o que espera (no modo show, também com os seus sons, vídeos e imagens) ou, se nada espera, copia o show aberto.

Nunca trava o programa: a cópia é feita à parte, depois de salvar o show; os sons e os vídeos a no máximo 4 MB/s, e no modo show só o arquivo do show (o resto com “Copiar agora” ou quando o modo show terminar; se o modo show for ativado no meio de uma cópia, o que falta espera). Se a pasta não estiver disponível ao salvar (o pendrive não está conectado), uma mensagem diz isso uma vez por show, embaixo de “Show salvo” (“A segunda pasta não está disponível (E:\DTC): a cópia será feita quando ela voltar”), o nome do show na barra superior fica seguido de **“· sem segunda cópia”** em laranja até ser copiado, e o [piloto de saúde](directo.md#piloto-de-saúde) diz “Segunda cópia pendente” (“Abrir Opções” traz a esta seção). Tenta-se de novo ao salvar, ao conectar uma unidade, a cada minuto, com “Copiar agora” e ao abrir o programa de novo, e quando ela é feita isso é dito: “Cópia feita em E:\DTC”. Uma pasta que demora mais de 20 s para responder aparece em laranja (“a pasta não responde”): nada é cancelado. Um pendrive que muda de letra (era E: e agora é F:) é encontrado sozinho; um formatado de novo, só se tiver o mesmo nome e a pasta continuar nele; senão, “escolha a pasta de novo em Opções” (escolher de novo a mesma pasta, num pendrive novo com essa letra, também serve: olha-se de novo em que unidade ela está).

Nunca grava por cima de uma cópia que mudou em outro computador (o notebook reserva salvou lá): antes ela é posta de lado com outro nome, “EDC (alterado em outro computador 2026-11-21 19.09).qxw”, e uma mensagem diz isso (uma para todos os arquivos de uma cópia); o piloto de saúde lembra isso (“Uma cópia alterada em outro computador foi mantida à parte”) até que se abra outro show. Uma unidade FAT32 guarda a hora local: depois da mudança do horário de verão, as suas cópias não contam como alteradas. Uma cópia pela metade (um pendrive tirado durante a cópia) nunca substitui a anterior. Se o show não pôde ser salvo (um disco cheio), a cópia é feita mesmo assim com o que ia ser salvo: “Não foi possível salvar EDC.qxw, mas há uma cópia em E:\DTC\DMXTotalControl\EDC.qxw”. Um show aberto da segunda pasta não é copiado. Ao fechar, o programa espera no máximo 3 s por uma cópia que não termina; o que falta é copiado ao abri-lo de novo.

> **Não testado com equipamento real:** pendrives tirados no meio da cópia, unidades FAT32 e exFAT, letras de unidade que mudam, a pasta compartilhada de um notebook em suspensão, um pendrive travado ao fechar o programa, o aviso “Não há disco na unidade” do Windows, as pastas do OneDrive e a saída DMX USB durante uma cópia grande.

### Um show salvo com uma versão mais nova

A partir desta versão, o arquivo do show diz quais partes ele traz. Ao abrir um show salvo com uma versão mais nova do DMX Total Control, uma barra avisa (a azul e a laranja, nas páginas de montagem; em Ao vivo, no SHOW e com o SHOW bloqueado, um aviso com o texto dela ao abri-lo):

- **Azul** (pode ser ocultada): só a versão é mais nova; pode ter partes que esta não conhece.
- **Laranja** (pode ser ocultada): traz partes que esta versão não conhece e que se perderiam ao salvar por cima; **“Salvar como…”** propõe outro nome, com o número desta versão do programa (“EDC (1.2.0)”).
- **Vermelha**, em todas as páginas, também em Ao vivo, no SHOW e com o SHOW bloqueado: traz ajustes de segurança que esta versão não aplica (efeitos especiais protegidos, canais estacionados, parada de show, proteção do grand master). Atualize o programa antes do show; **“Entendi”** tira a barra um momento depois, para que um toque duplo não aperte o que está embaixo. O que você salva com esta versão já não tem esses ajustes: salvar por cima (depois da pergunta) tira a barra, e salvar com outro nome a deixa e diz onde eles continuam (o arquivo de antes, ou a versão dele em “Versões anteriores”); atualizar o programa não os devolve ao show salvo.

Salvar por cima de um arquivo assim (Salvar, “Salvar como…”, “Voltar a esta versão”) pergunta antes, uma vez por arquivo em cada sessão, **“Salvar por cima de “EDC”?”**: **“Salvar com outro nome…”** (propõe “EDC (1.2.0)” na mesma pasta), “Salvar por cima” (o arquivo que havia fica como versão) ou “Cancelar”. As versões do programa anteriores a esta não avisam: use a mesma versão em todos os computadores do show.

> **Não testado com equipamento real:** as versões de um show numa pasta do OneDrive, de rede ou num pendrive, e a Lixeira dessas unidades.

## Reprodução

- **Prioridade padrão das novas cenas**: de 0 a 10. Se duas cenas controlam o mesmo canal, vence a de maior prioridade (veja [Prioridades](directo.md#prioridades)).
- **Prioridade das edições ao vivo**: o que você define em Programar vence as cenas desta prioridade ou menor. Com 10, todas as cenas.
- **Quando uma cena começa, as edições ao vivo**:
  - **“Devolvem os canais à cena”**: os canais que a cena toca deixam de estar no programador.
  - **“Ficam sempre”**.
  - **“São todas redefinidas”**: o programador é esvaziado.
- **O grand master atua sobre**: **“Canais de intensidade”** (a luz: os dimmers e as cores dos fixtures sem dimmer) ou **“Todos os canais”**. Nunca baixa os fixtures [protegidos do grand master](patch.md#limites).

## Áudio

- **Entrada de áudio**: o microfone ou a entrada de linha que o **Pulso** e as matrizes de áudio escutam. **“Padrão do sistema”** usa a que o sistema operacional tiver. O Pulso muda de entrada na hora; uma matriz de áudio que já esteja rodando, na próxima vez que iniciar. Uma entrada escolhida que agora não está conectada aparece como “(não conectada)”, e enquanto isso é usada a padrão.
- **Timecode LTC**: as cuelists “Timecode” com [timecode externo](escenas.md#opções-da-cuelist) seguem o LTC que chega pela entrada de áudio, para a frente e na velocidade normal. Se a entrada for estéreo, os dois canais são misturados: não coloque música no outro. É deste computador, não do show.
- **Tempo do show**: de onde vem o BPM. É deste computador, não do show. Os FX em “BPM do show”, as cenas em BPM e os chases o seguem sozinhos.
  - **“À mão (Tap)”**: o que você marca com Tap ou escreve, como sempre.
  - **“Ouvir a música”**: o da música da entrada de áudio.
  - **“Relógio MIDI”**: o de um mixer de DJ ou de um programa de música. Ative antes o dispositivo dele em [Mapeamentos](mapeos.md).
  - **“Programa de DJ (OS2L)”**: as batidas de um programa de DJ pela rede. O programa o encontra sozinho; se não, dê a ele o IP deste computador e a porta que aparece embaixo. O Windows pode pedir permissão para a rede.
  - Embaixo se lê se as batidas chegam. Se elas se perdem, continua o último BPM. Ao marcá-lo à mão (Tap, **−**, **+**, um fader ou uma cue) ele fica **fixado**: solte **Fixar** na seção [Ritmo](show.md#tipos-de-seção) do SHOW para voltar a segui-las.

## Shows recentes

A lista dos últimos shows abertos (também na seta **▾** da barra superior, com as [versões anteriores](opciones.md#versões-anteriores) do show aberto). **“Limpar lista”** a apaga. Um clique em um deles o abre.

## Controle remoto

Para usar as páginas do SHOW em um celular ou um tablet na mesma rede Wi-Fi, sem instalar nada:

- **Controle remoto ativado**.
- **Porta**: altere-a se outro programa a usar (por padrão, 8800). Se ela estiver ocupada, aparece um aviso em vermelho.
- **PIN**: é pedido uma vez em cada dispositivo. Vazio, qualquer pessoa na rede pode usá-lo.
- **Nome na rede**: o celular abre o remoto com `http://dmxtotalcontrol.local:8800/`, mesmo quando o endereço do computador muda (iPhone, iPad e celulares Android recentes). Se outro computador já usa o nome, este fica com `dmxtotalcontrol-2`. Vazio, não há nome. Se a porta de rede 5353 não estiver disponível, ou se outros computadores usam o nome e do `-2` ao `-9`, aparece um aviso em vermelho.
- Os **endereços** que devem ser abertos no navegador do celular, com um botão para copiá-los. Antes de cada um aparece o nome da sua rede, como o Windows a chama (“Wi-Fi”, “Ethernet 2”). Primeiro vem o endereço **“Pelo nome”**, depois o Wi-Fi, depois o cabo e por último os adaptadores virtuais e as VPNs. A lista se atualiza sozinha alguns segundos depois de conectar ou desconectar uma rede. Se o computador não estiver em nenhuma rede, aparece um aviso no lugar.
- Um **código QR** do endereço com a borda (no início, o primeiro numérico), para abri-lo com a câmera do celular. Clique em outro endereço para trocá-lo. Se houver PIN, o código o leva e o celular entra sem pedi-lo. **“Maior”** o mostra em tamanho grande.
- Quantos dispositivos estão conectados.

Veja [Controle remoto](remoto.md).

## Visualizador 3D

O **visualizador 3D** é um programa à parte, instalado separadamente: mostra o palco em 3D com a luz deste show, enquanto você programa e ao vivo. Quando está neste computador, a [barra superior](index.md#a-barra-superior) tem o botão do **cubo**:

- **Um clique** no cubo abre o visualizador (ou se conecta à janela que ele abriu antes) e passa a ele o show salvo. Se ao lado do show houver um projeto do visualizador com o mesmo nome (`.mvr`), abre esse projeto: o palco que você salvou lá, sem as alterações que fizer depois no show. Ao abrir outro show aqui, ele se abre lá também. Se o visualizador tiver alterações não salvas, ele fica com o projeto dele e avisa: nunca se perdem.
- **Conectado**, o cubo fica destacado e o visualizador recebe a saída DMX deste computador como ela sai (com o grand master, o Blackout e os canais estacionados), mesmo que [Saídas](salidas.md) não tenha nenhuma saída. Vai por sACN só dentro do computador, nunca para a rede: o universo 1 é o sACN 1, o 2 é o sACN 2, e assim por diante. Tem prioridade 150, para que o visualizador o prefira a uma saída E1.31 dos mesmos universos.
- Conectado, o menu do cubo tem **“Abrir este show no visualizador 3D”** (o show como está salvo: salve antes para ver suas alterações; ou o `.mvr` dele, se tiver) e **“Desconectar o visualizador 3D”** (deixa de enviar DMX; o visualizador continua aberto). Se você fechar o visualizador, o cubo se apaga e avisa. Em laranja, está iniciando ou perdeu a conexão e está tentando de novo.

Nesta seção:

- **Programa**: diz se é o visualizador instalado ou um escolhido manualmente. **“Escolher…”** usa outro programa (`.exe`), por exemplo uma versão de teste; **“Usar o instalado”** volta ao instalado.
- **Estado**: conectado (e quantos universos recebe) ou não conectado, com **“Abrir o visualizador 3D”** ou **“Desconectar”**.

## Biblioteca de fixtures

Indica quantas definições de fixtures estão disponíveis (a biblioteca incluída, os genéricos e os seus) e permite ampliá-la:

- **Fixtures do show aberto**: aparece quando o show aberto tem fixtures sem a sua definição, tipos que a sua biblioteca não tem ou tipos com outra versão nela, e diz quantos. **“Ver…”** abre “Fixtures deste show” (veja [Fixtures](fixtures.md#os-fixtures-viajam-com-o-show)).
- **Open Fixture Library**: **“Baixar”** (precisa de internet). Já baixada, aparece quantos fixtures ela tem e quando foi baixada, e o botão passa a ser **“Atualizar”**: traz os fixtures novos e os melhorados, e mantém os seus fixtures e os que a biblioteca não tiver mais. Se houver novidades, um aviso informa e o botão fica destacado (veja [Fixtures](fixtures.md#open-fixture-library)).
- **Importar arquivos de fixtures**: **“Importar…”** definições `.qxf` (o formato do QLC+), arquivos `.gdtf` ou um `.zip` com eles.
- **Fixtures GDTF**: **“GDTF-Share…”** busca, baixa e importa fixtures do GDTF-Share (veja [Fixtures](fixtures.md#gdtf-share)); **“Importar GDTF…”** importa arquivos, pastas ou o `.zip` do download múltiplo. Indica quantos fixtures GDTF há na biblioteca.
- **Fixtures baixados do GDTF-Share**: aparece quando há algum. **“Converter de novo”** os converte outra vez com esta versão do programa, a partir do `.gdtf` guardado (veja [Fixtures](fixtures.md#converter-de-novo)).
- **Revisões mais recentes no GDTF-Share**: aparece quando fixtures GDTF da biblioteca têm uma revisão mais recente no GDTF-Share. **“Atualizar”** os mostra no GDTF-Share, onde **“Atualizar todos”** baixa a mais recente de cada um e a converte: os fixtures patcheados com eles a recebem. Conta os que você baixou do GDTF-Share. Um arquivo importado à mão conta se o texto da última revisão dele coincide com uma única revisão do GDTF-Share. Usa a última lista do GDTF-Share que o programa tem (veja [Fixtures](fixtures.md#revisões-mais-recentes)).
- **Importar meus fixtures do QLC+**: **“Importar”** copia os fixtures que você criou no QLC+.
- **Pasta de fixtures do usuário**: **“Abrir pasta”**.

Tudo isso é explicado em [Fixtures](fixtures.md).

## Atualizações

- **Procurar atualizações ao iniciar**: uma vez por dia, no GitHub: o programa e, se você baixou a Open Fixture Library, se ela tem fixtures novos (um aviso informa). Se você salvou a sua conta do GDTF-Share, também entra no GDTF-Share e avisa se os fixtures que você baixou de lá têm revisões mais recentes (cada revisão é avisada uma vez). Nada é baixado nem instalado sem perguntar a você. Sem internet, não incomoda.
- **Incluir versões de teste**: as novidades antes, menos testadas. Com uma versão de teste instalada fica ligado, e a versão final chega como mais uma atualização.

Abaixo aparece o estado (“Você tem a versão mais recente”, “A versão … já está disponível”) e os botões:

- **“Procurar atualizações”**: verifica agora (também a Open Fixture Library).
- **“Novidades”**: o que há de novo nessa versão.
- **“Baixar e instalar”**: baixa o instalador e verifica o hash SHA-256 dele antes de salvá-lo. Se uma versão não publica o hash, ela só pode ser baixada pela página dela (“Abrir no GitHub”).
- **“Instalar agora”**: o programa fecha (antes pergunta se você quer salvar o show), a nova versão é instalada e ele abre de novo.
- **“Ao fechar”** / **“Não ao fechar”**: instalá-la quando você fechar o programa.
- **“Abrir no GitHub”**: a página da versão.

Quando há uma nova versão, aparece também um aviso acima das páginas com os mesmos botões. **“Mais tarde”** tira o aviso para essa versão; ela continua disponível aqui.

## Ajuda

- **Manual**: **“Abrir o manual”** abre este manual no índice. F12 ou o botão **“?”** da barra superior o abrem na página em que você está. Ele aparece no idioma do programa (espanhol, inglês, português, francês, italiano ou alemão); as capturas de tela são as da versão em espanhol.
- **Guia de primeiros passos**: **“Iniciar o guia”** abre o guia de novo (veja [Primeiros passos](primeros-pasos.md#o-guia)).
- **Shows de exemplo**: ficam na seta **▾** ao lado de “Abrir” da barra superior, em “Exemplos” (veja [o índice](index.md#o-guia-e-os-shows-de-exemplo)).
- **Relatar uma falha**: **“Relatar uma falha…”** prepara um texto em inglês para uma nova issue do GitHub sobre uma sessão (a versão, o Windows, como ela fechou, as interfaces e o final do seu registro), sem caminhos, sem o seu nome de usuário nem o do computador; você o lê inteiro, copia com “Copiar” e “Abrir o GitHub” abre uma nova issue vazia. O programa não envia nada.
- **Registros das sessões**: **“Abrir a pasta”** abre `%LOCALAPPDATA%\DMXTotalControl\DMX Total Control\logs`: um arquivo por sessão com o que o programa fez (em inglês, para quem corrigir uma falha), as últimas 20 sessões e 60 dias no máximo. Eles ficam no computador.

## Sobre

A versão do programa, a licença (software livre, Apache 2.0) e os créditos.
