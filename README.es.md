<p align="center">
  <img src="resources/icons/loudna-logo-512.png" alt="Logotipo de LOUDNA" width="112">
</p>

<h1 align="center">LOUDNA</h1>

<p align="center">
  <b>Medidor de sonoridad (loudness) de código abierto</b> para música, streaming, radiodifusión y posproducción.<br>
  ITU-R BS.1770-5 · EBU R 128 · true peak · rango de sonoridad · análisis de archivos
</p>

<p align="center">
  <a href="README.md">English</a> · <a href="README.pt-BR.md">Português (Brasil)</a>
</p>

![LOUDNA en modo en directo: radar de sonoridad, lecturas y medidores de true peak](docs/images/es-ES/live.png)

LOUDNA tiene tres partes:

- una **aplicación independiente**, que mide interfaces de audio, lo que reproduce el ordenador (loopback) y fuentes de OBS Studio;
- un **plug-in VST3** para DAW, editores de vídeo y programas de streaming;
- un **analizador de línea de comandos** para el control de calidad por lotes.

## Funciones

| | |
|---|---|
| Medición | ITU-R BS.1770-5 · EBU R 128 · EBU Tech 3341 (EBU Mode) · EBU Tech 3342 (LRA) |
| Lecturas | Momentánea, corto plazo, integrada, rango de sonoridad, true peak (por canal), máximos momentánea / corto plazo, deslizante de 10 s, PLR, desviación del downmix |
| Visualizaciones | Radar de sonoridad, historial, barras, histograma, espectro, vectorscopio, correlación e imagen estéreo |
| Configuraciones de canales | Mono, estéreo, 5.1, 7.1, 7.1.4, 9.1.6 y cualquier configuración del host hasta 32 canales (ponderación por posición de la BS.1770-5) |
| Archivos | Audio y vídeo (contenedores y códecs comunes), lista de medios con varios análisis a la vez, selección de la pista de audio, ADM BWF renderizado con el renderizador abierto ITU-R BS.2127 |
| Informes | HTML (imprimible en PDF), CSV cada 100 ms, JSON estructurado |
| OBS Studio | Filtro nativo de OBS que envía el audio de una fuente a la aplicación (Windows) |
| Preajustes | EBU R 128 (+ directo, s1), ATSC A/85, Brasil (Portaria MC 354/2012 y entrega de anuncios), OP-59, ARIB TR-B32, streaming, música y normas propias |
| Plataformas | Windows 10/11 x64 (primer objetivo) · Linux (Debian/Ubuntu x64) y macOS previstos; el código es portable |
| Idiomas | English · Português (Brasil) · Español (España) |
| Licencia | [AGPL-3.0 o posterior](LICENSE) · [Términos de uso](legal/TERMS_OF_USE.es.md) |

## Capturas

**Modo archivo.** La lista de medios está a la izquierda: haga clic derecho en un archivo para añadir, quitar, analizar, pausar o mostrarlo en su carpeta. A la derecha está el análisis del archivo seleccionado.

![Modo archivo: lista de medios, radar, lecturas y línea de tiempo](docs/images/es-ES/file.png)

| Lista de normas de entrega | Ajustes |
|---|---|
| ![Lista de normas con barra de desplazamiento](docs/images/es-ES/standards.png) | ![Ventana de ajustes, pestaña Medidores](docs/images/es-ES/settings.png) |

| Historial | Espectro |
|---|---|
| ![Historial de sonoridad](docs/images/es-ES/history.png) | ![Analizador de espectro](docs/images/es-ES/spectrum.png) |

## Estado

Desarrollo inicial (`0.1.0`). El núcleo de medición está completo y supera los casos de conformidad de la EBU reproducidos en las pruebas. La interfaz y el soporte de plataformas aún están evolucionando. Consulte la [hoja de ruta](docs/ROADMAP.md).

## Privacidad

LOUDNA no recopila, almacena ni transmite ningún dato personal. No tiene telemetría ni cuentas, y no establece conexiones de red. Las preferencias y un registro técnico permanecen en su ordenador. Consulte los [términos de uso](legal/TERMS_OF_USE.es.md).

## Instalación (Windows)

Ejecute `LOUDNA-<versión>-windows-x64-setup.exe`. Instala la aplicación, el plug-in VST3, el analizador de línea de comandos y el filtro de OBS Studio; puede desmarcar cualquiera de ellos. La [guía del usuario](docs/GUIA_DEL_USUARIO.md) explica el resto, incluida la desinstalación.

## Compilación (Windows)

Requisitos: Visual Studio 2022 (carga de trabajo de C++ para escritorio), CMake 3.25+, Git.

```powershell
cmake --preset windows
cmake --build --preset windows-release
ctest --preset windows
```

Detalles, soporte ASIO y otras plataformas: [docs/BUILDING.md](docs/BUILDING.md) (en inglés).

### Analizador de línea de comandos

```text
loudna-analyze --standard ebu-r128 programa.wav
loudna-analyze --json --standard br-commercials *.wav
loudna-analyze --list-standards
```

Códigos de salida: `0` = medido y conforme, `1` = no conforme, `2` = el archivo no se pudo medir.

## Documentación

- [Guía del usuario](docs/GUIA_DEL_USUARIO.md)
- Documentación técnica (en inglés): [Normas](docs/STANDARDS.md) · [Diseño de la interfaz](docs/DESIGN.md) · [Arquitectura](docs/ARCHITECTURE.md) · [Compilación](docs/BUILDING.md) · [Hoja de ruta](docs/ROADMAP.md)
- [Contribuir](CONTRIBUTING.md) · [Seguridad](SECURITY.md) · [Historial de cambios](CHANGELOG.md) · [Avisos de terceros](THIRD_PARTY_NOTICES.md)

## Licencia

Este programa es software libre: puede redistribuirlo y/o modificarlo según los términos de la GNU Affero General Public License publicada por la Free Software Foundation, versión 3 o (a su elección) cualquier versión posterior. Se distribuye SIN NINGUNA GARANTÍA. Consulte [LICENSE](LICENSE).

VST y ASIO son marcas de su titular. Los nombres de las normas pertenecen a las organizaciones que las publican.
