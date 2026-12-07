# Guia do usuário

[English](USER_GUIDE.md) · **Português** · [Español](GUIA_DEL_USUARIO.md)

O LOUDNA mede o loudness (sonoridade percebida) e o true peak do áudio conforme a
ITU-R BS.1770-5 e a EBU R 128. Ele funciona como aplicativo independente (standalone) e como
plug-in VST3 em DAWs, editores de vídeo e programas de streaming.

## 1. Instalação

1. Execute o instalador e escolha o idioma. Ele também passa a ser o idioma do programa.
2. Leia e aceite os termos de uso.
3. Escolha os componentes: aplicativo, plug-in VST3 e analisador de linha de comando.
4. Confirme as pastas. Os padrões são a pasta de programas e a pasta VST3 comum do sistema.

Arquivos de vídeo e os codecs de áudio mais comuns já funcionam após a instalação: não é
preciso instalar mais nada.

**Desinstalar:** em Configurações do Windows > Aplicativos. Depois de remover o programa, o
desinstalador pergunta se você também quer apagar (nada vem marcado):
- **configurações, normas salvas e log de diagnóstico** (`%APPDATA%\LOUDNA`);
- **arquivos gerados**: logs de medição e relatórios salvos na pasta padrão
  (`Documentos\LOUDNA`). Se você escolheu outra pasta para os logs, só os arquivos
  `live-*.csv` dessa pasta são apagados.

## 2. A janela principal

![Modo ao vivo: radar de loudness, leituras e medidores de true peak](images/pt-BR/live.png)

| Área | Conteúdo |
|---|---|
| Barra superior | Modos **AO VIVO** e **ARQUIVO** (só no aplicativo), visualização principal, entrada (aplicativo, modo ao vivo), norma de entrega e botão de configurações (engrenagem: o único botão de configurações, com todas as opções) |
| Centro | Tela do modo atual |
| Barra inferior | Pausar e Zerar (modo ao vivo), situação do áudio, alvo da norma, monitor (alto-falante e volume) e resultado (Conforme / Próximo do limite / Não conforme) |

### Escolha da norma

![Lista de normas de entrega, agrupada por categoria, com barra de rolagem](images/pt-BR/standards.png)

A lista agrupa as predefinições por categoria: radiodifusão, streaming, plataformas de
streaming (áudio: Spotify, Apple Music, Apple Podcasts, YouTube Music, Deezer, TIDAL, Amazon
Music; vídeo: YouTube, Netflix, Prime Video, HBO Max, Vimeo), música e cinema. Passe o mouse
sobre a lista para ver de onde vêm os valores da predefinição escolhida (especificação oficial
ou nível amplamente divulgado). A norma
define o alvo, as tolerâncias e o limite de true peak, que por sua vez definem as cores do
radar e das leituras. Os valores de cada norma e as fontes estão em [STANDARDS.md](STANDARDS.md).

**Personalizado** (último item da lista) é a sua própria norma: defina o alvo, as
tolerâncias e os limites opcionais (true peak, faixa de loudness, máximo e mínimo de curto
prazo, máximo momentâneo) em **Configurações > Norma personalizada**.

## 3. Modo ao vivo

Mede em tempo real a entrada de áudio.

- **Aplicativo:** escolha a entrada na lista de entradas da barra superior. Ela mostra todos
  os dispositivos de áudio encontrados no computador, agrupados por tipo de driver: no
  Windows, Windows Audio (WASAPI), DirectSound e ASIO. Todo driver ASIO instalado no sistema
  aparece (o driver da sua interface de áudio, um driver ASIO genérico etc.), sem nenhuma
  configuração extra. A lista é lida de novo sempre que é aberta, então um dispositivo ou
  driver instalado ou conectado com o programa aberto também aparece. As fontes do OBS Studio
  que têm o filtro LOUDNA aparecem como "OBS: nome" (veja a seção 7). Taxa de
  amostragem, buffer e dispositivo de saída ficam em
  *Configurações → Configurações do dispositivo de áudio*.
- **Loopback (aplicativo, Windows):** os itens "Loopback: ..." medem o que um dispositivo de
  saída está tocando: navegador, player de mídia, aplicativo de streaming ou de reunião, ou a
  mixagem inteira do sistema. Não precisa de cabo virtual. "Loopback: saída padrão" acompanha
  a saída padrão quando você a troca no Windows. Quando nada está tocando, o silêncio é
  medido, então o tempo de medição continua correndo; depois de 3 s de silêncio a barra de
  status avisa (confira se o som está indo para a saída escolhida). Um driver ASIO (inclusive
  o ASIO4ALL) ou o modo exclusivo do WASAPI tira a placa de som do Windows e silencia os outros
  programas; por isso, ao escolher uma entrada loopback, o dispositivo do próprio aplicativo
  volta para o Windows Audio compartilhado.

- **Monitor (aplicativo):** o botão de alto-falante na barra inferior envia a entrada para o
  dispositivo de saída, para você ouvir; o controle deslizante ajusta o volume. Ele começa
  desligado, para evitar microfonia. (Com uma entrada loopback você já ouve a própria saída;
  deixe o monitor desligado.)
- **Plug-in:** a entrada é a trilha ou o barramento onde o plug-in foi inserido. O áudio
  passa sem nenhuma alteração.

### Visualização principal

| Histórico | Espectro |
|---|---|
| ![Histórico](images/pt-BR/history.png) | ![Espectro](images/pt-BR/spectrum.png) |

A caixa ao lado dos botões de modo escolhe o que a área maior da janela mostra. A escolha
fica salva e vale para o modo ao vivo e o modo arquivo.

| Visualização | Conteúdo |
|---|---|
| Radar | Loudness de curto prazo em um histórico circular, loudness momentâneo no anel externo |
| Histórico de loudness | Loudness de curto prazo (linha grossa) e momentâneo (linha fina) ao longo do tempo, alvo, faixa de tolerância e loudness integrado |
| Barras | Loudness momentâneo, de curto prazo e integrado, faixa de loudness e true peak máximo em barras |
| Distribuição de loudness | Parcela do tempo em cada nível de curto prazo, faixa de loudness (P10 a P95) e tempo dentro da tolerância |
| Analisador de espectro | Analisador em tempo real em 31 (1/3 de oitava) ou 10 (oitava) bandas de 20 Hz a 20 kHz, com resposta lenta / rápida / impulso, retenção de pico opcional e escala manual ou automática (Configurações > Analisadores). Passe o mouse sobre uma banda para ler a frequência e o nível |
| Vectorscópio | Imagem estéreo: mono no eixo vertical, fora de fase no eixo horizontal. Escala fixa (0 a -24 dBFS) ou ganho automático, lento ou rápido |

As leituras, os medidores de pico, a correlação e a imagem estéreo continuam visíveis em
todas as visualizações.

### Radar

- Cada volta do ponteiro cobre o tempo escolhido nas configurações, de 1 min a 24 h.
- A distância ao centro é o loudness de curto prazo (3 s) em relação ao alvo. As cores indicam
  a faixa: azul bem abaixo, verde-água abaixo, verde no alvo, amarelo acima, vermelho bem acima.
- Os anéis ficam a 6 LU um do outro por padrão (6 anéis abaixo do alvo e 2 acima).
  **Configurações > Medidores > Radar: LU entre anéis** muda o espaçamento de 3 a 12 LU
  (3 LU amplia de -18 a +6 LU).
- O anel externo mostra o loudness momentâneo (400 ms). O alvo fica às 12 horas e +18 LU às
  3 horas; escolha **+9 LU** nas configurações para uma escala mais fina.
- Anéis tracejados: máximo (vermelho) e mínimo (azul) de curto prazo da norma, quando ela os
  define.
- Lâmpada **Pico**: o true peak passou do nível de alerta (o limite da norma por padrão, ou um
  nível à sua escolha) e fica acesa pelo tempo de retenção definido nas configurações.
- Lâmpada **Alto**: o momentâneo ficou acima do alvo pelo valor definido nas configurações
  (8 LU por padrão).

### Leituras

A coluna mostra seis valores, escolhidos e ordenados em **Configurações > Leituras**.
Disponíveis:

| Leitura | Significado |
|---|---|
| Loudness do programa | Loudness integrado com gating desde o último Zerar |
| True peak máx. | Maior pico real entre amostras (dBTP), com sobreamostragem |
| Loudness máx. (S ou M) | Maior valor de curto prazo ou momentâneo (escolha em Configurações > Medidores) |
| Faixa de loudness | LRA (EBU Tech 3342), em LU |
| Pico/loudness (PLR) | True peak máx. menos o loudness do programa |
| Curto prazo (3 s) | Valor atual de curto prazo |
| Momentâneo (400 ms) | Valor momentâneo atual |
| Loudness deslizante (10 s) | Loudness dos últimos 10 segundos |
| Desvio do downmix | Loudness do downmix estéreo (multicanal) ou mono (estéreo) menos a fonte, em LU |
| Ganho até o alvo | Ganho que leva o loudness do programa ao alvo (dB) |
| Acima / abaixo | Vezes em que o curto prazo passou do máximo da norma / caiu abaixo do mínimo |

Os valores de loudness aparecem em LUFS, LKFS (a mesma grandeza, nome usado pela ITU) ou LU
relativo ao alvo (**Configurações > Medidores > Unidade de loudness**). O marcador colorido ao
lado de um valor mostra a conformidade com a norma escolhida. No modo arquivo sem cursor,
curto prazo, momentâneo e deslizante mostram seus máximos e o desvio do downmix é calculado
sobre o programa inteiro. A linha do tempo do arquivo destaca os trechos acima (vermelho) ou
abaixo (azul) dos limites de curto prazo.

### Medidores de pico, correlação e imagem estéreo

- Uma barra segmentada por canal mostra o true peak, com retenção de pico (tempo de
  retenção em Configurações > Medidores). Os canais seguem a ordem ITU (L R C LFE Ls Rs) ou a
  ordem de cinema (L C R Ls Rs LFE), escolhida em Configurações > Analisadores. A linha vermelha marca o nível de alerta (o limite
  da norma por padrão).
- **Correlação**: +1 indica sinal mono, 0 indica sinal muito largo e valores negativos indicam
  inversão de fase. É calculada entre os dois primeiros canais; em layouts surround aparece
  também uma linha **Ls/Rs** para o par surround.
- **Imagem estéreo**: o triângulo se inclina para o lado mais forte. Um triângulo alto indica
  sinal mono e um baixo indica sinal largo.

### Pausar e Zerar

- **Pausar** interrompe a medição e mantém os resultados.
- **Zerar** apaga tudo e recomeça. Use Zerar no início de cada programa.

**Log** grava as leituras em um arquivo CSV enquanto está ligado (pasta escolhida em
Configurações > Geral; por padrão Documentos\LOUDNA\Logs): uma linha a cada 100 ms, 1 s ou 10 s (Configurações > Geral) com hora, momentâneo,
curto prazo, integrado, faixa de loudness, true peak máx., loudness deslizante, desvio do
downmix, acima e abaixo. A dica do botão mostra o arquivo sendo gravado.

A barra inferior mostra também as **falhas de áudio** (dropouts): falhas do buffer de áudio informadas pelo
dispositivo. Se esse número aumentar, use um buffer maior.

## 4. Modo arquivo

Analisa arquivos de áudio e de vídeo mais rápido que o tempo real.

1. Clique em **+** (Adicionar) ou arraste arquivos e pastas para a janela.
2. Os arquivos entram na lista com a situação **Pendente**. Eles passam por **Analisando**
   (com porcentagem) e terminam em **Analisado** ou **Erro**.
3. Selecione um arquivo para ver os detalhes.

![Modo arquivo: pool de mídias, radar, leituras e linha do tempo](images/pt-BR/file.png)

Botões da lista:
- **Adicionar**;
- **Remover** o arquivo selecionado (ou tecla Delete);
- **Analisar**: o arquivo selecionado de novo, os que falharam ou foram interrompidos, ou
  todos; também para as análises em andamento;
- **Pausar / Retomar**: as análises em andamento esperam onde estão e nenhuma nova começa;
- **Limpar** a lista (pede confirmação).

**Clique com o botão direito** em um arquivo (ou na parte vazia da lista) para ter as mesmas
ações em um menu: adicionar arquivos, analisar (o arquivo selecionado, os que falharam ou
foram interrompidos, todos), pausar ou retomar, parar as análises em andamento, mostrar o
arquivo na pasta, remover e limpar a lista.

Vários arquivos são analisados ao mesmo tempo: 2 por padrão, de 1 a 8 em **Configurações >
Geral > Modo arquivo: análises simultâneas**. Em notebook ou durante uma gravação, mantenha
1 ou 2. Passe o mouse sobre um arquivo para ver o caminho completo.

### Detalhes do arquivo

- Cabeçalho com o formato, o codec, o layout de canais, a taxa de
  amostragem, a duração e os avisos.
- Radar do arquivo inteiro numa só volta, com as mesmas leituras do modo ao vivo.
- **Pico, correlação e imagem estéreo:** parado, os medidores de pico mostram o true peak
  máximo de cada canal no arquivo inteiro; durante a reprodução, os medidores de pico, a
  correlação e a imagem estéreo acompanham o áudio que está tocando (estéreo).
- **Linha do tempo**:
  - em vídeos, miniaturas de quadros;
  - em arquivos só de áudio, uma colcheia e o formato do arquivo;
  - forma de onda, curvas de curto prazo (amarela) e momentâneo (azul), e a faixa de
    tolerância do alvo;
  - a forma de onda e as curvas aparecem enquanto o arquivo é analisado; a parte ainda não
    analisada fica sombreada;
  - ao passar o mouse, aparecem o tempo e os valores daquele ponto.

### Exportar

**Exportar...** (no canto superior direito dos detalhes, arquivos analisados) salva:

- um **relatório** (HTML): formato, norma, cada leitura com seu limite e resultado, acima /
  abaixo e o gráfico de loudness. Ele abre no navegador; imprima em PDF a partir dele se
  precisar. Nada é carregado da internet;
- a **medição a cada 100 ms** (CSV): momentâneo, curto prazo, loudness deslizante, true peak
  e desvio do downmix, para planilhas ou outras ferramentas;
- os **dados da análise** (JSON): arquivo, norma, leituras, veredictos, acima / abaixo e,
  se não for escolhido "só o resumo", cada passo de 100 ms. As chaves são identificadores
  fixos em inglês, os números usam ponto e `null` quer dizer "não disponível", para que
  scripts e outros programas possam ler.

### Reprodução e cursor

- **Reproduzir / pausar** toca o arquivo selecionado; **Parar** volta aos resultados do
  arquivo inteiro.
- Clique ou arraste na linha do tempo para levar o cursor de reprodução até aquele momento. A
  visualização principal e as leituras passam a mostrar o arquivo **até o cursor** ("Leituras
  no cursor"), para você ver como estava a medição naquele ponto; a última leitura passa a
  ser o loudness de curto prazo no cursor.
- O botão de alto-falante e o controle deslizante ao lado dos botões de reprodução ligam e
  desligam a escuta e ajustam o volume. No modo arquivo a escuta já começa ligada; o volume é
  o mesmo do modo ao vivo. Arquivos multicanal são convertidos para estéreo
  apenas para a escuta; a medição não muda.
- O espectro e o vectorscópio precisam do próprio áudio, então mostram o arquivo durante a
  reprodução.

### Formatos suportados

O programa lê praticamente qualquer contêiner e codec de áudio ou vídeo, por exemplo WAV/BWF,
AIFF, FLAC, MP3, AAC, Opus, AC-3, E-AC-3, MP4, MOV, MKV, MXF e TS.

Se o arquivo tiver várias trilhas de áudio, a primeira é medida. Para medir outra, escolha-a
na caixa **Faixa de áudio** que aparece no canto superior direito dos detalhes do arquivo. Na
linha de comando, use a opção `--stream`.

### Layouts e áudio imersivo

- Mono, estéreo, 5.1, 7.1, 7.1.4, 9.1.6 e outros layouts até 32 canais. Os pesos de cada canal
  seguem a posição dele, como pede a BS.1770.
- **Codecs com objetos** (E-AC-3 JOC, TrueHD, AC-4): é medida a base de canais decodificada,
  e o programa mostra um aviso, porque os objetos só podem ser renderizados por um
  decodificador proprietário.
- **ADM BWF** (Wave/BW64 com `axml` + `chna`): objetos e beds de canal fixo são renderizados
  para um layout de alto-falantes com o renderizador aberto ITU-R BS.2127 e depois medidos. O
  layout é escolhido em **Configurações > Arquivos ADM: renderizar para**: 2.0, 5.1, 5.1.4,
  **7.1.4** (padrão), 9.1.4 ou 22.2. O 9.1.6 não aparece porque não é um dos layouts da
  ITU-R BS.2051 aceitos pelo renderizador. Os detalhes do arquivo mostram "ADM renderizado
  em ..." com o número de trilhas. Se os metadados não puderem ser renderizados, as trilhas
  são medidas como canais e um aviso explica o motivo. O som difuso é renderizado sem filtros
  de descorrelação (a energia é mantida), que é o que importa para a loudness.

## 5. Configurações

A janela de configurações tem seis abas e abre na última aba usada. As mudanças valem na
hora para todas as janelas abertas. **Restaurar padrões** (canto inferior esquerdo) volta
todas as opções para o valor padrão; o idioma, o dispositivo de áudio, a norma personalizada
e as normas salvas são mantidos.

![Janela de configurações, aba Medidores](images/pt-BR/settings.png)

| Aba | Opções |
|---|---|
| Geral | Idioma; configurações do dispositivo de áudio (só no aplicativo); layout de renderização ADM, com um **(?)** que explica o que é ADM; intervalo e pasta do log de medição (Escolher... / Padrão / Abrir); modo arquivo: análises simultâneas (1 a 8); ícone na área de notificação e continuar em segundo plano ao fechar a janela (só no aplicativo); log de diagnóstico; licença e termos |
| Medidores | Unidade de loudness (LUFS, LKFS, LU); radar: tempo por volta, LU entre anéis e faixa do mostrador momentâneo (+9 / +18 LU); limiar da lâmpada "Alto"; leitura "Loudness máximo" (curto prazo ou momentâneo); lâmpada "Pico" e marca nos medidores de pico (limite da norma, um nível de -12 a 0 dBTP, ou desligado) e sua retenção; tempo de retenção dos medidores de pico (desligado, 1 a 10 s, até zerar); linhas dos limites de curto prazo |
| Leituras | Os seis valores da coluna de leituras, na ordem |
| Norma personalizada | Alvo, tolerâncias e limites opcionais da norma **Personalizado**. **Normas salvas**: guarde várias normas próprias (salvar o editor com um nome, carregar, renomear, excluir); elas aparecem na lista de normas. Importe e exporte em arquivos JSON para compartilhar |
| Downmix | Ganhos do central e dos surrounds no downmix estéreo (ITU-R BS.775: -3 dB) e a regra de estéreo para mono (-3 dB por canal ou soma simples). Analise os arquivos novamente depois de uma mudança |
| Analisadores | Espectro: 31 ou 10 bandas, resposta (lenta 1 s, rápida 125 ms, impulso), topo da escala (manual ou automático), faixa, retenção de pico. Vectorscópio: escala fixa ou ganho automático. Medidores de pico: ordem dos canais (ITU ou cinema) |

### Área de notificação e segundo plano

No aplicativo, **Configurações > Geral** tem duas opções:

- **Ícone na área de notificação**: um ícone ao lado do relógio. Clique nele para mostrar a
  janela; clique com o botão direito para o menu (mostrar o LOUDNA, sair).
- **Ao fechar a janela: continuar em segundo plano**: fechar a janela apenas a esconde. A
  medição ao vivo, o log de medição e as análises de arquivos continuam. Mostre a janela de
  novo pelo ícone e escolha **Sair** no menu dele para encerrar o LOUDNA. Esta opção liga
  o ícone, porque é por ele que se volta à janela.

As duas vêm desligadas: fechar a janela encerra o aplicativo.

## 6. Plug-in

- Insira o plug-in no barramento master ou na trilha que deseja medir. O plug-in não altera
  o áudio.
- A norma escolhida fica salva no projeto.
- **VST2** não é oferecido, porque o SDK dele não é mais licenciado para novos
  desenvolvedores.
- **Seguir transporte** (barra inferior): mede só enquanto o host toca; a medição pausa quando
  ele para. **Zerar ao tocar**: uma nova medição começa cada vez que o host começa a tocar.
  As duas opções ficam salvas no projeto, e a barra de status mostra o transporte do host.

## 7. OBS Studio

O OBS Studio não entrega o áudio de um plug-in VST2/VST3 para outro programa, por isso o
LOUDNA inclui um filtro nativo do OBS (Windows, OBS 33 ou mais recente, 64 bits):

1. Instale pelo instalador (componente **Filtro do OBS Studio**) ou copie
   `loudna-obs.dll` para
   `C:\ProgramData\obs-studio\plugins\loudna-obs\bin\64bit\`.
2. Reinicie o OBS. Na fonte de áudio que deseja medir (ou numa fonte que leve a mixagem do
   programa), abra **Filtros** e adicione **LOUDNA**. O filtro não altera o áudio.
3. No aplicativo LOUDNA, no modo **AO VIVO**, escolha **OBS: <nome da fonte>** na
   caixa de entrada ao lado da norma. Escolha **Dispositivo de áudio** para voltar à placa
   de som.

A barra de status mostra "OBS: <fonte> (recebendo áudio)" e conta as falhas de áudio. Se o
OBS for fechado ou o filtro removido, o medidor espera e reconecta pelo nome. O áudio passa
só dentro do computador, por memória compartilhada; nada é enviado pela rede. Até oito
fontes com o filtro podem ser oferecidas ao mesmo tempo.

## 8. Linha de comando

```text
loudna-analyze --standard ebu-r128 programa.wav
loudna-analyze --json --standard br-portaria-354 *.mxf
loudna-analyze --stream 1 filme.mkv
loudna-analyze --adm-layout 9+10+3 master_atmos_adm.wav
loudna-analyze --list-standards
```

`--adm-layout` aceita 0+2+0, 0+5+0, 4+5+0, 4+7+0 (padrão), 4+9+0 ou 9+10+3.

Códigos de saída: `0` medido e conforme, `1` não conforme, `2` erro ao medir.

## 9. Log e solução de problemas

- O log técnico fica em `%APPDATA%\LOUDNA\logs`. Os arquivos com mais de 30 dias
  são apagados automaticamente. O log não contém dados pessoais nem o áudio.
- **Nenhum sinal:** confira o dispositivo de entrada e os canais ativos nas configurações de
  áudio.
- **Falhas de áudio:** aumente o buffer ou feche os programas que usam a mesma interface.
- **"O suporte a vídeo e codecs está ausente":** falta uma parte da instalação; reinstale o
  programa.
- Para relatar um problema, anexe o log ao abrir uma *issue* no repositório.

## 10. Privacidade

O programa não coleta, não guarda e não envia nenhuma informação sobre o usuário. Ele não
faz conexões de rede. As preferências e o log ficam apenas no seu computador. Veja os
[termos de uso](../legal/TERMS_OF_USE.pt-BR.md).
