# Saídas

![A página Saídas](../img/salidas.png)

**Saídas** (F7) conecta cada **universo** do show (512 canais DMX) a uma **interface**: uma interface DMX USB, um nó Art-Net ou uma saída sACN. Ela também tem o monitor de [níveis DMX](salidas.md#níveis-dmx), que mostra ao vivo o que sai.

No cabeçalho:

- **“Universos”** / **“Níveis DMX”**: as duas vistas da página.
- **“Buscar novamente”**: busca de novo as interfaces conectadas.
- **“Revisar”**: a [revisão da montagem](patch.md#revisar-a-montagem), com quantos problemas graves ou avisos há.
- **“Remover universo”** e **“Adicionar universo”**.

## Conectar um universo

1. Conecte a interface ao computador (ou à rede, para Art-Net e sACN).
2. Se ela não aparecer em **“Saídas detectadas”**, pressione **“Buscar novamente”**.
3. Na linha do universo, abra a lista suspensa (diz “Não conectado”) e escolha a saída.

Cada saída aparece com o nome do seu tipo e o da interface ou da rede: “DMX USB — …”, “ArtNet — …”, “E1.31 — …” (E1.31 é sACN). O universo conectado fica marcado em verde. Para desconectá-lo, escolha “Não conectado”.

As interfaces DMX USB (as FTDI, como Enttec, Eurolite ou DMXKing, e as seriais) são detectadas sozinhas ao conectá-las ou desconectá-las com o programa aberto. Se você desconectar a de um universo, o universo aguarda essa mesma interface (“Aguardando …”) e volta para ela ao conectá-la, mesmo em outra ordem: nunca passa para outra. Só duas interfaces idênticas com o mesmo número de série (alguns clones) não se distinguem entre si: com duas assim, abra o show com as duas conectadas. Quando as interfaces mudam, as saídas DMX USB abertas fecham e abrem de novo por um momento. As interfaces uDMX e Peperoni conectadas com o programa aberto aparecem ao reiniciá-lo. O [piloto de saúde](directo.md#piloto-de-saúde) fica vermelho (“Universo 1 sem interface”) até ela voltar (laranja se o universo não tem fixtures ou se ela já faltava ao abrir o show).

Um universo que sai por uma porta MIDI (pouco comum) também aguarda essa porta pelo nome (“Aguardando …”) e volta para ela ao conectá-la.

As saídas Art-Net e sACN são os endereços de rede deste computador (“ArtNet — 192.168.1.10”). Se você abrir um show cujo endereço não está em nenhuma placa de rede deste computador (outro notebook, o cabo do nó desconectado), o universo aguarda esse endereço (“Aguardando 192.168.1.10”) em vez de sair por outra placa, e ao salvar o show o endereço é mantido. Assim que uma placa tiver esse endereço (você conecta o cabo, a rede o atribui), o universo volta para ele sozinho, em poucos segundos. Um endereço que aparece com o programa aberto (outra placa, uma VPN) é adicionado ao final da lista sem mover os outros; um que desaparece continua na lista até você reiniciar o programa.

Se a placa de rede de uma saída Art-Net ou sACN fica sem conexão ou desaparece durante o show (o cabo se solta, o Wi-Fi cai), o [piloto de saúde](directo.md#piloto-de-saúde) avisa em poucos segundos; se a placa voltar com outro endereço, escolha essa saída. Uma linha com um problema do piloto nunca fica verde: a borda fica vermelha (laranja sem fixtures) e embaixo do nome diz o que está acontecendo (“A interface não está conectada”, “A interface não abre”, “A rede 192.168.1.10 não está”).

Se a saída que o show pedia não pode aguardar assim (um tipo de saída que não está instalado neste computador, ou uma interface que não se busca pelo nome), o universo fica sem conexão ou sai pela saída que tem o seu número: embaixo do nome dele aparece em laranja qual saída o show pedia (“O show: ArtNet — 192.168.1.10 (não instalado aqui)”, ou “(não está aqui)”), ele não fica verde e [“Revisar”](patch.md#revisar-a-montagem) avisa.

> **Não testado com equipamento real:** placas de rede desconectadas e conectadas de novo, o Wi-Fi perdido, as mudanças de endereço e se os nós Art-Net e sACN voltam a receber quando o endereço volta.

A conexão é lembrada para a próxima vez que você abrir o programa, e é salva com o show: a que o show pedia e que não está neste computador continua salva até você escolher outra.

> **Dica:** as interfaces DMX USB baseadas em chips FTDI precisam dos drivers delas. Se você não os tiver, o instalador do programa oferece, ao terminar, a página para baixá-los.

## Várias saídas e ajustes de rede

Um universo pode sair por vários lugares ao mesmo tempo, com os mesmos valores: por exemplo, a interface DMX USB para as luzes e Art-Net para outro computador. Pressione **“Adicionar saída”** na linha dele e escolha outra. Para tirar uma, escolha “Não conectado” na lista suspensa dela. A linha só fica em verde quando todas saem.

Embaixo de uma saída de rede (Art-Net ou sACN) você vê para onde ela vai. O botão da engrenagem abre os ajustes:

- **Universo:** o número que ele tem na rede. No Art-Net começa em 0, e ao lado você o vê como net, subnet e universo, que é como muitos nós o pedem. No sACN começa em 1. Se você não mudar, o universo 1 do programa é o 0 do Art-Net e o 1 do sACN.
- **Enviar para:** **“Todos”** os equipamentos da rede ou **“Um endereço”**, o IP de um só equipamento. No Art-Net, os nós que responderam aparecem embaixo: clique em um para usar o endereço dele.
- **Prioridade** (só sACN): se dois equipamentos enviam o mesmo universo, os receptores seguem a mais alta. O normal é 100; o máximo é 200.
- **Com “Cego”, enviar o que você programa:** enquanto “Cego” está ativo em Programar, esta saída envia o que está no programador, com os FX, e as outras continuam com o palco. É para um visualizador: **não ative em uma saída com luzes reais**. Ao desativar “Cego”, ela volta a enviar o mesmo que as outras. Os efeitos especiais protegidos também aqui nunca saem do programador, e o Blackout e a parada do show também a apagam.

As saídas e seus ajustes são salvos com o show. Sem um show salvo, o programa só lembra a primeira saída de cada universo, sem os ajustes.

> **Não testado com equipamentos reais:** duas saídas ao mesmo tempo, os ajustes com nós Art-Net e sACN, e a lista de nós.

## Misturar o DMX que entra

Um universo também pode receber o DMX de outra mesa ou programa (por Art-Net, por sACN ou por uma interface DMX USB com entrada) e misturá-lo com o que sai: por exemplo, o programa de vídeo dá a cor das barras de LED e você faz o resto. Pressione **“Adicionar entrada”** na linha dele:

- **Vem de:** o endereço de rede deste computador ou a interface por onde chega. Na rede, escolha também o número do universo, como nas saídas. Uma interface com um só conector não pode enviar e receber ao mesmo tempo: se já é uma saída, não abre como entrada.
- **Como se mistura:** **“Ganha o mais alto, no universo inteiro”**, ou **“Ela manda, nos fixtures que você escolher”**: nesses fixtures não se vê o que você lança nem o que programa.

O grand master, os limites, o mixer, os canais estacionados, o Blackout e a parada de show mandam no que entra, e ele nunca dispara um [efeito especial protegido](directo.md#efeitos-especiais-protegidos). Os canais sem fixture não descem com o grand master, mas o Blackout os apaga.

**“Parar tudo”** (Esc) a retira das luzes, e [“Recuperar o que estava tocando”](directo.md#recuperar-o-que-estava-tocando) a devolve. O botão **“Entrada DMX”**, acima dos universos, a coloca e a retira; também dá para [mapeá-lo](mapeos.md) e levá-lo ao SHOW. Ao abrir um show com entradas, elas estão ligadas.

Abaixo das saídas do universo você vê de onde ela vem e se está chegando. Se na rede passam 5 segundos sem chegar nada, ou a interface é desconectada, as luzes ficam com o último que ela enviou e o [piloto de saúde](directo.md#piloto-de-saúde) avisa. Em uma interface USB não se percebe se o cabo DMX é retirado. Um universo que este mesmo programa envia não é misturado.

> **Não testado com equipamentos reais:** a entrada de outra mesa, de outro programa ou de uma interface. Se não chegar nada, verifique se o firewall do Windows deixa passar o DMX Total Control.

## Universos

- **“Adicionar universo”** adiciona um no final. Ao patchear, você escolhe em qual universo vai cada fixture.
- Clique no **nome** de um universo para alterá-lo (o nome é salvo com o show).
- **“Remover universo”** remove o **último** (sempre fica um). Se ele tiver fixtures patcheados, não é possível: mova-os para outro universo ou exclua-os antes no Patch. Se for a entrada de um controlador, o programa pergunta antes, porque esse controlador vai parar de funcionar até você ativá-lo de novo em Mapeamentos.

## Níveis DMX

**“Níveis DMX”** mostra os 512 canais de um universo tal como saem do programa, com tudo aplicado (cenas, programador, mixer, grand master, limites, canais estacionados, parada de show…); um efeito especial protegido desarmado aparece em 0 mesmo com a cena dele tocando:

- Escolha o **Universo** na lista suspensa.
- Cada casa tem o número do canal e o valor dele (0–255). **“Mostrar em %”** muda para porcentagem.
- As casas com borda pertencem a um fixture. Passe o mouse sobre um canal para ver de qual fixture ele é (“Nome — canal N”). Com **“Nomes dos fixtures”**, o nome de cada fixture aparece acima dos canais dele, uma vez em cada linha.
- No canto superior direito da casa, um **cadeado** marca um canal [estacionado](patch.md#estacionar-canais) (“estacionado em 77”, “· também em blackout”), um **escudo** um [efeito especial protegido](directo.md#efeitos-especiais-protegidos) (“efeito especial protegido (desarmado: sai 0)”, “(armado)” ou, com cadeado, “estacionado apagado”) e uma **mão vermelha** o que a [parada de show](directo.md#parada-de-show) põe (“parada de show”, ou “parada de show: fica onde está” no pan e no tilt). Um canal estacionado sob a parada diz “estacionado em 77, sob a parada de show”, e durante um fade para preto um sem “também em blackout” diz “estacionado em 77, descendo com o fade para preto”. As marcas ficam no canal do próprio fixture, antes da troca de pan e tilt. Enquanto houver alguma marca, a legenda delas aparece embaixo dos canais.

> **Dica:** se um fixture não responde, veja aqui se o canal dele se move. Se ele se move, o problema está no cabo, no endereço do aparelho ou na interface; se não, no patch ou no que você está disparando.

O mesmo monitor pode ser uma seção do [SHOW](show.md) (“Níveis DMX”) e está na página [Monitor](monitor.md#saída-dmx), com os nomes dos fixtures.

## Entrada DMX

Uma interface com entrada DMX (ou uma mesa conectada a ela) serve para controlar o programa: ela é ativada como dispositivo em [Mapeamentos](mapeos.md#dispositivos). Para misturar com as luzes o que entra, veja [Misturar o DMX que entra](salidas.md#misturar-o-dmx-que-entra).
