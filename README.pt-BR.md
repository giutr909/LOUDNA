<p align="center">
  <img src="resources/icons/loudna-logo-512.png" alt="Logo do LOUDNA" width="112">
</p>

<h1 align="center">LOUDNA</h1>

<p align="center">
  <b>Medidor de loudness de código aberto</b> para música, streaming, radiodifusão e pós-produção.<br>
  ITU-R BS.1770-5 · EBU R 128 · true peak · faixa de loudness · análise de arquivos
</p>

<p align="center">
  <a href="README.md">English</a> · <a href="README.es.md">Español</a>
</p>

![LOUDNA no modo ao vivo: radar de loudness, leituras e medidores de true peak](docs/images/pt-BR/live.png)

O LOUDNA tem três partes:

- um **aplicativo independente**, que mede interfaces de áudio, o que o computador está tocando (loopback) e fontes do OBS Studio;
- um **plug-in VST3** para DAWs, editores de vídeo e programas de streaming;
- um **analisador de linha de comando** para controle de qualidade em lote.

## Recursos

| | |
|---|---|
| Medição | ITU-R BS.1770-5 · EBU R 128 · EBU Tech 3341 (EBU Mode) · EBU Tech 3342 (LRA) |
| Leituras | Momentâneo, curto prazo, integrado, faixa de loudness, true peak (por canal), máximos momentâneo / curto prazo, deslizante de 10 s, PLR, desvio do downmix |
| Visualizações | Radar de loudness, histórico, barras, histograma, espectro, vetorscópio, correlação e imagem estéreo |
| Formatos de canais | Mono, estéreo, 5.1, 7.1, 7.1.4, 9.1.6 e qualquer formato do host até 32 canais (ponderação por posição da BS.1770-5) |
| Arquivos | Áudio e vídeo (contêineres e codecs comuns), pool de mídias com várias análises ao mesmo tempo, escolha da faixa de áudio, ADM BWF renderizado com o renderizador aberto ITU-R BS.2127 |
| Relatórios | HTML (imprimível em PDF), CSV a cada 100 ms, JSON estruturado |
| OBS Studio | Filtro nativo do OBS que envia o áudio de uma fonte para o aplicativo (Windows) |
| Predefinições | EBU R 128 (+ ao vivo, s1), ATSC A/85, Brasil (Portaria MC 354/2012 e entrega de comerciais), OP-59, ARIB TR-B32, streaming, música e normas próprias |
| Plataformas | Windows 10/11 x64 (primeiro alvo) · Linux (Debian/Ubuntu x64) e macOS planejados; o código é portável |
| Idiomas | English · Português (Brasil) · Español (España) |
| Licença | [AGPL-3.0 ou posterior](LICENSE) · [Termos de uso](legal/TERMS_OF_USE.pt-BR.md) |

## Telas

**Modo arquivo.** O pool de mídias fica à esquerda: clique com o botão direito em um arquivo para adicionar, remover, analisar, pausar ou mostrar na pasta. À direita fica a análise do arquivo selecionado.

![Modo arquivo: pool de mídias, radar, leituras e linha do tempo](docs/images/pt-BR/file.png)

| Lista de normas de entrega | Configurações |
|---|---|
| ![Lista de normas com barra de rolagem](docs/images/pt-BR/standards.png) | ![Janela de configurações, aba Medidores](docs/images/pt-BR/settings.png) |

| Histórico | Espectro |
|---|---|
| ![Histórico de loudness](docs/images/pt-BR/history.png) | ![Analisador de espectro](docs/images/pt-BR/spectrum.png) |

## Situação

Desenvolvimento inicial (`0.1.0`). O núcleo de medição está completo e passa nos casos de conformidade da EBU reproduzidos nos testes. A interface e o suporte a plataformas ainda estão evoluindo. Veja o [roteiro](docs/ROADMAP.md).

## Privacidade (LGPD)

O LOUDNA não coleta, não armazena e não transmite nenhum dado pessoal. Não há telemetria nem contas de usuário, e o programa não faz conexões de rede. Preferências e um registro técnico ficam apenas no seu computador. Veja os [termos de uso](legal/TERMS_OF_USE.pt-BR.md).

## Instalação (Windows)

Execute `LOUDNA-<versão>-windows-x64-setup.exe`. Ele instala o aplicativo, o plug-in VST3, o analisador de linha de comando e o filtro do OBS Studio; você pode desmarcar qualquer um. O [guia do usuário](docs/GUIA_DO_USUARIO.md) explica o restante, inclusive a desinstalação.

## Compilação (Windows)

Requisitos: Visual Studio 2022 (carga de trabalho C++ para desktop), CMake 3.25+, Git.

```powershell
cmake --preset windows
cmake --build --preset windows-release
ctest --preset windows
```

Detalhes, suporte a ASIO e outras plataformas: [docs/BUILDING.md](docs/BUILDING.md) (em inglês).

### Analisador de linha de comando

```text
loudna-analyze --standard ebu-r128 programa.wav
loudna-analyze --json --standard br-commercials *.wav
loudna-analyze --list-standards
```

Códigos de saída: `0` = medido e conforme, `1` = não conforme, `2` = o arquivo não pôde ser medido.

## Documentação

- [Guia do usuário](docs/GUIA_DO_USUARIO.md)
- Documentação técnica (em inglês): [Normas](docs/STANDARDS.md) · [Design da interface](docs/DESIGN.md) · [Arquitetura](docs/ARCHITECTURE.md) · [Compilação](docs/BUILDING.md) · [Roteiro](docs/ROADMAP.md)
- [Contribuindo](CONTRIBUTING.md) · [Segurança](SECURITY.md) · [Histórico de mudanças](CHANGELOG.md) · [Avisos de terceiros](THIRD_PARTY_NOTICES.md)

## Licença

Este programa é software livre: você pode redistribuí-lo e/ou modificá-lo sob os termos da GNU Affero General Public License publicada pela Free Software Foundation, versão 3 ou (a seu critério) qualquer versão posterior. É distribuído SEM QUALQUER GARANTIA. Veja [LICENSE](LICENSE).

VST e ASIO são marcas de seu titular. Os nomes das normas pertencem às organizações que as publicam.
