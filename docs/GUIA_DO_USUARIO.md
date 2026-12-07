# Guia do usuário

[English](USER_GUIDE.md) · **Português** · [Español](GUIA_DEL_USUARIO.md)

Manual completo do LOUDNA: o que cada parte da tela mostra, para que serve cada opção e os
conceitos de medição de loudness necessários para entender os números.

## Sumário

1. [O que é o LOUDNA](#1-o-que-é-o-loudna)
2. [Conceitos de loudness](#2-conceitos-de-loudness)
3. [Instalação e desinstalação](#3-instalação-e-desinstalação)
4. [Primeiros passos](#4-primeiros-passos)
5. [A janela principal](#5-a-janela-principal)
6. [Normas de entrega](#6-normas-de-entrega)
7. [Modo ao vivo](#7-modo-ao-vivo)
8. [Visualização principal](#8-visualização-principal)
9. [Coluna de leituras](#9-coluna-de-leituras)
10. [Medidores de pico, correlação e imagem estéreo](#10-medidores-de-pico-correlação-e-imagem-estéreo)
11. [Modo arquivo](#11-modo-arquivo)
12. [Configurações](#12-configurações)
13. [Plug-in VST3](#13-plug-in-vst3)
14. [OBS Studio](#14-obs-studio)
15. [Linha de comando](#15-linha-de-comando)
16. [Fluxos de trabalho recomendados](#16-fluxos-de-trabalho-recomendados)
17. [Solução de problemas](#17-solução-de-problemas)
18. [Arquivos e pastas do programa](#18-arquivos-e-pastas-do-programa)
19. [Privacidade](#19-privacidade)
20. [Glossário](#20-glossário)

---

## 1. O que é o LOUDNA

O LOUDNA é um medidor de **loudness**, ou seja, do volume que o ouvido percebe, e de
**true peak**, o pico real do sinal. Ele segue a ITU-R BS.1770-5 e a EBU R 128. Serve para
verificar se um áudio está no volume certo para o lugar onde será entregue: uma emissora de
TV, o Spotify, o YouTube, um podcast, um cinema ou uma transmissão ao vivo.

São três programas que medem da mesma forma:

| Parte | Para que serve |
|---|---|
| **Aplicativo** (standalone) | Medir em tempo real uma interface de áudio, o que o computador está tocando (loopback) ou uma fonte do OBS Studio, e analisar arquivos de áudio e vídeo |
| **Plug-in VST3** | Medir dentro de uma DAW, de um editor de vídeo ou de um programa de streaming, na trilha ou no barramento onde ele for inserido |
| **Analisador de linha de comando** (`loudna-analyze`) | Verificar muitos arquivos de uma vez, em scripts e no controle de qualidade automatizado |

**Por que medir loudness?** Emissoras e plataformas exigem um nível de loudness definido.
Se o áudio passa desse nível, ele é reprovado na entrega ou a plataforma abaixa o volume
automaticamente e o ganho de volume que você buscou na masterização se perde. Se fica abaixo,
o programa soa mais baixo que os outros. Os medidores de pico comuns (dBFS) não indicam o
volume percebido, só o nível máximo do sinal. O loudness, sim.

---

## 2. Conceitos de loudness

Esta seção explica os termos que aparecem na tela. Se você já conhece a EBU R 128, pule para
a [seção 4](#4-primeiros-passos).

### 2.1 Loudness, nível e pico

- **Pico (dBFS):** o maior valor de amostra do sinal. Indica se o sinal vai distorcer, mas não
  diz quão alto ele *soa*. Um bumbo seco e uma voz comprimida podem ter o mesmo pico e
  volumes percebidos muito diferentes.
- **Loudness:** uma medida da intensidade *percebida*. A BS.1770 aplica ao sinal um filtro que
  imita a sensibilidade do ouvido (a **ponderação K**: atenua os graves e realça um pouco os
  agudos), soma a energia dos canais e faz a média no tempo.

### 2.2 Unidades: LUFS, LKFS, LU e dBTP

| Unidade | Significado |
|---|---|
| **LUFS** | *Loudness Units relative to Full Scale*. Nome usado pela EBU. Quanto mais perto de 0, mais alto. Uma TV europeia pede -23 LUFS; a música em streaming fica perto de -14 LUFS |
| **LKFS** | *Loudness, K-weighted, relative to Full Scale*. Nome usado pela ITU e pela ATSC. **É exatamente a mesma grandeza que o LUFS**: -24 LKFS = -24 LUFS |
| **LU** | *Loudness Unit*. Uma diferença de loudness. 1 LU equivale a 1 dB. No LOUDNA, a unidade "LU" mostra cada valor **relativo ao alvo da norma**: 0 LU está no alvo, +2 LU está 2 dB acima |
| **dBTP** | *Decibels True Peak*. O nível de true peak (veja 2.5) relativo ao fundo de escala |

### 2.3 As três janelas de tempo: momentâneo, curto prazo e integrado

O loudness é sempre uma média em algum intervalo. A EBU define três:

| Medida | Janela | Para que serve |
|---|---|---|
| **Momentâneo (M)** | Últimos 400 ms, atualizado 10 vezes por segundo | Reação rápida: picos de volume, gritos, explosões. É o que o ponteiro do radar e a lâmpada "Alto" acompanham |
| **Curto prazo (S)** | Últimos 3 s, atualizado 10 vezes por segundo | O volume "de agora", como o ouvido sente uma frase ou um trecho de música. É o que o radar desenha e o que as normas com limite de curto prazo verificam |
| **Integrado (I)** | Do último **Zerar** até agora (ou o arquivo inteiro) | O loudness do **programa inteiro**. É o número que as normas de entrega cobram. No LOUDNA aparece como **Loudness do programa** |

O LOUDNA também mede o **loudness deslizante (10 s)**, a média dos últimos 10 segundos,
útil para acompanhar uma tendência sem a agitação do curto prazo.

### 2.4 Gating: por que o silêncio não abaixa o integrado

Se o integrado fosse uma média simples, as pausas e os silêncios puxariam o valor para baixo
e um programa com muitas pausas pareceria mais baixo do que soa. Por isso a BS.1770 usa dois
**gates** (portões):

1. **Gate absoluto (-70 LUFS):** blocos mais baixos que isso (praticamente silêncio) são
   ignorados.
2. **Gate relativo (-10 LU):** depois do primeiro gate, blocos mais de 10 LU abaixo da média
   também são ignorados.

O integrado representa, assim, as partes do programa que realmente são ouvidas.

### 2.5 True peak e sample peak

O sinal digital é guardado em amostras, mas o sinal analógico reconstruído entre duas amostras
pode passar do valor de ambas. Esses **picos entre amostras** (*inter-sample peaks*) não
aparecem num medidor de pico comum, mas podem distorcer no conversor digital-analógico ou na
codificação em MP3, AAC ou Opus.

O **true peak** é medido com sobreamostragem (pelo menos 4 vezes a 48 kHz), o que revela esses
picos. Por isso as normas limitam o true peak em -1 dBTP, -2 dBTP ou até -3 dBTP, e não em
0 dBFS: a margem evita distorção quando o áudio é convertido ou comprimido com perdas.

O **sample peak** (pico de amostra, em dBFS) é o maior valor de amostra, sem sobreamostragem.
Ele aparece na saída da linha de comando.

### 2.6 Faixa de loudness (LRA)

A **LRA** (*Loudness Range*, EBU Tech 3342) mede quanto o loudness **varia** ao longo do
programa, em LU. Ela pega os valores de curto prazo, descarta o silêncio (gate absoluto de
-70 LUFS e relativo de -20 LU) e calcula a distância entre o percentil 10 e o percentil 95. Os
extremos ficam de fora, então um único estrondo não aumenta a LRA.

- **LRA baixa (até 5 LU):** áudio muito uniforme. É o caso de comerciais, rádio comprimido e
  música pop masterizada alta.
- **LRA média (5 a 15 LU):** a maioria dos programas de TV e da música com dinâmica.
- **LRA alta (acima de 15 LU):** filmes, música clássica. Em casa ou no celular, o ouvinte
  pode ter de mexer no volume o tempo todo.

Algumas normas limitam a LRA. A Portaria 354 brasileira, por exemplo, exige até 15 LU.

### 2.7 PLR: relação pico/loudness

**PLR** (*Peak to Loudness Ratio*) é o true peak máximo menos o loudness integrado. Indica
quanto espaço os picos têm acima do volume médio:

- **PLR alto (acima de 15 dB):** áudio dinâmico, com transientes preservados.
- **PLR baixo (abaixo de 8 dB):** áudio muito comprimido ou limitado.

### 2.8 Normas de entrega e normalização

Uma **norma de entrega** define:

- o **alvo**: o loudness integrado esperado (por exemplo -23 LUFS);
- a **tolerância**: quanto o integrado pode ficar acima ou abaixo do alvo (por exemplo ±0,5 LU);
- o **true peak máximo** (por exemplo -1 dBTP);
- às vezes outros limites: LRA máxima e máximos ou mínimos de curto prazo ou de momentâneo.

As plataformas de streaming fazem a **normalização**: medem o loudness de cada faixa e
abaixam o volume das que estão acima do nível de referência. Algumas também aumentam o das
que estão abaixo. Por isso, masterizar acima da referência não deixa a música mais alta na
plataforma; só tira dinâmica dela.

### 2.9 Ponderação de canais e layouts

Na soma dos canais, a BS.1770-5 dá um peso a cada canal conforme a posição dele:

| Posição do canal | Peso |
|---|---|
| LFE (subwoofer) | Excluído da medição |
| Laterais e surrounds (elevação abaixo de 30° e azimute entre 60° e 120°, como Ls/Rs a ±110°) | 1,41 (cerca de +1,5 dB) |
| Todas as outras (frontais L/C/R, surrounds traseiros a ±135°, canais de altura) | 1,0 |

O LOUDNA aplica esses pesos automaticamente em mono, estéreo, 5.1, 7.1, 7.1.4, 9.1.6 e em
qualquer layout de até 32 canais.

### 2.10 Downmix

Quem assiste a um programa 5.1 num aparelho estéreo, ou a um programa estéreo numa caixinha
mono, ouve um **downmix**: os canais somados em menos canais. Dependendo da mixagem, o downmix
pode soar mais alto ou mais baixo que o original. O LOUDNA mede essa diferença como
**desvio do downmix** (veja a [seção 12.5](#125-aba-downmix)).

### 2.11 Correlação e imagem estéreo

- **Correlação de fase:** compara o canal esquerdo com o direito. +1 = os dois são iguais (mono).
  0 = sem relação (estéreo muito largo). Valores negativos = os canais se cancelam: em mono,
  partes do som somem.
- **Imagem estéreo:** mostra para que lado o som pende e quão largo ele é.

### 2.12 Espectro

O **analisador de espectro** divide o som em bandas de frequência (dos graves aos agudos) e
mostra o nível de cada uma. Ajuda a achar excesso de graves, falta de brilho ou ressonâncias.

### 2.13 ADM e áudio imersivo

Mixagens imersivas (como as de Dolby Atmos) podem ser baseadas em **objetos**: sons com
posição no espaço em vez de canais fixos. O **ADM** (*Audio Definition Model*, ITU-R BS.2076)
descreve esses objetos dentro de um arquivo BWF/WAV. Como objetos não têm canais fixos, eles
precisam primeiro ser **renderizados**, isto é, convertidos para um layout de alto-falantes,
antes de serem medidos. O LOUDNA faz isso com o renderizador aberto ITU-R BS.2127 (veja a
[seção 11.9](#119-layouts-e-áudio-imersivo)).

---

## 3. Instalação e desinstalação

### Instalar

1. Execute o instalador e escolha o idioma. Ele também passa a ser o idioma do programa (você
   pode mudar depois em **Configurações > Geral > Idioma**).
2. Leia e aceite os termos de uso.
3. Escolha os componentes:
   - **Aplicativo**: o medidor standalone;
   - **Plug-in VST3**: instalado na pasta VST3 comum do sistema;
   - **Analisador de linha de comando**: `loudna-analyze`;
   - **Filtro do OBS Studio**: para medir fontes do OBS (veja a [seção 14](#14-obs-studio)).
4. Confirme as pastas. Os padrões são a pasta de programas e a pasta VST3 comum do sistema.

Arquivos de vídeo e os codecs de áudio mais comuns já funcionam depois da instalação. Não é
preciso instalar mais nada.

**Sistemas:** Windows 10/11 64 bits. Linux (Debian/Ubuntu x64) e macOS estão planejados.

### Desinstalar

Em **Configurações do Windows > Aplicativos**. Depois de remover o programa, o desinstalador
pergunta se você também quer apagar (nada vem marcado):

- **configurações, normas salvas e log de diagnóstico** (`%APPDATA%\LOUDNA`);
- **arquivos gerados**: logs de medição e relatórios salvos na pasta padrão
  (`Documentos\LOUDNA`). Se você escolheu outra pasta para os logs, só os arquivos
  `live-*.csv` dessa pasta são apagados.

---

## 4. Primeiros passos

### Medir uma música ou um vídeo pronto

1. Abra o LOUDNA e clique em **ARQUIVO** na barra superior.
2. Arraste o arquivo para a janela ou clique em **+**.
3. Escolha a norma na lista da barra superior (por exemplo **Spotify** ou **EBU R 128**).
4. Quando a situação mudar para **Analisado**, selecione o arquivo e veja o resultado na barra
   inferior: **Conforme**, **Próximo do limite** ou **Não conforme**.

### Medir o que está tocando no computador

1. Clique em **AO VIVO**.
2. Na lista de entradas, escolha **Loopback: saída padrão**.
3. Toque o áudio (navegador, player, DAW) e clique em **Zerar** no início do trecho que quer
   medir.

### Medir a interface de áudio

1. Clique em **AO VIVO** e escolha a interface na lista de entradas.
2. Em **Configurações > Geral > Configurações do dispositivo de áudio...**, confira os canais
   de entrada, a taxa de amostragem e o buffer.
3. Clique em **Zerar** no início do programa.

---

## 5. A janela principal

![Modo ao vivo: radar de loudness, leituras e medidores de true peak](images/pt-BR/live.png)

A janela tem três faixas: a barra superior, a área central e a barra inferior.

### 5.1 Barra superior

Da esquerda para a direita:

| Controle | O que faz |
|---|---|
| **AO VIVO / ARQUIVO** | Alterna entre o modo ao vivo (medição em tempo real) e o modo arquivo (análise de arquivos). Só no aplicativo; o plug-in mede sempre ao vivo |
| **Visualização principal** | Escolhe o que a área maior da janela mostra: Radar, Histórico de loudness, Barras, Distribuição de loudness, Analisador de espectro ou Vectorscópio ([seção 8](#8-visualização-principal)) |
| **Entrada** | Só no aplicativo, no modo ao vivo. Escolhe a fonte de áudio: dispositivo, loopback ou fonte do OBS ([seção 7.1](#71-escolher-a-entrada)) |
| **Norma** | A norma de entrega usada para o alvo, os limites e as cores de conformidade. Passe o mouse sobre ela para ver de onde vêm os valores ([seção 6](#6-normas-de-entrega)) |
| **Engrenagem** | Abre a janela de configurações, com todas as opções do programa ([seção 12](#12-configurações)) |

### 5.2 Área central

Mostra a tela do modo atual:

- **Modo ao vivo:** a visualização principal, a coluna de leituras, os medidores de pico, a
  correlação e a imagem estéreo.
- **Modo arquivo:** a lista de arquivos (pool de mídia) e os detalhes do arquivo selecionado.

### 5.3 Barra inferior

| Item | O que mostra ou faz |
|---|---|
| **Pausar** | Modo ao vivo. Interrompe a medição sem apagar os resultados. Clique de novo para continuar. Útil para pular um intervalo comercial que não faz parte do programa |
| **Zerar** | Modo ao vivo. Apaga todas as medições (integrado, LRA, máximos, contadores, histórico) e recomeça. Use no início de cada programa |
| **Log** | Modo ao vivo. Grava as leituras num arquivo CSV enquanto estiver ligado ([seção 7.5](#75-log-de-medição-csv)) |
| **Situação do áudio** | O que está chegando: "Aguardando áudio", "recebendo áudio", "silêncio: nada está tocando nesta saída" (loopback) e, no plug-in, o transporte do host ("tocando" / "parado") |
| **Falhas de áudio** | Quantas vezes o buffer de áudio falhou (*dropouts*). Se esse número aumentar, aumente o buffer ([seção 17](#17-solução-de-problemas)) |
| **Alvo** | O alvo da norma escolhida, por exemplo "Alvo -23 LUFS" |
| **Monitor** | Botão de alto-falante e volume: envia o áudio para o dispositivo de saída, para você ouvir ([seção 7.4](#74-monitor)) |
| **Resultado** | **Conforme** (verde), **Próximo do limite** (âmbar) ou **Não conforme** (vermelho). Só aparece depois que existe um loudness integrado |
| **Seguir transporte / Zerar ao tocar** | Só no plug-in ([seção 13](#13-plug-in-vst3)) |

---

## 6. Normas de entrega

![Lista de normas de entrega, agrupada por categoria, com barra de rolagem](images/pt-BR/standards.png)

### 6.1 Para que serve a norma escolhida

A norma define:

- o **alvo** mostrado na barra inferior e no centro do radar (às 12 horas);
- a **faixa de tolerância** (verde) no radar e no histórico;
- as **cores** das leituras e o **resultado** da barra inferior;
- o **limite de true peak** que acende a lâmpada **Pico** e marca os medidores de pico (por
  padrão);
- os **limites de curto prazo** (linhas tracejadas e contagem "Acima / abaixo"), quando a
  norma os define;
- a referência usada pelas leituras em **LU** e pela leitura **Ganho até o alvo**.

Trocar a norma não muda a medição, só a comparação. Você pode trocar a qualquer momento,
inclusive com um arquivo já analisado, sem analisar de novo.

### 6.2 Predefinições

A lista agrupa as predefinições por categoria. Passe o mouse sobre a lista para ver de onde vêm
os valores da predefinição escolhida: especificação oficial ou nível amplamente divulgado.

| Norma | Alvo | Tolerância | True peak máx. | Outros limites |
|---|---|---|---|---|
| **Radiodifusão** | | | | |
| EBU R 128 | -23 LUFS | ±0,5 LU | -1 dBTP | |
| EBU R 128 (ao vivo) | -23 LUFS | ±1 LU | -1 dBTP | |
| EBU R 128 s1 (formato curto / comerciais) | -23 LUFS | ±0,5 LU | -1 dBTP | curto prazo máx. -18 LUFS |
| ATSC A/85 (EUA) | -24 LKFS | ±2 dB | -2 dBTP | |
| Brasil - Portaria MC 354/2012 | -23 LKFS | ±2 LU | – | LRA ≤ 15 LU |
| Brasil - comerciais de TV (entrega) | -23 LUFS | +0 / -1 LU | -3 dBTP | LRA ≤ 8 LU |
| OP-59 (Austrália) | -24 LKFS | ±1 LU | -2 dBTP | |
| ARIB TR-B32 (Japão) | -24 LKFS | ±1 LU | -1 dBTP | |
| **Streaming** | | | | |
| Streaming - música | -14 LUFS | ±1 LU | -1 dBTP | |
| Streaming - voz / podcast | -16 LUFS | ±1 LU | -1 dBTP | AES TD1004 |
| **Plataformas de streaming - áudio** | | | | |
| Spotify | -14 LUFS | ±1 LU | -1 dBTP | oficial |
| Spotify (Alto) | -11 LUFS | ±1 LU | -2 dBTP | ajuste "Alto" do app |
| Apple Music | -16 LUFS | ±1 LU | -1 dBTP | nível medido |
| Apple Podcasts | -16 LKFS | ±1 LU | -1 dBTP | oficial |
| YouTube Music | -14 LUFS | ±1 LU | -1 dBTP | nível medido |
| Deezer | -15 LUFS | ±1 LU | -1 dBTP | |
| TIDAL | -14 LUFS | ±1 LU | -1 dBTP | |
| Amazon Music | -14 LUFS | ±1 LU | -2 dBTP | |
| **Plataformas de streaming - vídeo** | | | | |
| YouTube | -14 LUFS | ±1 LU | -1 dBTP | nível medido |
| Netflix | -27 LKFS | ±2 LU | -2 dBTP | com gate de diálogo (veja abaixo) |
| Prime Video | -24 LKFS | ±2 LU | -2 dBTP | segue a ATSC A/85 |
| HBO Max | -24 LKFS | ±2 LU | -2 dBTP | oficial |
| Vimeo | -16 LUFS | ±1 LU | -1 dBTP | referência da AES TD1004 |
| **Música** | | | | |
| Música - referência | -18 LUFS | ±2 LU | -1 dBTP | produção de música dinâmica |

**Atenção:**

- **Netflix** mede o loudness **com gate de diálogo**, ou seja, só nos trechos de fala. O
  LOUDNA mede o programa inteiro, então uma mixagem com música e efeitos altos lê mais alto
  aqui. Use a predefinição como guia e confirme o nível do diálogo com uma ferramenta com gate
  de diálogo antes da entrega.
- **A especificação de cada projeto sempre prevalece.** Confira a revisão atual de cada norma
  antes de uma entrega contratual ou regulatória. As fontes estão em
  [STANDARDS.md](STANDARDS.md).

### 6.3 Cores de conformidade

Cada leitura que a norma limita recebe um marcador colorido:

| Cor | Resultado | Critério |
|---|---|---|
| Verde | **Conforme** | Dentro do limite |
| Âmbar | **Próximo do limite** | A menos de 0,5 LU (ou dB) do limite |
| Vermelho | **Não conforme** | Fora do limite |

O **resultado** da barra inferior reúne todas as verificações da norma e só aparece quando
já existe um loudness integrado, o que exige alguns segundos de áudio acima do gate.

### 6.4 Norma personalizada

**Personalizado** (último item da lista) é a sua própria norma, para especificações que não
estão na lista. Os valores são definidos em **Configurações > Norma personalizada**
([seção 12.4](#124-aba-norma-personalizada)). As normas que você salvar com um nome também
aparecem na lista.

---

## 7. Modo ao vivo

Mede em tempo real a entrada de áudio escolhida. Use para mixagem, masterização, transmissão
ao vivo, gravação de podcast ou para conferir o que está tocando no computador.

### 7.1 Escolher a entrada

A lista de entradas (barra superior) mostra:

- **Dispositivos de áudio:** todas as interfaces e placas encontradas, agrupadas por tipo de
  driver. No Windows: Windows Audio (WASAPI), DirectSound e ASIO. Todo driver ASIO instalado
  aparece (o da sua interface, um ASIO genérico etc.), sem configuração extra.
- **Loopback: ...:** o que uma saída do computador está tocando ([seção 7.2](#72-loopback)).
- **OBS: nome da fonte:** fontes do OBS Studio que têm o filtro LOUDNA
  ([seção 14](#14-obs-studio)).

A lista é lida de novo sempre que é aberta: um dispositivo conectado ou um driver instalado
com o programa aberto também aparece.

Os canais de entrada, a taxa de amostragem, o buffer e o dispositivo de saída ficam em
**Configurações > Geral > Configurações do dispositivo de áudio...**.

### 7.2 Loopback

Os itens **Loopback: ...** (aplicativo, Windows) medem o que um dispositivo de saída está
tocando: navegador, player, aplicativo de streaming ou de reunião, ou a mixagem inteira do
sistema. Não precisa de cabo virtual.

- **Loopback: saída padrão** acompanha a saída padrão do Windows quando você a troca.
- Quando nada está tocando, o silêncio é medido e o tempo de medição continua correndo. Depois
  de 3 s de silêncio a barra de status avisa ("silêncio: nada está tocando nesta saída"):
  confira se o som está indo para a saída escolhida.
- Um driver ASIO (inclusive o ASIO4ALL) ou o modo exclusivo do WASAPI tira a placa de som do
  Windows e silencia os outros programas. Por isso, ao escolher uma entrada loopback, o
  dispositivo do próprio LOUDNA volta para o Windows Audio compartilhado.

**Usos típicos:** conferir o loudness de uma música no Spotify ou no YouTube, medir o áudio de
uma videochamada, medir a saída de uma DAW sem inserir plug-in.

### 7.3 Fontes do OBS

Veja a [seção 14](#14-obs-studio).

### 7.4 Monitor

O botão de **alto-falante** na barra inferior envia a entrada para o dispositivo de saída, para
você ouvir. O controle deslizante ao lado ajusta o volume.

- Começa **desligado**, para evitar microfonia quando a entrada é um microfone.
- Com uma entrada loopback você já ouve a própria saída: deixe o monitor desligado.
- O volume do monitor não altera a medição.

### 7.5 Log de medição (CSV)

O botão **Log** grava as leituras num arquivo CSV enquanto estiver ligado. Cada linha tem:
hora, momentâneo, curto prazo, integrado, faixa de loudness, true peak máximo, loudness
deslizante, desvio do downmix, acima e abaixo.

- Intervalo entre linhas: 100 ms, 1 s (padrão) ou 10 s, em **Configurações > Geral**.
- Pasta: por padrão `Documentos\LOUDNA\Logs`; outra pode ser escolhida em
  **Configurações > Geral**. A pasta é criada quando o primeiro log começa.
- Os arquivos se chamam `live-*.csv`. A dica do botão mostra o arquivo que está sendo gravado.

**Para que serve:** provar o nível de uma transmissão (comprovação para a emissora ou para o
cliente), acompanhar horas de programação ou levar os dados para uma planilha.

### 7.6 Pausar e Zerar

- **Pausar** interrompe a medição e mantém os resultados. Use para deixar de fora um trecho que
  não faz parte do programa (intervalo, ensaio).
- **Zerar** apaga tudo e recomeça. **Use Zerar no início de cada programa**, senão o integrado
  mistura o programa atual com o que tocou antes.

---

## 8. Visualização principal

| Histórico | Espectro |
|---|---|
| ![Histórico](images/pt-BR/history.png) | ![Espectro](images/pt-BR/spectrum.png) |

A caixa **Visualização principal** (barra superior) escolhe o que a área maior da janela
mostra. A escolha fica salva e vale para o modo ao vivo e o modo arquivo. A coluna de
leituras, os medidores de pico, a correlação e a imagem estéreo continuam visíveis em todas
as visualizações.

### 8.1 Radar

Mostra o loudness de curto prazo num histórico circular e o loudness momentâneo no anel externo.
É a visualização mais usada em radiodifusão, porque mostra numa só olhada como o programa se
comportou nos últimos minutos.

**Como ler:**

- **Ponteiro:** gira como um relógio. Cada volta cobre o tempo escolhido em
  **Configurações > Medidores > Radar: tempo por volta** (1 min, 5 min (padrão), 15 min, 1 h,
  4 h ou 24 h). No modo arquivo, o arquivo inteiro ocupa uma volta.
- **Área preenchida:** a distância ao centro é o loudness de **curto prazo** em relação ao alvo.
  Quanto mais longe do centro, mais alto.
- **Cores da área:**

  | Cor | Significado |
  |---|---|
  | Azul | Bem abaixo do alvo |
  | Verde-água | Abaixo do alvo |
  | Verde | No alvo |
  | Amarelo | Acima do alvo |
  | Vermelho | Bem acima do alvo |

- **Anéis:** ficam a 6 LU um do outro por padrão, com 6 anéis abaixo do alvo e 2 acima (de -36 a
  +12 LU). **Configurações > Medidores > Radar: LU entre anéis** muda o espaçamento de 3 a 12
  LU: com 3 LU, a escala vai de -18 a +6 LU, para ver de perto programas mantidos perto do alvo.
- **Anel externo (mostrador momentâneo):** um arco que acompanha o loudness **momentâneo**. O
  alvo fica às 12 horas e +18 LU às 3 horas. Escolha **+9 LU** em
  **Configurações > Medidores > Radar: faixa do mostrador momentâneo** para uma escala mais fina.
- **Anéis tracejados:** máximo (vermelho) e mínimo (azul) de curto prazo da norma, quando ela os
  define (por exemplo EBU R 128 s1). Podem ser desligados em
  **Configurações > Medidores > Limites de curto prazo nos gráficos**.
- **Lâmpada Pico:** acende quando o true peak passa do nível de alerta (o limite da norma por
  padrão, ou um nível à sua escolha) e fica acesa pelo tempo de retenção configurado.
- **Lâmpada Alto:** acende quando o momentâneo passa do alvo pelo valor configurado (8 LU por
  padrão). Avisa sobre trechos muito mais altos que o resto, como gritos, explosões ou vinhetas
  estouradas.

### 8.2 Histórico de loudness

Um gráfico de linhas ao longo do tempo:

- **linha grossa:** loudness de curto prazo;
- **linha fina:** loudness momentâneo;
- **faixa de tolerância** em torno do **alvo**;
- **linha do integrado**, para ver se o programa como um todo está no alvo;
- limites de curto prazo da norma, quando houver.

**Para que serve:** ver a evolução de um programa e localizar o momento exato em que algo
subiu ou caiu demais.

### 8.3 Barras

Medidores de barra para o loudness **momentâneo**, de **curto prazo** e **integrado**, a
**faixa de loudness** e o **true peak máximo**. É o formato tradicional dos medidores de
console. Útil em janelas pequenas ou para ver todos os valores lado a lado.

### 8.4 Distribuição de loudness

Um histograma: quanto tempo o programa passou em cada nível de curto prazo. Mostra também:

- a **faixa de loudness**: a área entre o percentil 10 e o percentil 95, a mesma da LRA;
- o **tempo dentro da tolerância**: a porcentagem do tempo em que o curto prazo esteve dentro
  da faixa da norma.

**Para que serve:** entender a dinâmica do programa. Um histograma estreito e alto indica áudio
uniforme; um largo indica áudio dinâmico. Também mostra se o programa passou a maior parte do
tempo no alvo ou se só a média ficou no alvo.

### 8.5 Analisador de espectro

Analisador em tempo real de 20 Hz a 20 kHz:

- **31 bandas** (1/3 de oitava, padrão) ou **10 bandas** (oitava);
- **resposta**: lenta (1 s), rápida (125 ms, padrão) ou impulso (subida 35 ms, queda 1,5 s);
- **retenção de pico** opcional: marca o maior nível recente de cada banda;
- **escala** manual ou automática.

Mostra a soma dos dois primeiros canais. **Passe o mouse sobre uma banda** para ler a frequência
e o nível. Os ajustes ficam em **Configurações > Analisadores**
([seção 12.6](#126-aba-analisadores)).

No modo arquivo, o espectro precisa do próprio áudio: pressione **play** para vê-lo.

### 8.6 Vectorscópio

Mostra a imagem estéreo como uma nuvem de pontos:

- **eixo vertical:** sinal mono (esquerdo igual ao direito);
- **eixo horizontal:** sinal fora de fase (esquerdo oposto ao direito);
- uma nuvem estreita e vertical indica som quase mono; uma nuvem larga indica estéreo amplo;
  uma nuvem deitada na horizontal indica problema de fase.

Escala fixa (a borda do círculo é um nível de 0 a -24 dBFS) ou ganho automático (lento ou
rápido, padrão), que amplia programas baixos para que a imagem sempre preencha a tela. No modo
arquivo, pressione **play** para vê-lo.

---

## 9. Coluna de leituras

A coluna ao lado da visualização principal mostra **seis valores**, escolhidos e ordenados em
**Configurações > Leituras** ([seção 12.3](#123-aba-leituras)).

### 9.1 Leituras disponíveis

| Leitura | O que mostra | Para que serve |
|---|---|---|
| **Loudness do programa** | Loudness integrado, com gating, desde o último Zerar (ou do arquivo inteiro) | O número principal da entrega. É ele que precisa ficar no alvo |
| **True peak máx.** | Maior pico real, com sobreamostragem (dBTP) | Verificar se o limite de pico da norma foi respeitado |
| **Loudness máx. (S)** ou **(M)** | Maior valor de curto prazo ou de momentâneo desde o Zerar. Qual dos dois se escolhe em **Configurações > Medidores** | Normas para comerciais (como a EBU R 128 s1) limitam o curto prazo máximo |
| **Faixa de loudness** | LRA (EBU Tech 3342), em LU | Saber se o programa é dinâmico demais para o meio de entrega |
| **Pico/loudness (PLR)** | True peak máx. menos loudness do programa | Avaliar compressão e dinâmica |
| **Curto prazo (3 s)** | Valor atual de curto prazo | Acompanhar o volume em tempo real enquanto mixa |
| **Momentâneo (400 ms)** | Valor momentâneo atual | Ver picos de volume rápidos |
| **Loudness deslizante (10 s)** | Loudness dos últimos 10 segundos | Tendência recente, mais estável que o curto prazo |
| **Desvio do downmix** | Loudness do downmix estéreo (fonte multicanal) ou mono (fonte estéreo) menos a fonte, em LU | Prever se o programa vai soar mais alto ou mais baixo em aparelhos estéreo ou mono |
| **Ganho até o alvo** | Quantos dB aplicar para o loudness do programa chegar ao alvo | Corrigir o nível de um arquivo: aplique esse ganho e meça de novo |
| **Acima / abaixo** | Quantas vezes o curto prazo passou do máximo da norma ou caiu abaixo do mínimo. Mostra "-" no lado cujo limite a norma não define | Contar violações em normas que limitam o curto prazo |

**Padrão:** Loudness do programa, True peak máx., Loudness máx., Faixa de loudness, PLR,
Curto prazo.

### 9.2 Unidade e cores

- Os valores de loudness aparecem em **LUFS**, **LKFS** ou **LU relativo ao alvo**, conforme
  **Configurações > Medidores > Unidade de loudness**.
- O **marcador colorido** ao lado de um valor mostra a conformidade com a norma escolhida
  ([seção 6.3](#63-cores-de-conformidade)).
- Um travessão (—) indica que o valor ainda não existe, por exemplo o integrado nos primeiros segundos
  ou antes de o áudio passar do gate.

### 9.3 No modo arquivo

- **Sem cursor (leituras do arquivo inteiro):** curto prazo, momentâneo e deslizante mostram
  seus **máximos** no arquivo, e o desvio do downmix é calculado sobre o programa inteiro.
- **Com cursor (leituras no cursor):** os valores mostram o arquivo do início até o cursor, e a
  última leitura passa a ser o **curto prazo no cursor** ([seção 11.6](#116-reprodução-e-cursor)).

---

## 10. Medidores de pico, correlação e imagem estéreo

### 10.1 Medidores de pico

- Uma barra segmentada **por canal** mostra o **true peak**.
- **Retenção de pico:** a marca do maior valor fica parada pelo tempo escolhido em
  **Configurações > Medidores > Medidores de pico: tempo de retenção** (desligado, 1, 2 (padrão),
  3, 5 ou 10 s, ou até zerar).
- **Linha vermelha:** o nível de alerta. Por padrão é o limite de true peak da norma; pode ser
  um nível fixo ou ficar desligada (**Configurações > Medidores > Lâmpada "Pico" e marca nos
  medidores de pico**).
- **Ordem dos canais:** ITU (L R C LFE Ls Rs, padrão) ou cinema (L C R Ls Rs LFE), em
  **Configurações > Analisadores**. Só a exibição muda; a medição é a mesma.
- **No modo arquivo:** parado, cada barra mostra o true peak máximo do canal no arquivo inteiro;
  durante a reprodução, acompanha o áudio que está tocando.

### 10.2 Correlação

| Valor | Significado |
|---|---|
| **+1** | Esquerdo e direito iguais: sinal mono |
| **Entre 0 e +1** | Estéreo normal. A maioria das mixagens fica entre +0,3 e +0,9 |
| **Perto de 0** | Estéreo muito largo, pouca coisa em comum entre os canais |
| **Negativo** | Inversão de fase: em mono, partes do som se cancelam. Verifique cabos, microfones e efeitos estéreo |

É calculada entre os dois primeiros canais. Em layouts surround aparece também uma linha
**Ls/Rs** para o par surround.

### 10.3 Imagem estéreo

Um triângulo que se inclina para o lado mais forte. Um triângulo alto indica sinal mono e um
baixo indica sinal largo. Ajuda a perceber uma mixagem que pende para um lado.

---

## 11. Modo arquivo

Analisa arquivos de áudio e de vídeo mais rápido que o tempo real, sem precisar tocá-los. Use
para o controle de qualidade de masters, episódios, comerciais e entregas.

![Modo arquivo: pool de mídias, radar, leituras e linha do tempo](images/pt-BR/file.png)

### 11.1 Adicionar arquivos

- Clique em **+** (Adicionar) ou **arraste arquivos e pastas** para a janela. Uma pasta traz
  todos os arquivos dela, inclusive os das subpastas.
- Passe o mouse sobre um arquivo para ver o caminho completo.

### 11.2 Situações de um arquivo

| Situação | Significado |
|---|---|
| **Pendente** | Na fila, aguardando a vez |
| **Analisando** (com porcentagem) | Sendo analisado |
| **Analisado** | Terminado; selecione-o para ver os detalhes |
| **Cancelado** | A análise foi interrompida por você |
| **Erro** | O arquivo não pôde ser lido. Passe o mouse para ver o motivo (formato não suportado, arquivo danificado, sem áudio) |

### 11.3 Botões da lista

| Botão | O que faz |
|---|---|
| **Adicionar** (+) | Abre a janela para escolher arquivos |
| **Remover** | Tira o arquivo selecionado da lista (ou tecla **Delete**). O arquivo no disco não é apagado |
| **Analisar** | Um menu: analisar de novo o arquivo selecionado, analisar os que falharam ou foram interrompidos, ou analisar todos. Também para as análises em andamento |
| **Pausar / Retomar** | As análises em andamento esperam onde estão e nenhuma nova começa. Útil para liberar o processador por um momento |
| **Limpar** | Remove todos os arquivos da lista (pede confirmação; as análises em andamento param) |

**Clique com o botão direito** num arquivo (ou na parte vazia da lista) para ter as mesmas
ações num menu: adicionar arquivos, analisar (o selecionado, os que falharam ou foram
interrompidos, todos), pausar ou retomar, parar as análises em andamento, **mostrar na pasta**,
remover e limpar a lista.

### 11.4 Análises simultâneas

Vários arquivos são analisados ao mesmo tempo: 2 por padrão, de 1 a 8 em
**Configurações > Geral > Modo arquivo: análises simultâneas**. Mais análises terminam uma
lista longa antes, mas usam mais processador, memória e disco. Em notebook ou durante uma
gravação, mantenha 1 ou 2.

### 11.5 Detalhes do arquivo

Ao selecionar um arquivo analisado, a área à direita mostra:

- **Cabeçalho:** formato (contêiner), codec, layout de canais, taxa de amostragem, duração e
  avisos. Por exemplo: arquivo danificado, codec com objetos imersivos, ADM renderizado ou
  "apenas os primeiros 32 canais são medidos".
- **Faixa de áudio:** só em arquivos com várias trilhas de áudio ([seção 11.8](#118-formatos-e-faixas-de-áudio)).
- **Exportar...:** salva relatórios ([seção 11.7](#117-exportar)).
- **Visualização principal:** o radar mostra o arquivo inteiro numa volta. As outras
  visualizações também estão disponíveis.
- **Coluna de leituras:** as mesmas do modo ao vivo, com o título "Leituras do arquivo inteiro"
  ou "Leituras no cursor".
- **Medidores de pico, correlação e imagem estéreo** ([seção 10](#10-medidores-de-pico-correlação-e-imagem-estéreo)).
- **Linha do tempo:**
  - em vídeos, miniaturas de quadros; em arquivos só de áudio, uma colcheia e o formato;
  - a forma de onda;
  - as curvas de curto prazo (amarela) e de momentâneo (azul);
  - a faixa de tolerância do alvo;
  - os trechos **acima** (vermelho) ou **abaixo** (azul) dos limites de curto prazo da norma;
  - enquanto o arquivo é analisado, a forma de onda e as curvas aparecem aos poucos e a parte
    ainda não analisada fica sombreada;
  - ao passar o mouse, aparecem o tempo e os valores daquele ponto.

### 11.6 Reprodução e cursor

- **Reproduzir / pausar** toca o arquivo selecionado.
- **Parar** volta aos resultados do arquivo inteiro.
- **Clique ou arraste na linha do tempo** para levar o cursor até aquele momento. A
  visualização principal e as leituras passam a mostrar o arquivo **até o cursor** ("Leituras no
  cursor"). Assim você vê como estava a medição naquele ponto, como se tivesse medido ao vivo
  até ali. A última leitura passa a ser o curto prazo no cursor.
- O **alto-falante** e o controle deslizante ao lado dos botões de reprodução ligam e desligam a
  escuta e ajustam o volume. No modo arquivo a escuta já começa ligada; o volume é o mesmo do
  modo ao vivo.
- Arquivos multicanal são convertidos para estéreo **só para a escuta**; a medição não muda.
- O espectro e o vectorscópio precisam do próprio áudio e por isso só mostram o arquivo durante
  a reprodução. Os medidores de pico, a correlação e a imagem estéreo acompanham o áudio que
  está tocando.

### 11.7 Exportar

**Exportar...** (canto superior direito dos detalhes, só em arquivos analisados) salva:

| Formato | Conteúdo | Para que serve |
|---|---|---|
| **Relatório (HTML)** | Formato do arquivo, norma, cada leitura com seu limite e resultado, acima / abaixo e o gráfico de loudness | Enviar ao cliente, à emissora ou anexar à entrega. Abre no navegador; imprima em PDF a partir dele se precisar. Nada é carregado da internet |
| **Medição a cada 100 ms (CSV)** | Momentâneo, curto prazo, deslizante, true peak e desvio do downmix a cada 100 ms | Planilhas, gráficos próprios, outras ferramentas |
| **Dados da análise (JSON)** | Arquivo, norma, leituras, resultados, acima / abaixo e cada passo de 100 ms | Scripts, sistemas de gerenciamento de mídia, automação |
| **Dados da análise, só o resumo (JSON)** | O mesmo, sem os passos de 100 ms | Quando só o resultado interessa |

No JSON, as chaves são identificadores fixos em inglês, os números usam ponto decimal e `null`
quer dizer "não disponível", para que scripts e outros programas possam ler.

Os relatórios vão por padrão para `Documentos\LOUDNA`.

### 11.8 Formatos e faixas de áudio

O programa lê praticamente qualquer contêiner e codec de áudio ou vídeo, por exemplo WAV/BWF,
AIFF, FLAC, MP3, AAC, Opus, AC-3, E-AC-3, MP4, MOV, MKV, MXF e TS.

Se o arquivo tiver **várias trilhas de áudio** (por exemplo um MXF com versões em vários
idiomas, ou um MKV com dublagem), a primeira é medida. Para medir outra, escolha-a na caixa
**Faixa de áudio** no canto superior direito dos detalhes. Na linha de comando, use `--stream`.

### 11.9 Layouts e áudio imersivo

- **Layouts:** mono, estéreo, 5.1, 7.1, 7.1.4, 9.1.6 e outros até 32 canais. O peso de cada
  canal segue a posição dele, como pede a BS.1770 ([seção 2.9](#29-ponderação-de-canais-e-layouts)).
  Em arquivos com mais de 32 canais, só os 32 primeiros são medidos, e um aviso aparece.
- **Codecs com objetos** (E-AC-3 JOC, TrueHD, AC-4): é medida a base de canais decodificada, e
  o programa mostra um aviso, porque os objetos só podem ser renderizados por um decodificador
  proprietário.
- **ADM BWF** (Wave/BW64 com os blocos `axml` e `chna`): os objetos e os beds de canal fixo são
  renderizados para um layout de alto-falantes com o renderizador aberto ITU-R BS.2127 e depois
  medidos.
  - O layout é escolhido em **Configurações > Geral > Arquivos ADM: renderizar para**: 2.0, 5.1,
    5.1.4, **7.1.4** (padrão), 9.1.4 ou 22.2. Escolha o layout da sua entrega. O 9.1.6 não
    aparece porque não é um dos layouts da ITU-R BS.2051 aceitos pelo renderizador.
  - Os detalhes do arquivo mostram "ADM renderizado em ..." com o número de trilhas de objeto e
    de canal fixo.
  - Se os metadados não puderem ser renderizados, as trilhas são medidas como canais e um aviso
    explica o motivo.
  - O som difuso é renderizado sem filtros de descorrelação. A energia é mantida, que é o que
    importa para o loudness.
  - Arquivos comuns, baseados em canais, não são afetados por essa opção.

---

## 12. Configurações

Abra pela **engrenagem** na barra superior. A janela tem seis abas e abre na última aba usada.
As mudanças valem **na hora** para todas as janelas abertas, inclusive para os plug-ins do
mesmo computador.

**Restaurar padrões** (canto inferior esquerdo) volta todas as opções para o valor padrão. O
idioma, o dispositivo de áudio, a norma personalizada e as normas salvas são mantidos.

![Janela de configurações, aba Medidores](images/pt-BR/settings.png)

### 12.1 Aba Geral

| Opção | Valores (padrão em **negrito**) | Para que serve |
|---|---|---|
| **Idioma** | English, **Português (Brasil)**, Español (España) | Idioma da interface |
| **Entrada e saída de áudio (modo ao vivo)** | Botão **Configurações do dispositivo de áudio...** | Escolhe interface, driver (WASAPI, ASIO...), canais ativos, taxa de amostragem e tamanho do buffer. Inclui dispositivos virtuais e de loopback. Só no aplicativo; no plug-in o áudio vem da trilha do host |
| **Arquivos ADM: renderizar para** | 2.0, 5.1, 5.1.4, **7.1.4**, 9.1.4, 22.2 | Layout usado para renderizar arquivos ADM antes da medição ([seção 11.9](#119-layouts-e-áudio-imersivo)). O **(?)** explica o que é ADM |
| **Log de medição: uma linha a cada** | 100 ms, **1 s**, 10 s | Intervalo entre as linhas do CSV gravado pelo botão Log |
| **Pasta do log de medição** | **Escolher...** / **Padrão** / **Abrir** | Onde o botão Log salva os CSV. Padrão: `Documentos\LOUDNA\Logs` |
| **Modo arquivo: análises simultâneas** | 1 a 8 (**2**) | Quantos arquivos são analisados ao mesmo tempo |
| **Ícone na área de notificação** | Mostrar (**desligado**) | Ícone ao lado do relógio. Só no aplicativo ([seção 12.7](#127-área-de-notificação-e-segundo-plano)) |
| **Ao fechar a janela** | Continuar em segundo plano (**desligado**) | Fechar a janela só a esconde e a medição continua. Só no aplicativo |
| **Log de diagnóstico** | Botão **Abrir pasta de logs** | Abre a pasta do log técnico, para anexar a um relato de problema |
| **Licença e termos** | Botão | Mostra a licença (GNU AGPL v3 ou posterior) e os termos de uso |

### 12.2 Aba Medidores

| Opção | Valores (padrão em **negrito**) | Para que serve |
|---|---|---|
| **Unidade de loudness** | **LUFS**, LKFS, LU (relativo ao alvo) | LUFS e LKFS são a mesma medida com nomes diferentes (EBU e ITU/ATSC). Use o nome que a sua norma usa. **LU** mostra tudo em relação ao alvo: 0 LU = no alvo, prático para saber de imediato quanto falta |
| **Radar: tempo por volta** | 1 min, **5 min**, 15 min, 1 h, 4 h, 24 h | Quanto tempo uma volta do radar cobre. Curto para mixar uma música; longo para acompanhar uma programação inteira |
| **Radar: LU entre anéis** | 3 a 12 LU (**6 LU**) | Escala do radar. 6 LU cobre de -36 a +12 LU; 3 LU amplia de -18 a +6 LU |
| **Radar: faixa do mostrador momentâneo** | +9 LU, **+18 LU** | Nível na posição de 3 horas do anel externo. +9 LU amplia a escala para programas mantidos perto do alvo |
| **Lâmpada "Alto": momentâneo acima do alvo em** | 2 a 15 LU (**8 LU**) | Quanto o momentâneo precisa passar do alvo para a lâmpada Alto acender |
| **Leitura "Loudness máximo"** | **Curto prazo (S)**, Momentâneo (M) | Qual máximo a leitura "Loudness máx." mostra. Use S para a EBU R 128 s1 e M quando a norma limitar o momentâneo |
| **Lâmpada "Pico" e marca nos medidores de pico** | **Limite da norma**, Nível (-12 a 0 dBTP; padrão -1), Desligado | Nível de true peak que acende a lâmpada Pico e aparece como linha vermelha nos medidores |
| **Retenção da lâmpada "Pico"** | Enquanto acima, 1, **2**, 5, 10 s, Até zerar | Quanto tempo a lâmpada fica acesa depois do último pico acima do nível. "Até zerar" garante que você não perca nenhum aviso |
| **Medidores de pico: tempo de retenção** | Desligado, 1, **2**, 3, 5, 10 s, Até zerar | Quanto tempo a marca de pico de cada canal fica parada |
| **Limites de curto prazo nos gráficos** | Mostrar (**ligado**) | Linhas tracejadas no máximo e no mínimo de curto prazo da norma e trechos marcados na linha do tempo |

### 12.3 Aba Leituras

| Opção | Para que serve |
|---|---|
| **Leitura 1** a **Leitura 6** | Qual valor aparece em cada posição da coluna de leituras, de cima para baixo, nos modos ao vivo e arquivo. Cada posição pode mostrar qualquer leitura da [seção 9.1](#91-leituras-disponíveis) ou ficar vazia |
| **Restaurar as leituras padrão** | Volta para: Loudness do programa, True peak máx., Loudness máx., Faixa de loudness, PLR, Curto prazo |

Essa aba **não muda a medição**: o LOUDNA calcula todos os valores o tempo todo. Ela só escolhe
quais seis ficam na tela.

**Exemplos:**

- **Masterização para streaming:** troque o PLR por **Ganho até o alvo** para ver quantos dB
  faltam para chegar ao alvo.
- **Ao vivo / radiodifusão:** use **Momentâneo**, **Loudness deslizante (10 s)** e
  **Acima / abaixo**.
- **Mixagem surround:** inclua **Desvio do downmix**.

### 12.4 Aba Norma personalizada

Define a norma **Personalizado**, para especificações que não estão na lista. Para usá-la,
escolha **Personalizado** na lista de normas da janela principal.

| Opção | Valores | Para que serve |
|---|---|---|
| **Alvo (loudness do programa)** | -40 a -5 LUFS | O loudness integrado esperado |
| **Tolerância acima do alvo** | 0 a 5 LU | Quanto o integrado pode passar do alvo |
| **Tolerância abaixo do alvo** | 0 a 5 LU | Quanto o integrado pode ficar abaixo do alvo |
| **True peak máximo** | -12 a 0 dBTP (opcional) | Limite de pico |
| **Loudness range máximo** | 1 a 30 LU (opcional) | Limite de LRA |
| **Máximo de curto prazo (acima)** | -40 a 0 LUFS (opcional) | Limite superior de curto prazo; cada ultrapassagem conta em "Acima" |
| **Mínimo de curto prazo (abaixo)** | -60 a -5 LUFS (opcional) | Limite inferior de curto prazo; cada queda conta em "Abaixo" |
| **Loudness momentâneo máximo** | -40 a 0 LUFS (opcional) | Limite de momentâneo |

Os limites opcionais têm uma caixa **Verificar**: desmarcada, aquele limite não é verificado.

**Normas salvas:** guarde várias normas próprias, por exemplo uma por cliente. O botão
**Ações...** oferece:

| Ação | O que faz |
|---|---|
| **Carregar no editor** | Copia a norma salva escolhida para o editor (e para "Personalizado") |
| **Salvar o editor como...** | Grava os valores do editor com um nome |
| **Renomear...** | Muda o nome da norma salva |
| **Excluir** | Apaga a norma salva |
| **Importar...** | Lê normas de um arquivo JSON |
| **Exportar...** | Grava a norma escolhida num arquivo JSON, para compartilhar com colegas |

As normas salvas aparecem na lista de normas da janela principal.

### 12.5 Aba Downmix

Define como o **desvio do downmix** é calculado ([seção 2.10](#210-downmix)).

| Opção | Valores (padrão em **negrito**) | Para que serve |
|---|---|---|
| **Ganho do canal central** | -12 a 0 dB (**-3 dB**) | Ganho do canal C no downmix estéreo |
| **Ganho dos canais surround** | -12 a 0 dB (**-3 dB**) | Ganho dos surrounds no downmix estéreo |
| **Estéreo para mono** | **-3 dB por canal (loudness igual)**, Soma simples (L + R) | Como o estéreo vira mono. Com -3 dB por canal, um programa com esquerdo e direito idênticos lê 0 LU. A soma simples imita um receptor mono simples (canais idênticos leem +3 LU) |

Os valores padrão são os coeficientes da ITU-R BS.775. O LFE não entra no downmix.

**Como interpretar o desvio:** perto de 0 LU, o programa soa igual em estéreo ou mono. Um
desvio grande (por exemplo -3 LU) indica que quem ouvir em estéreo ou mono vai achar o programa
mais baixo, geralmente por problema de fase ou por depender demais dos surrounds.

**Arquivos:** depois de mudar esta aba, analise os arquivos de novo para atualizar o desvio.

### 12.6 Aba Analisadores

| Opção | Valores (padrão em **negrito**) | Para que serve |
|---|---|---|
| **Espectro: bandas** | **31 bandas (1/3 de oitava)**, 10 bandas (oitava) | Resolução do espectro. 31 bandas para detalhes; 10 bandas para uma visão geral |
| **Espectro: resposta** | Lento (1 s), **Rápido (125 ms)**, Impulso (subida 35 ms, queda 1,5 s) | Velocidade com que as barras sobem e descem. Lento mostra o equilíbrio tonal médio; impulso deixa ver transientes |
| **Espectro: topo da escala** | Auto ou manual de -24 a 0 dB (**0 dB, manual**) | Nível do topo do gráfico. Auto acompanha a banda mais alta |
| **Espectro: faixa** | 48, 60, 72, **84**, 96 dB | Quantos dB o gráfico cobre abaixo do topo |
| **Espectro: retenção de pico** | Mostrar (**ligado**) | Marca o maior nível recente de cada banda |
| **Vectorscópio: escala** | Escala fixa (-24 a 0 dBFS), Ganho automático (lento), **Ganho automático (rápido)** | Escala fixa: a borda do círculo é o nível escolhido. Ganho automático amplia programas baixos para que a imagem sempre preencha a tela |
| **Medidores de pico: ordem dos canais** | **ITU (L R C LFE Ls Rs)**, Cinema (L C R Ls Rs LFE) | Ordem dos canais nos medidores de pico. A medição é a mesma |

### 12.7 Área de notificação e segundo plano

Só no aplicativo, em **Configurações > Geral**:

- **Ícone na área de notificação:** um ícone ao lado do relógio. Clique nele para mostrar a
  janela; clique com o botão direito para o menu (mostrar o LOUDNA, sair).
- **Ao fechar a janela: continuar em segundo plano:** fechar a janela só a esconde. A medição ao
  vivo, o log de medição e as análises de arquivos continuam. Mostre a janela de novo pelo ícone
  e escolha **Sair** no menu dele para encerrar o LOUDNA. Esta opção liga o ícone, porque é por
  ele que se volta à janela.

As duas vêm desligadas: fechar a janela encerra o aplicativo.

**Para que serve:** deixar o LOUDNA gravando o log de uma transmissão o dia inteiro sem ocupar
espaço na tela.

---

## 13. Plug-in VST3

- Insira o plug-in no **barramento master** ou na trilha que deseja medir. O plug-in **não
  altera o áudio**.
- A entrada é sempre a trilha ou o barramento do host; não há modo arquivo nem lista de
  entradas.
- A norma escolhida fica salva no projeto.
- As configurações (aba Medidores, Leituras etc.) são compartilhadas entre o aplicativo e
  todos os plug-ins do computador.
- **VST2** não é oferecido, porque o SDK dele não é mais licenciado para novos desenvolvedores.

Opções da barra inferior, salvas no projeto:

| Opção | O que faz | Quando usar |
|---|---|---|
| **Seguir transporte** | Mede só enquanto o host toca; a medição pausa quando ele para | Para que as pausas entre uma audição e outra não entrem na medição |
| **Zerar ao tocar** | Começa uma nova medição cada vez que o host começa a tocar | Para medir sempre do ponto de play, por exemplo do início de uma música ou de uma cena |

A barra de status mostra o transporte do host ("tocando" / "parado").

**Dica:** para medir a música inteira com precisão, ligue as duas opções, posicione o cursor no
início e toque até o fim. Ou exporte o arquivo e analise-o no modo arquivo, que é mais rápido
que o tempo real.

---

## 14. OBS Studio

O OBS Studio não entrega o áudio de um plug-in VST2/VST3 para outro programa. Por isso o
LOUDNA inclui um **filtro nativo do OBS** (Windows, OBS 33 ou mais recente, 64 bits):

1. Instale pelo instalador (componente **Filtro do OBS Studio**) ou copie `loudna-obs.dll` para
   `C:\ProgramData\obs-studio\plugins\loudna-obs\bin\64bit\`.
2. Reinicie o OBS. Na fonte de áudio que deseja medir (ou numa fonte que leve a mixagem do
   programa), abra **Filtros** e adicione **LOUDNA**. O filtro não altera o áudio.
3. No aplicativo LOUDNA, no modo **AO VIVO**, escolha **OBS: <nome da fonte>** na lista de
   entradas. Escolha um dispositivo de áudio para voltar à placa de som.

A barra de status mostra "OBS: <fonte> (recebendo áudio)" e conta as falhas de áudio. Se o OBS
for fechado ou o filtro removido, o medidor espera e reconecta pelo nome da fonte.

O áudio passa só dentro do computador, por memória compartilhada; nada é enviado pela rede.
Até oito fontes com o filtro podem ser oferecidas ao mesmo tempo.

**Para streamers:** escolha a norma **YouTube** (ou **Streaming - voz / podcast** para
conteúdo falado) e acompanhe o curto prazo durante a live. Mantenha-o perto do alvo e o true
peak abaixo do limite.

---

## 15. Linha de comando

O `loudna-analyze` mede arquivos sem abrir a interface, para lotes de arquivos e para scripts.

### 15.1 Uso

```text
loudna-analyze [--standard <id>] [--json] [--stream <n>] [--adm-layout <id>]
               [--ffmpeg <pasta> | --no-ffmpeg] <arquivo> [<arquivo> ...]
loudna-analyze --list-standards
```

| Opção | O que faz |
|---|---|
| `--standard <id>` | Compara com uma norma e mostra o resultado. Sem esta opção, só os valores são mostrados |
| `--list-standards` | Lista os identificadores das normas (`ebu-r128`, `atsc-a85`, `br-portaria-354`, `spotify`...). A tabela completa está em [STANDARDS.md](STANDARDS.md) |
| `--json` | Saída em JSON em vez de texto |
| `--stream <n>` | Escolhe a faixa de áudio do arquivo (0 = a primeira) |
| `--adm-layout <id>` | Layout de renderização de arquivos ADM: `0+2+0` (2.0), `0+5+0` (5.1), `4+5+0` (5.1.4), `4+7+0` (7.1.4, padrão), `4+9+0` (9.1.4) ou `9+10+3` (22.2) |
| `--ffmpeg <pasta>` | Pasta onde está o FFmpeg usado para decodificar vídeo e codecs, se não for a padrão |
| `--no-ffmpeg` | Usa só os decodificadores internos (WAV, AIFF, FLAC, Ogg e MP3) |
| `--help` | Mostra a ajuda |

### 15.2 Exemplos

```text
loudna-analyze --standard ebu-r128 programa.wav
loudna-analyze --json --standard br-portaria-354 *.mxf
loudna-analyze --stream 1 filme.mkv
loudna-analyze --adm-layout 9+10+3 master_atmos_adm.wav
loudna-analyze --list-standards
```

### 15.3 Saída

Em texto, cada arquivo mostra o formato, o codec, a taxa de amostragem, o layout, a duração e:

```text
  Integrated      -23.1 LUFS
  Loudness range  7.4 LU
  True peak       -1.8 dBTP
  Sample peak     -2.0 dBFS
  Max momentary   -15.2 LUFS
  Max short-term  -18.9 LUFS
  EBU R 128: pass (integrated pass, true peak pass, LRA n/a)
```

Com `--json`, a saída é uma lista com um objeto por arquivo, com as chaves `integratedLufs`,
`loudnessRangeLu`, `truePeakDbtp`, `samplePeakDbfs`, `maxMomentaryLufs`, `maxShortTermLufs`,
o formato e, com `--standard`, um objeto `compliance` com o resultado de cada verificação
(`pass`, `near-limit`, `fail` ou `n/a`).

### 15.4 Códigos de saída

| Código | Significado |
|---|---|
| `0` | Medido e conforme |
| `1` | Não conforme |
| `2` | Erro ao medir (arquivo não encontrado, formato não suportado, norma ou layout desconhecido) |

Os códigos permitem usar o analisador em scripts de controle de qualidade, por exemplo para
rejeitar automaticamente os arquivos não conformes.

---

## 16. Fluxos de trabalho recomendados

### Masterização de música para streaming

1. Norma **Streaming - música** (ou a da plataforma principal: **Spotify**, **Apple Music**...).
2. Leituras sugeridas: Loudness do programa, True peak máx., Faixa de loudness, PLR, Ganho até
   o alvo, Curto prazo.
3. Meça a música inteira: no plug-in com **Zerar ao tocar**, ou exporte e analise no modo
   arquivo.
4. Deixe o true peak abaixo de -1 dBTP (-2 dBTP se a master for mais alta que -14 LUFS), para
   não distorcer na codificação.
5. Masterizar bem acima do alvo não deixa a música mais alta na plataforma, porque a
   normalização abaixa o volume. Use o PLR para avaliar quanta dinâmica você está sacrificando.

### Podcast e conteúdo falado

1. Norma **Apple Podcasts** ou **Streaming - voz / podcast** (-16 LUFS).
2. Durante a gravação, acompanhe o curto prazo; na edição, analise o episódio final no modo
   arquivo.
3. Use **Ganho até o alvo** para saber quanto ajustar o nível do episódio inteiro.

### Televisão e radiodifusão

1. Norma da emissora: **EBU R 128**, **Brasil - Portaria MC 354/2012**, **ATSC A/85**...
2. Para comerciais: **EBU R 128 s1** ou **Brasil - comerciais de TV**. Coloque
   **Loudness máx. (S)** e **Acima / abaixo** nas leituras.
3. Exporte o **relatório HTML** e anexe-o à entrega.
4. Na exibição ao vivo, use o radar com 15 min ou 1 h por volta e ligue o **Log** para
   comprovação.

### Pós-produção de cinema e streaming de vídeo

1. Norma **Netflix**, **HBO Max** ou **Prime Video**, lembrando a observação sobre o gate de
   diálogo da Netflix.
2. Em mixagens surround ou imersivas, acompanhe o **Desvio do downmix**.
3. Para ADM, escolha o layout de renderização da entrega em **Configurações > Geral**.

### Transmissão ao vivo (OBS)

1. Instale o filtro do OBS e escolha **OBS: <fonte>** na entrada.
2. Norma **YouTube** ou **Streaming - voz / podcast**.
3. Lâmpada **Pico** com retenção **Até zerar**, para não perder nenhum aviso durante a live.

### Controle de qualidade em lote

1. Arraste a pasta inteira para o modo arquivo, ou use
   `loudna-analyze --json --standard <id> *.wav` num script.
2. Ordene pelos resultados e corrija os arquivos com **Não conforme**.

---

## 17. Solução de problemas

| Problema | O que fazer |
|---|---|
| **Nenhum sinal / "Aguardando áudio"** | Confira o dispositivo de entrada e os canais ativos em **Configurações > Geral > Configurações do dispositivo de áudio...** |
| **Loopback mostra "silêncio"** | O som está indo para outra saída. Confira a saída do programa que está tocando ou escolha **Loopback: saída padrão** |
| **Outros programas ficaram sem som** | O LOUDNA está usando ASIO ou WASAPI exclusivo. Escolha um dispositivo Windows Audio (compartilhado) |
| **"Falhas de áudio" aumentando** | Aumente o buffer nas configurações do dispositivo ou feche os programas que usam a mesma interface |
| **Integrado aparece como traço** | Ainda não há áudio suficiente acima do gate (-70 LUFS). Toque alguns segundos de áudio |
| **Valores diferentes de outro medidor** | Confira se os dois mediram o mesmo trecho (o mesmo Zerar), a mesma unidade e o mesmo tipo de pico (true peak ou sample peak). Medidores com gate de diálogo dão valores diferentes |
| **Espectro ou vectorscópio vazio no modo arquivo** | Pressione play: eles precisam do áudio tocando |
| **Arquivo com "Erro"** | Passe o mouse para ver o motivo. O arquivo pode estar danificado ou usar um formato não suportado |
| **"O suporte a vídeo e codecs está ausente"** | Falta uma parte da instalação. Reinstale o programa |
| **Desvio do downmix não mudou depois de ajustar o downmix** | Analise os arquivos de novo |
| **O plug-in não aparece no host** | Confira se o host procura plug-ins na pasta VST3 comum do sistema e mande-o procurar de novo |
| **Fonte do OBS não aparece** | Confira se o filtro LOUDNA foi adicionado à fonte, se o OBS foi reiniciado depois da instalação e se é o OBS 33 ou mais recente, 64 bits |

**Log técnico:** fica em `%APPDATA%\LOUDNA\logs` (botão **Abrir pasta de logs** em
**Configurações > Geral**). Os arquivos com mais de 30 dias são apagados automaticamente. O log
não contém dados pessoais nem o áudio. Para relatar um problema, anexe o log ao abrir uma
*issue* no repositório.

---

## 18. Arquivos e pastas do programa

| Pasta | Conteúdo |
|---|---|
| `%APPDATA%\LOUDNA` | Configurações, normas salvas |
| `%APPDATA%\LOUDNA\logs` | Log técnico (diagnóstico) |
| `Documentos\LOUDNA` | Relatórios exportados (padrão) |
| `Documentos\LOUDNA\Logs` | Logs de medição `live-*.csv` (padrão) |
| `C:\ProgramData\obs-studio\plugins\loudna-obs\` | Filtro do OBS Studio |

---

## 19. Privacidade

O programa não coleta, não guarda e não envia nenhuma informação sobre o usuário. Ele não faz
conexões de rede. As preferências e os logs ficam apenas no seu computador. Veja os
[termos de uso](../legal/TERMS_OF_USE.pt-BR.md).

---

## 20. Glossário

| Termo | Definição |
|---|---|
| **ADM** | *Audio Definition Model* (ITU-R BS.2076). Metadados que descrevem áudio imersivo (objetos e canais) dentro de arquivos BWF/WAV |
| **Alvo** | Loudness integrado que a norma pede |
| **ASIO** | Driver de áudio de baixa latência, comum em interfaces profissionais |
| **BS.1770** | Recomendação da ITU que define como medir loudness e true peak. O LOUDNA segue a revisão 5 |
| **Curto prazo (S)** | Loudness dos últimos 3 segundos |
| **dBFS** | Decibéis relativos ao fundo de escala digital (0 dBFS é o máximo) |
| **dBTP** | Decibéis de true peak |
| **Downmix** | Soma de canais para um layout menor (5.1 para estéreo, estéreo para mono) |
| **Dropout / falha de áudio** | Interrupção do áudio porque o buffer não foi preenchido a tempo |
| **EBU R 128** | Recomendação europeia de loudness para radiodifusão: -23 LUFS |
| **Gate** | Limiar abaixo do qual os blocos de áudio não entram no integrado ou na LRA |
| **Integrado (I)** | Loudness do programa inteiro, com gating |
| **LFE** | Canal de efeitos de baixa frequência (subwoofer); não entra na medição |
| **LKFS** | O mesmo que LUFS, nome usado pela ITU e pela ATSC |
| **Loopback** | Captura do que uma saída de áudio está tocando |
| **LRA** | *Loudness Range*: variação de loudness do programa, em LU |
| **LU** | Unidade de diferença de loudness (1 LU = 1 dB) |
| **LUFS** | Unidade de loudness relativa ao fundo de escala |
| **Momentâneo (M)** | Loudness dos últimos 400 ms |
| **Normalização** | Ajuste automático de volume feito pelas plataformas para deixar todas as faixas no mesmo loudness |
| **Ponderação K** | Filtro que imita a sensibilidade do ouvido, usado na BS.1770 |
| **PLR** | *Peak to Loudness Ratio*: true peak máximo menos integrado |
| **Sample peak** | Maior valor de amostra, sem sobreamostragem |
| **True peak** | Pico real do sinal reconstruído, incluindo os picos entre amostras |
| **VST3** | Formato de plug-in de áudio usado por DAWs e editores |
| **WASAPI** | Sistema de áudio nativo do Windows (Windows Audio) |
