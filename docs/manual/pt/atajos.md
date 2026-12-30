# Atalhos de teclado

Todas as teclas e combinações do programa, por página. As teclas que você atribuir em [Mapeamentos](mapeos.md#teclado) e as teclas dos botões do [SHOW](show.md#opções-de-um-botão) somam-se a estas. Uma tecla atribuída em Mapeamentos tem preferência sobre o atalho do programa que use a mesma tecla.

## Em qualquer página

| Tecla | O que faz |
|---|---|
| **F1** | Ao vivo |
| **F2** | Show (em uma página que não está fixada na barra de abas) |
| **F3** | Programar |
| **F4** | Cenas |
| **F5** | Patch |
| **F6** | Fixtures |
| **F7** | Saídas |
| **F8** | Mapeamentos |
| **F9** | Opções |
| **F10** | Playbacks |
| **Ctrl+1** … **Ctrl+9** | Da primeira à nona aba da barra lateral, na ordem dela, também as das páginas do SHOW (veja [A barra de abas](index.md#a-barra-de-abas)); também com o teclado numérico. Outra tecla para qualquer aba: um mapeamento de teclado [“Ir para uma aba”](mapeos.md#ir-para-uma-aba); assim as páginas sem tecla F, como o [Monitor](monitor.md), ganham uma |
| **F11** | Tela cheia (e voltar à janela); na [segunda janela](show.md#em-outra-janela), a dela |
| **F12** | Abre este manual na página em que você está (também o botão **“?”** da barra superior) |
| **Ctrl+N** | Novo show |
| **Ctrl+O** | Abrir um show |
| **Ctrl+S** | Salvar o show (na primeira vez, pede um nome) |
| **Ctrl+Shift+S** | Salvar o show com outro nome (“Salvar como…”) |
| **Ctrl+B** | Blackout (ligar e desligar) |
| **Pause** duas vezes (em 2 s) | Ativa ou tira a [parada de show](directo.md#parada-de-show), em qualquer página, com qualquer modificador e mesmo enquanto você digita. Um só toque apenas avisa (“Parada de show: pressione Pause de novo para ativá-la”); mantê-la pressionada não faz mais nada. Não pode ser atribuída em Mapeamentos; um show que já a tinha mapeada a mantém |
| **Esc** | Parar tudo; com a lista do [piloto de saúde](directo.md#piloto-de-saúde) aberta, para tudo do mesmo jeito e a fecha. No modo Mapear, cancela o controle pendente ou sai do modo; com “Gravar” armado em Playbacks, desarma-o; com grupos isolados no plano do Patch ou de Programar, termina o isolamento e Esc de novo para tudo (com um menu, uma lista suspensa ou uma janela da página abertos, como “Adicionar fixtures”, “Editar” ou “Limites”, só os fecha; um aviso como “Salvar as alterações?” não se fecha com Esc). Em uma janela para digitar um nome ou um número (“Criar grupo”, “Renomear”, “Renumerar”…), fecha-a sem aplicar nada: pressione Esc de novo para parar tudo |
| **Esc** duas vezes | Durante o fade de “Parar tudo com fade”, para tudo na hora (mesmo com grupos isolados no plano ou texto na linha de comando) |
| **Enter** | Em uma janela com campos, como “Adicionar fixtures” ou “Editar”: aciona o botão principal dela |
| **Ctrl+Z** | Em Ao vivo e no SHOW (não no modo de edição dele nem enquanto você digita), durante 10 s depois de “Parar tudo” ou “Liberar grupos”: [recuperar o que estava tocando](directo.md#recuperar-o-que-estava-tocando); depois de um fechamento inesperado, enquanto é oferecido (com o seu aviso respondido): [voltar ao que estava tocando](directo.md#após-um-fechamento-inesperado) |
| **Ctrl+Z** / **Ctrl+Y** | No modo de edição do SHOW: desfaz / refaz a última alteração das páginas |
| **Ctrl+Z** / **Ctrl+Y** | No Patch: desfaz / refaz [a última alteração](patch.md#desfazer-e-refazer) |
| **Ctrl+→** | Próxima cena em cada grupo que está rodando |
| **Ctrl+←** | Cena anterior em cada grupo que está rodando |
| **G** | BeatGO (exceto na página Show) |

Se uma página está bloqueada, a tecla dela pede a senha (se houver) e desbloqueia. Com o SHOW bloqueado (modo quiosque) as teclas de página não funcionam, e com a Configuração bloqueada também não funcionam Ctrl+N, Ctrl+O nem Ctrl+Shift+S.

T, G e as teclas que você atribuir em Mapeamentos não atuam enquanto você digita em um campo de texto, como a linha de comando de Programar. A tecla Pause (a parada de show) funciona, sim, enquanto você digita.

## Modo show

Com o [Modo show](directo.md#modo-show) ligado, ao fechar o programa ou ao abrir ou começar outro show:

| Tecla | O que faz |
|---|---|
| Manter **Espaço** ou **Enter** pressionado 1,5 s | Como manter o botão pressionado: confirma (a repetição da tecla não conta) |
| **Esc** | Cancela; nessa janela nunca para o show |

## Playbacks

| Tecla | O que faz |
|---|---|
| **Espaço** | GO do playback selecionado (um GO por toque) |
| **Shift+Espaço** | Voltar no playback selecionado |
| **PgUp** | Página de playbacks anterior |
| **PgDn** | Próxima página de playbacks |
| **Esc** | Desarma “Gravar” |

Funcionam na página Playbacks sempre que você não estiver digitando em um campo de texto.

## Programar

| Tecla | O que faz |
|---|---|
| Digitar | O que você digita na página vai para a linha de comando |
| **Enter** | Executa o comando |
| **↑** / **↓** | Os últimos comandos |
| **Esc** | Esvazia a linha de comando (com a linha vazia e grupos isolados no plano, termina o isolamento; se não, Parar tudo) |
| **Esc** em “Buscar…” das macros de FX | Esvazia a busca e devolve o teclado à linha de comando (se já está vazia, não mexe na linha de comando: com grupos isolados no plano, termina o isolamento; se não, Parar tudo) |
| **Ctrl+Z** | Desfaz a última alteração do programador (com texto digitado na linha de comando, primeiro esse texto) |
| **Ctrl+Y** / **Ctrl+Shift+Z** | Refaz o que foi desfeito |

Veja [a linha de comando](programar.md#linha-de-comando).

## Show

| Tecla | O que faz |
|---|---|
| A tecla de um botão | Pressiona esse botão (enquanto você a mantém, se for flash) |
| **Del** / **Backspace** | No modo de edição, remove o controle da célula selecionada |
| **Ctrl+C** / **Ctrl+V** | No modo de edição, copia o controle da célula selecionada e o cola em outra, também de outra página |
| **Esc** | No modo de edição, tira a seleção |

## Super cenas

| Tecla ou gesto | O que faz |
|---|---|
| **Espaço** | Reproduzir ou parar a partir do cursor |
| **Del** / **Backspace** | Exclui os blocos selecionados |
| **Ctrl+A** | Seleciona todos os blocos das faixas visíveis |
| **Ctrl+D** | Duplica os blocos selecionados logo depois deles |
| **Ctrl+C** | Copia os blocos selecionados |
| **Ctrl+X** | Recorta os blocos selecionados (os de faixas bloqueadas só são copiados) |
| **Ctrl+V** | Cola os blocos copiados no cursor, a partir da faixa selecionada |
| **Ctrl+Z** | Desfaz a última alteração (não enquanto você digita em um campo) |
| **Ctrl+Y** / **Ctrl+Shift+Z** | Refaz o que foi desfeito |
| **Ctrl+clique** em um bloco | Adiciona-o à seleção ou o tira |
| **Shift+clique** em um bloco | Seleciona do último bloco escolhido até este |
| Arrastar em uma área vazia das faixas | Desenha um retângulo que seleciona os blocos que ele toca (com **Ctrl** ou **Shift**, eles se somam) |
| Botão direito em uma área vazia de uma faixa | “Colar aqui” e “Selecionar tudo” |
| **Ctrl+roda** | Zoom na linha do tempo |
| **Shift+roda** | Deslocar-se no tempo |
| Clique duplo na régua | Reproduzir a partir dali |

As teclas dos blocos não agem enquanto você digita em um campo. Consulte [Selecionar vários blocos](escenas.md#selecionar-vários-blocos) e [Copiar e colar](escenas.md#copiar-e-colar).

## Faders e controles deslizantes

Depois de clicar em um fader ou um controle deslizante:

| Tecla ou gesto | O que faz |
|---|---|
| **↑** / **→** | Sobe um passo |
| **↓** / **←** | Desce um passo |
| **PgUp** / **PgDn** | Sobe ou desce dez passos |
| Clique duplo | Devolve-o ao valor de repouso (normalmente, zero; um master, ao máximo) |
| Clique duplo no número | No nível de um playback ou na velocidade de um FX: digite o valor exato |

## Cuelists e passos (Cenas)

| Tecla ou gesto | O que faz |
|---|---|
| **Ctrl+clique** / **Shift+clique** | Seleciona várias cues ou passos para alterar os tempos deles ou movê-los juntos |
| Clique duplo em uma cue ou um passo | Carrega-o no programador |
| Clique duplo no número de uma cue | Altera o número dela |
| Roda do mouse sobre um tempo clicado | ±0,1 s (com **Shift**, ±1 s) |
| **Ctrl+Z** | Desfaz a última edição da cuelist ou da cena (estática, de passos ou com FX) aberta (em um campo com texto digitado, primeiro esse texto) |
| **Ctrl+Y** / **Ctrl+Shift+Z** | Refaz o que foi desfeito |
| **Esc** em um campo | Deixa o valor como estava |

## Mouse e modificadores

| Gesto | Onde | O que faz |
|---|---|---|
| **Alt+clique** | Quase qualquer controle | Leva-o para a página do SHOW aberta |
| **Shift+clique** | Modo Mapear | Usa o controle em vez de mapeá-lo |
| **Shift+clique** | Uma macro de FX (Programar) | Adiciona-a por cima, sem tirar os outros FX da seleção (mas substitui um dos mesmos canais) |
| **Ctrl+clique** | Botões Flash do mixer | Deixam o flash ligado até o próximo clique |
| **Ctrl+clique** / **Shift+clique** | Fixtures, grupos e plano 2D (Programar e Patch), lista de cenas, blocos de uma super cena | Adiciona ou tira da seleção |
| **Alt+clique** / **Alt** ao desenhar | Cartões de Programar, plano 2D e sua legenda (Programar e Patch) | Tira da seleção |
| Roda do mouse | Plano 2D | Zoom |
| Arrastar com o botão direito ou o do meio | Plano 2D | Move a vista (clique duplo: centraliza-a) |
| Arrastar algo até uma borda | Grupos de Ao vivo, listas, playbacks, SHOW, plano 2D e linha do tempo | A vista se desloca sozinha enquanto você ficar na borda |
| Clique com o botão direito | Botão 15° do plano 2D | Gira para o outro lado |
| Clique com o botão direito, ou manter o dedo | Um fixture, um grupo de fixtures, uma cena de uma lista, uma aba de página… (em um cartão de Ao vivo ou um botão do SHOW, manter o dedo é pressioná-lo) | Abre o menu dele |
| Clique com o botão direito, ou o **⋯** dela | Uma macro de FX (Programar) | Abre o menu dela: favorita, mudar a forma, duplicar… |
| Clique com o botão direito | Botão do SHOW (ao vivo) | Para o que ele dispara (a cena, o grupo, o playback ou a paleta dele), também com GO; o de “Armar efeitos” os desarma |
| Manter pressionado “Desbloquear” | Show bloqueado | Desbloqueia |
| Manter pressionado 1 s | Botão “Parada de show” do SHOW, um pad ou uma tecla mapeados, a mão do celular, “Mantenha para tirar” | Ativa ou tira a parada de show |
