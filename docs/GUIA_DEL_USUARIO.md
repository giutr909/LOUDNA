# Guía del usuario

[English](USER_GUIDE.md) · [Português](GUIA_DO_USUARIO.md) · **Español**

Manual completo de LOUDNA: qué muestra cada parte de la ventana, para qué sirve cada opción y
los conceptos de medición de sonoridad necesarios para entender los números.

## Índice

1. [Qué es LOUDNA](#1-qué-es-loudna)
2. [Conceptos de sonoridad](#2-conceptos-de-sonoridad)
3. [Instalación y desinstalación](#3-instalación-y-desinstalación)
4. [Primeros pasos](#4-primeros-pasos)
5. [La ventana principal](#5-la-ventana-principal)
6. [Normas de entrega](#6-normas-de-entrega)
7. [Modo en directo](#7-modo-en-directo)
8. [Visualización principal](#8-visualización-principal)
9. [Columna de lecturas](#9-columna-de-lecturas)
10. [Medidores de pico, correlación e imagen estéreo](#10-medidores-de-pico-correlación-e-imagen-estéreo)
11. [Modo archivo](#11-modo-archivo)
12. [Ajustes](#12-ajustes)
13. [Plug-in VST3](#13-plug-in-vst3)
14. [OBS Studio](#14-obs-studio)
15. [Línea de comandos](#15-línea-de-comandos)
16. [Flujos de trabajo recomendados](#16-flujos-de-trabajo-recomendados)
17. [Solución de problemas](#17-solución-de-problemas)
18. [Archivos y carpetas del programa](#18-archivos-y-carpetas-del-programa)
19. [Privacidad](#19-privacidad)
20. [Glosario](#20-glosario)

---

## 1. Qué es LOUDNA

LOUDNA es un medidor de **sonoridad** (loudness), es decir, del volumen que percibe el oído, y
de **true peak**, el pico real de la señal. Sigue ITU-R BS.1770-5 y EBU R 128. Sirve para
comprobar si un audio tiene el nivel adecuado para el lugar donde se va a entregar: una cadena
de televisión, Spotify, YouTube, un pódcast, un cine o una retransmisión en directo.

Son tres programas que miden de la misma forma:

| Parte | Para qué sirve |
|---|---|
| **Aplicación** (independiente) | Medir en tiempo real una interfaz de audio, lo que reproduce el ordenador (loopback) o una fuente de OBS Studio, y analizar archivos de audio y vídeo |
| **Plug-in VST3** | Medir dentro de una estación de trabajo de audio (DAW), un editor de vídeo o un programa de streaming, en la pista o el bus donde se inserte |
| **Analizador de línea de comandos** (`loudna-analyze`) | Comprobar muchos archivos a la vez, en scripts y en el control de calidad automatizado |

**¿Por qué medir la sonoridad?** Las cadenas y las plataformas exigen un nivel de sonoridad
definido. Si el audio lo supera, se rechaza en la entrega o la plataforma baja el volumen
automáticamente y se pierde la sonoridad extra que buscaba en la masterización. Si se queda por
debajo, el programa suena más bajo que los demás. Los medidores de pico habituales (dBFS) no
indican el volumen percibido, solo el nivel máximo de la señal. La sonoridad sí.

---

## 2. Conceptos de sonoridad

Esta sección explica los términos que aparecen en pantalla. Si ya conoce EBU R 128, pase a la
[sección 4](#4-primeros-pasos).

### 2.1 Sonoridad, nivel y pico

- **Pico (dBFS):** el valor de muestra más alto de la señal. Indica si la señal va a saturar,
  pero no lo fuerte que *suena*. Un bombo seco y una voz comprimida pueden tener el mismo pico
  y sonoridades percibidas muy distintas.
- **Sonoridad:** una medida de la intensidad *percibida*. BS.1770 aplica un filtro que imita la
  sensibilidad del oído (la **ponderación K**: atenúa los graves y realza un poco los agudos),
  suma la energía de los canales y la promedia en el tiempo.

### 2.2 Unidades: LUFS, LKFS, LU y dBTP

| Unidad | Significado |
|---|---|
| **LUFS** | *Loudness Units relative to Full Scale*. Denominación de la EBU. Cuanto más cerca de 0, más fuerte. La televisión europea pide -23 LUFS; la música en streaming ronda los -14 LUFS |
| **LKFS** | *Loudness, K-weighted, relative to Full Scale*. Denominación de la ITU y la ATSC. **Es exactamente la misma magnitud que LUFS**: -24 LKFS = -24 LUFS |
| **LU** | *Loudness Unit*. Una diferencia de sonoridad. 1 LU equivale a 1 dB. En LOUDNA, la unidad "LU" muestra cada valor **relativo al objetivo de la norma**: 0 LU está en el objetivo, +2 LU está 2 dB por encima |
| **dBTP** | *Decibels True Peak*. El nivel de true peak (vea 2.5) relativo al fondo de escala |

### 2.3 Las tres ventanas de tiempo: momentánea, corto plazo e integrada

La sonoridad es siempre un promedio sobre algún intervalo. La EBU define tres:

| Medida | Ventana | Para qué sirve |
|---|---|---|
| **Momentánea (M)** | Últimos 400 ms, actualizada 10 veces por segundo | Reacción rápida: subidas bruscas, gritos, explosiones. La siguen el dial exterior del radar y el piloto "Alto" |
| **Corto plazo (S)** | Últimos 3 s, actualizada 10 veces por segundo | La sonoridad "de ahora", como el oído percibe una frase o un pasaje musical. Es lo que dibuja el radar y lo que comprueban las normas con límites de corto plazo |
| **Integrada (I)** | Desde el último **Reiniciar** hasta ahora (o el archivo completo) | La sonoridad del **programa completo**. Es el número que piden las normas de entrega. En LOUDNA aparece como **Sonoridad del programa** |

LOUDNA también mide la **sonoridad deslizante (10 s)**, el promedio de los últimos 10
segundos, útil para seguir una tendencia sin la agitación del corto plazo.

### 2.4 Gating: por qué el silencio no baja la integrada

Si la integrada fuera un promedio simple, las pausas y los silencios la harían bajar, y un
programa con muchas pausas parecería más bajo de lo que suena. Por eso BS.1770 usa dos
**puertas** (gates):

1. **Puerta absoluta (-70 LUFS):** se ignoran los bloques más bajos (prácticamente silencio).
2. **Puerta relativa (-10 LU):** tras la primera puerta, también se ignoran los bloques que
   están más de 10 LU por debajo del promedio.

Así, la integrada representa las partes del programa que realmente se oyen.

### 2.5 True peak y pico de muestra

El audio digital se guarda en muestras, pero la señal analógica reconstruida entre dos muestras
puede superar a ambas. Estos **picos entre muestras** (*inter-sample peaks*) no aparecen en un
medidor de pico normal, pero pueden distorsionar en el conversor digital-analógico o al
codificar en MP3, AAC u Opus.

El **true peak** se mide con sobremuestreo (al menos 4 veces a 48 kHz), lo que revela esos
picos. Por eso las normas limitan el true peak a -1 dBTP, -2 dBTP o incluso -3 dBTP, y no a
0 dBFS: el margen evita la distorsión cuando el audio se convierte o se codifica con pérdidas.

El **pico de muestra** (*sample peak*, en dBFS) es el valor de muestra más alto, sin
sobremuestreo. Aparece en la salida de la línea de comandos.

### 2.6 Rango de sonoridad (LRA)

El **LRA** (*Loudness Range*, EBU Tech 3342) mide cuánto **varía** la sonoridad a lo largo del
programa, en LU. Toma los valores de corto plazo, descarta el silencio (puerta absoluta de
-70 LUFS y relativa de -20 LU) y calcula la distancia entre el percentil 10 y el percentil 95.
Los extremos quedan fuera, así que un único golpe no aumenta el LRA.

- **LRA bajo (hasta 5 LU):** audio muy uniforme. Es el caso de los anuncios, la radio
  comprimida y la música pop masterizada fuerte.
- **LRA medio (5 a 15 LU):** la mayoría de los programas de televisión y la música con
  dinámica.
- **LRA alto (más de 15 LU):** películas, música clásica. En casa o en el móvil, el oyente
  puede tener que tocar el volumen continuamente.

Algunas normas limitan el LRA. La Portaria 354 brasileña, por ejemplo, exige 15 LU como máximo.

### 2.7 PLR: relación pico/sonoridad

El **PLR** (*Peak to Loudness Ratio*) es el true peak máximo menos la sonoridad integrada.
Indica cuánto espacio tienen los picos por encima del volumen medio:

- **PLR alto (más de 15 dB):** audio dinámico, con los transitorios conservados.
- **PLR bajo (menos de 8 dB):** audio muy comprimido o limitado.

### 2.8 Normas de entrega y normalización

Una **norma de entrega** define:

- el **objetivo**: la sonoridad integrada esperada (por ejemplo -23 LUFS);
- la **tolerancia**: cuánto puede quedar la integrada por encima o por debajo del objetivo (por
  ejemplo ±0,5 LU);
- el **true peak máximo** (por ejemplo -1 dBTP);
- a veces otros límites: LRA máximo y máximos o mínimos de corto plazo o momentáneos.

Las plataformas de streaming aplican **normalización**: miden la sonoridad de cada pista y
bajan el volumen de las que superan su nivel de referencia. Algunas también suben el de las que
quedan por debajo. Por eso, masterizar por encima de la referencia no hace que la música suene
más fuerte en la plataforma; solo le quita dinámica.

### 2.9 Ponderación de canales y disposiciones

Al sumar los canales, BS.1770-5 da a cada canal un peso según su posición:

| Posición del canal | Peso |
|---|---|
| LFE (subwoofer) | Excluido de la medición |
| Laterales y surround (elevación inferior a 30° y acimut entre 60° y 120°, como Ls/Rs a ±110°) | 1,41 (unos +1,5 dB) |
| Todas las demás (frontales L/C/R, surround traseros a ±135°, canales de altura) | 1,0 |

LOUDNA aplica estos pesos automáticamente en mono, estéreo, 5.1, 7.1, 7.1.4, 9.1.6 y
cualquier disposición de hasta 32 canales.

### 2.10 Downmix

Quien ve un programa 5.1 en un equipo estéreo, o un programa estéreo en un altavoz mono, oye un
**downmix**: los canales sumados en menos canales. Según la mezcla, el downmix puede sonar más
fuerte o más bajo que el original. LOUDNA mide esta diferencia como **desviación del downmix**
(vea la [sección 12.5](#125-pestaña-downmix)).

### 2.11 Correlación e imagen estéreo

- **Correlación de fase:** compara el canal izquierdo con el derecho. +1 = los dos son iguales
  (mono). 0 = sin relación (estéreo muy abierto). Valores negativos = los canales se anulan: en
  mono, partes del sonido desaparecen.
- **Imagen estéreo:** muestra hacia qué lado se inclina el sonido y lo abierto que es.

### 2.12 Espectro

El **analizador de espectro** divide el sonido en bandas de frecuencia (de graves a agudos) y
muestra el nivel de cada una. Ayuda a detectar exceso de graves, falta de brillo o resonancias.

### 2.13 ADM y audio inmersivo

Las mezclas inmersivas (como las de Dolby Atmos) pueden estar **basadas en objetos**: sonidos
con una posición en el espacio en lugar de canales fijos. **ADM** (*Audio Definition Model*,
ITU-R BS.2076) describe esos objetos dentro de un archivo BWF/WAV. Como los objetos no tienen
canales fijos, primero hay que **renderizarlos**, es decir, convertirlos a una disposición de
altavoces, antes de medirlos. LOUDNA lo hace con el renderizador abierto ITU-R BS.2127 (vea la
[sección 11.9](#119-disposiciones-y-audio-inmersivo)).

---

## 3. Instalación y desinstalación

### Instalar

1. Ejecute el instalador y elija el idioma. La aplicación usará el mismo idioma (puede
   cambiarlo después en **Ajustes > General > Idioma**).
2. Lea y acepte los términos de uso.
3. Elija los componentes:
   - **Aplicación**: el medidor independiente;
   - **Plug-in VST3**: se instala en la carpeta VST3 común del sistema;
   - **Analizador de línea de comandos**: `loudna-analyze`;
   - **Filtro de OBS Studio**: para medir fuentes de OBS (vea la [sección 14](#14-obs-studio)).
4. Confirme las carpetas. Por defecto se usan la carpeta de programas y la carpeta VST3 común
   del sistema.

Los archivos de vídeo y los códecs de audio más comunes funcionan tras la instalación. No hace
falta instalar nada más.

**Sistemas:** Windows 10/11 de 64 bits. Linux (Debian/Ubuntu x64) y macOS están previstos.

### Desinstalar

En **Configuración de Windows > Aplicaciones**. Después de quitar el programa, el
desinstalador pregunta si también quiere borrar (no hay nada marcado):

- **ajustes, normas guardadas y registro de diagnóstico** (`%APPDATA%\LOUDNA`);
- **archivos generados**: registros de medición e informes guardados en la carpeta
  predeterminada (`Documentos\LOUDNA`). Si eligió otra carpeta para los registros, solo se
  borran los archivos `live-*.csv` de esa carpeta.

---

## 4. Primeros pasos

### Medir una canción o un vídeo terminado

1. Abra LOUDNA y haga clic en **ARCHIVO** en la barra superior.
2. Arrastre el archivo a la ventana o haga clic en **+**.
3. Elija la norma en la lista de la barra superior (por ejemplo **Spotify** o **EBU R 128**).
4. Cuando el estado cambie a **Analizado**, seleccione el archivo y lea el resultado en la
   barra inferior: **Conforme**, **Cerca del límite** o **No conforme**.

### Medir lo que reproduce el ordenador

1. Haga clic en **EN DIRECTO**.
2. En la lista de entradas, elija **Loopback: salida predeterminada**.
3. Reproduzca el audio (navegador, reproductor, DAW) y haga clic en **Reiniciar** al comienzo
   del pasaje que quiera medir.

### Medir una interfaz de audio

1. Haga clic en **EN DIRECTO** y elija la interfaz en la lista de entradas.
2. En **Ajustes > General > Ajustes del dispositivo de audio...**, compruebe los canales de
   entrada, la frecuencia de muestreo y el búfer.
3. Haga clic en **Reiniciar** al comienzo del programa.

---

## 5. La ventana principal

![Modo en directo: radar de sonoridad, lecturas y medidores de true peak](images/es-ES/live.png)

La ventana tiene tres franjas: la barra superior, la zona central y la barra inferior.

### 5.1 Barra superior

De izquierda a derecha:

| Control | Qué hace |
|---|---|
| **EN DIRECTO / ARCHIVO** | Cambia entre el modo en directo (medición en tiempo real) y el modo archivo (análisis de archivos). Solo en la aplicación; el plug-in mide siempre en directo |
| **Visualización principal** | Elige lo que muestra la zona más grande de la ventana: Radar, Historial de sonoridad, Barras, Distribución de sonoridad, Analizador de espectro o Vectorscopio ([sección 8](#8-visualización-principal)) |
| **Entrada** | Solo en la aplicación, modo en directo. Elige la fuente de audio: dispositivo, loopback o fuente de OBS ([sección 7.1](#71-elegir-la-entrada)) |
| **Norma** | La norma de entrega usada para el objetivo, los límites y los colores de conformidad. Pase el ratón por encima para ver de dónde vienen sus valores ([sección 6](#6-normas-de-entrega)) |
| **Engranaje** | Abre la ventana de ajustes, con todas las opciones del programa ([sección 12](#12-ajustes)) |

### 5.2 Zona central

Muestra la vista del modo actual:

- **Modo en directo:** la visualización principal, la columna de lecturas, los medidores de
  pico, la correlación y la imagen estéreo.
- **Modo archivo:** la lista de archivos (pool de medios) y los detalles del archivo
  seleccionado.

### 5.3 Barra inferior

| Elemento | Qué muestra o hace |
|---|---|
| **Pausa** | Modo en directo. Detiene la medición sin borrar los resultados. Vuelva a pulsar para continuar. Útil para saltarse una pausa publicitaria que no forma parte del programa |
| **Reiniciar** | Modo en directo. Borra todas las mediciones (integrada, LRA, máximos, contadores, historial) y vuelve a empezar. Úselo al comienzo de cada programa |
| **Registro** | Modo en directo. Graba las lecturas en un archivo CSV mientras está activado ([sección 7.5](#75-registro-de-medición-csv)) |
| **Estado del audio** | Lo que está llegando: "Esperando audio", "recibiendo audio", "silencio: no se reproduce nada en esta salida" (loopback) y, en el plug-in, el transporte del host ("reproduciendo" / "detenido") |
| **Cortes de audio** | Cuántas veces ha fallado el búfer de audio (*dropouts*). Si este número aumenta, aumente el búfer ([sección 17](#17-solución-de-problemas)) |
| **Objetivo** | El objetivo de la norma elegida, por ejemplo "Objetivo -23 LUFS" |
| **Monitor** | Botón de altavoz y volumen: envía el audio al dispositivo de salida para escucharlo ([sección 7.4](#74-monitor)) |
| **Resultado** | **Conforme** (verde), **Cerca del límite** (ámbar) o **No conforme** (rojo). Solo aparece cuando ya existe una sonoridad integrada |
| **Seguir transporte / Reiniciar al reproducir** | Solo en el plug-in ([sección 13](#13-plug-in-vst3)) |

---

## 6. Normas de entrega

![Lista de normas de entrega, agrupada por categoría, con barra de desplazamiento](images/es-ES/standards.png)

### 6.1 Para qué sirve la norma elegida

La norma define:

- el **objetivo** que se muestra en la barra inferior y en lo alto del radar (a las 12);
- la **franja de tolerancia** (verde) en el radar y en el historial;
- los **colores** de las lecturas y el **resultado** de la barra inferior;
- el **límite de true peak** que enciende el piloto **Pico** y se marca en los medidores de
  pico (por defecto);
- los **límites de corto plazo** (líneas discontinuas y recuento "Por encima / por debajo"),
  cuando la norma los define;
- la referencia que usan las lecturas en **LU** y la lectura **Ganancia hasta el objetivo**.

Cambiar la norma no cambia la medición, solo la comparación. Puede cambiarla en cualquier
momento, incluso con un archivo ya analizado, sin volver a analizarlo.

### 6.2 Preajustes

La lista agrupa los preajustes por categoría. Pase el ratón sobre la lista para ver de dónde
vienen los valores del preajuste elegido: especificación oficial o nivel ampliamente difundido.

| Norma | Objetivo | Tolerancia | True peak máx. | Otros límites |
|---|---|---|---|---|
| **Radiodifusión** | | | | |
| EBU R 128 | -23 LUFS | ±0,5 LU | -1 dBTP | |
| EBU R 128 (en directo) | -23 LUFS | ±1 LU | -1 dBTP | |
| EBU R 128 s1 (formato corto / anuncios) | -23 LUFS | ±0,5 LU | -1 dBTP | corto plazo máx. -18 LUFS |
| ATSC A/85 (EE. UU.) | -24 LKFS | ±2 dB | -2 dBTP | |
| Brasil - Portaria MC 354/2012 | -23 LKFS | ±2 LU | – | LRA ≤ 15 LU |
| Brasil - anuncios de TV (entrega) | -23 LUFS | +0 / -1 LU | -3 dBTP | LRA ≤ 8 LU |
| OP-59 (Australia) | -24 LKFS | ±1 LU | -2 dBTP | |
| ARIB TR-B32 (Japón) | -24 LKFS | ±1 LU | -1 dBTP | |
| **Streaming** | | | | |
| Streaming - música | -14 LUFS | ±1 LU | -1 dBTP | |
| Streaming - voz / pódcast | -16 LUFS | ±1 LU | -1 dBTP | AES TD1004 |
| **Plataformas de streaming - audio** | | | | |
| Spotify | -14 LUFS | ±1 LU | -1 dBTP | oficial |
| Spotify (Alto) | -11 LUFS | ±1 LU | -2 dBTP | ajuste "Alto" de la aplicación |
| Apple Music | -16 LUFS | ±1 LU | -1 dBTP | nivel medido |
| Apple Podcasts | -16 LKFS | ±1 LU | -1 dBTP | oficial |
| YouTube Music | -14 LUFS | ±1 LU | -1 dBTP | nivel medido |
| Deezer | -15 LUFS | ±1 LU | -1 dBTP | |
| TIDAL | -14 LUFS | ±1 LU | -1 dBTP | |
| Amazon Music | -14 LUFS | ±1 LU | -2 dBTP | |
| **Plataformas de streaming - vídeo** | | | | |
| YouTube | -14 LUFS | ±1 LU | -1 dBTP | nivel medido |
| Netflix | -27 LKFS | ±2 LU | -2 dBTP | con puerta de diálogo (vea abajo) |
| Prime Video | -24 LKFS | ±2 LU | -2 dBTP | sigue ATSC A/85 |
| HBO Max | -24 LKFS | ±2 LU | -2 dBTP | oficial |
| Vimeo | -16 LUFS | ±1 LU | -1 dBTP | referencia de AES TD1004 |
| **Música** | | | | |
| Música - referencia | -18 LUFS | ±2 LU | -1 dBTP | producción de música dinámica |

**Atención:**

- **Netflix** mide la sonoridad **con puerta de diálogo**, es decir, solo en los pasajes
  hablados. LOUDNA mide el programa completo, así que una mezcla con música y efectos fuertes
  marca más aquí. Use el preajuste como guía y compruebe el nivel del diálogo con una
  herramienta con puerta de diálogo antes de la entrega.
- **La especificación de cada proyecto prevalece siempre.** Compruebe la revisión vigente de
  cada norma antes de una entrega contractual o reglamentaria. Las fuentes están en
  [STANDARDS.md](STANDARDS.md).

### 6.3 Colores de conformidad

Cada lectura que limita la norma recibe un marcador de color:

| Color | Resultado | Criterio |
|---|---|---|
| Verde | **Conforme** | Dentro del límite |
| Ámbar | **Cerca del límite** | A menos de 0,5 LU (o dB) del límite |
| Rojo | **No conforme** | Fuera del límite |

El **resultado** de la barra inferior reúne todas las comprobaciones de la norma y solo
aparece cuando ya existe una sonoridad integrada, lo que requiere unos segundos de audio por
encima de la puerta.

### 6.4 Norma personalizada

**Personalizado** (último elemento de la lista) es su propia norma, para especificaciones que
no están en la lista. Sus valores se definen en **Ajustes > Norma personalizada**
([sección 12.4](#124-pestaña-norma-personalizada)). Las normas que guarde con un nombre también
aparecen en la lista.

---

## 7. Modo en directo

Mide en tiempo real la entrada de audio elegida. Úselo para mezcla, masterización,
retransmisión en directo, grabación de pódcast o para comprobar lo que reproduce el ordenador.

### 7.1 Elegir la entrada

La lista de entradas (barra superior) muestra:

- **Dispositivos de audio:** todas las interfaces y tarjetas de sonido encontradas, agrupadas
  por tipo de controlador. En Windows: Windows Audio (WASAPI), DirectSound y ASIO. Aparece cada
  controlador ASIO instalado (el de su interfaz, un ASIO genérico, etc.), sin configuración
  adicional.
- **Loopback: ...:** lo que reproduce una salida del ordenador ([sección 7.2](#72-loopback)).
- **OBS: nombre de la fuente:** fuentes de OBS Studio que tienen el filtro LOUDNA
  ([sección 14](#14-obs-studio)).

La lista se lee de nuevo cada vez que se abre: también aparece un dispositivo conectado o un
controlador instalado con el programa abierto.

Los canales de entrada, la frecuencia de muestreo, el búfer y el dispositivo de salida están en
**Ajustes > General > Ajustes del dispositivo de audio...**.

### 7.2 Loopback

Los elementos **Loopback: ...** (aplicación, Windows) miden lo que reproduce un dispositivo de
salida: un navegador, un reproductor, una aplicación de streaming o de reuniones, o la mezcla
completa del sistema. No necesita cable virtual.

- **Loopback: salida predeterminada** sigue a la salida predeterminada de Windows cuando la
  cambia.
- Cuando no se reproduce nada se mide silencio y el tiempo de medición sigue corriendo. Tras
  3 s de silencio la barra de estado lo indica ("silencio: no se reproduce nada en esta
  salida"): compruebe que el sonido va a la salida elegida.
- Un controlador ASIO (incluido ASIO4ALL) o el modo exclusivo de WASAPI quitan la tarjeta de
  sonido a Windows y silencian los demás programas. Por eso, al elegir una entrada loopback, el
  dispositivo del propio LOUDNA vuelve a Windows Audio compartido.

**Usos habituales:** comprobar la sonoridad de una canción en Spotify o YouTube, medir el audio
de una videollamada, medir la salida de una DAW sin insertar un plug-in.

### 7.3 Fuentes de OBS

Vea la [sección 14](#14-obs-studio).

### 7.4 Monitor

El botón de **altavoz** de la barra inferior envía la entrada al dispositivo de salida para
escucharla. El control deslizante de al lado ajusta el volumen.

- Empieza **desactivado**, para evitar realimentación cuando la entrada es un micrófono.
- Con una entrada loopback ya oye la propia salida: deje el monitor desactivado.
- El volumen del monitor no afecta a la medición.

### 7.5 Registro de medición (CSV)

El botón **Registro** graba las lecturas en un archivo CSV mientras está activado. Cada fila
contiene: hora, momentánea, corto plazo, integrada, rango de sonoridad, true peak máximo,
sonoridad deslizante, desviación del downmix, por encima y por debajo.

- Intervalo entre filas: 100 ms, 1 s (predeterminado) o 10 s, en **Ajustes > General**.
- Carpeta: por defecto `Documentos\LOUDNA\Logs`; se puede elegir otra en
  **Ajustes > General**. La carpeta se crea cuando empieza el primer registro.
- Los archivos se llaman `live-*.csv`. La ayuda del botón muestra el archivo que se está
  escribiendo.

**Para qué sirve:** demostrar el nivel de una retransmisión (justificante para la cadena o el
cliente), seguir horas de programación o llevar los datos a una hoja de cálculo.

### 7.6 Pausa y Reiniciar

- **Pausa** detiene la medición y conserva los resultados. Úsela para dejar fuera un pasaje
  que no forma parte del programa (una pausa, un ensayo).
- **Reiniciar** lo borra todo y vuelve a empezar. **Reinicie al comienzo de cada programa**;
  si no, la integrada mezcla el programa actual con lo que sonó antes.

---

## 8. Visualización principal

El cuadro **Visualización principal** (barra superior) elige lo que muestra la zona más grande
de la ventana: **Radar**, **Historial de sonoridad**, **Barras**, **Distribución de
sonoridad**, **Analizador de espectro** o **Vectorscopio**. La elección se guarda y se usa en el
modo en directo y en el modo archivo. La columna de lecturas, los medidores de pico, la
correlación y la imagen estéreo siguen visibles con todas las visualizaciones.

Ninguna visualización cambia la medición: solo muestran los mismos valores de formas distintas.
Elija la que responde a su pregunta:

| Pregunta | Visualización |
|---|---|
| ¿Cómo se comportó el programa en los últimos minutos u horas? | Radar |
| ¿En qué momento exacto subió o bajó la sonoridad? | Historial de sonoridad |
| ¿Cuáles son los valores ahora, uno al lado de otro? | Barras |
| ¿El programa pasó la mayor parte del tiempo en el objetivo? ¿Qué dinámica tiene? | Distribución de sonoridad |
| ¿Es correcto el equilibrio entre graves, medios y agudos? | Analizador de espectro |
| ¿La imagen estéreo es demasiado abierta, demasiado estrecha o tiene un problema de fase? | Vectorscopio |

### 8.1 Colores de sonoridad (comunes a todas las visualizaciones)

El radar, las barras, la distribución y el dial momentáneo pintan cada nivel de sonoridad con
el mismo color, según su distancia al **objetivo** de la norma. Los límites de las franjas
dependen de la **tolerancia** de la norma elegida:

| Color | Franja (respecto al objetivo) | Ejemplo con EBU R 128 (objetivo -23, ±0,5 LU) |
|---|---|---|
| Azul | Más de 24 LU por debajo | por debajo de -47 LUFS |
| Verde azulado | De 24 a 12 LU por debajo | -47 a -35 LUFS |
| Verde | De 12 LU por debajo hasta la tolerancia inferior menos 2 LU | -35 a -25,5 LUFS |
| Verde claro (en el objetivo) | De la tolerancia inferior menos 2 LU hasta la tolerancia superior | -25,5 a -22,5 LUFS |
| Amarillo | De la tolerancia superior hasta 6 LU por encima de ella | -22,5 a -16,5 LUFS |
| Rojo | Más de 6 LU por encima de la tolerancia superior | por encima de -16,5 LUFS |

Es decir: el **verde claro** es la zona buena, el **amarillo** avisa de que está alto y el
**rojo** indica que está demasiado alto. Los verdes más oscuros y el azul marcan pasajes bajos,
como voces suaves, pausas y fundidos.

La **franja verde translúcida** que aparece detrás del historial, las barras y la distribución
es la tolerancia exacta de la norma (en el ejemplo, de -23,5 a -22,5 LUFS).

### 8.2 Radar

![Radar](images/es-ES/live.png)

El radar muestra la historia reciente de la sonoridad de corto plazo en un círculo, como la
pantalla de un radar, y la sonoridad momentánea en un dial a su alrededor. Es la visualización
más usada en radiodifusión, porque muestra de un vistazo cómo se ha comportado el programa y si
está en el objetivo ahora.

#### Elementos del radar

| Elemento | Qué significa |
|---|---|
| **Aguja** (línea clara que gira) | La posición actual. Gira en el sentido de las agujas del reloj y da una vuelta completa en el tiempo elegido en **Radar: tiempo por vuelta** |
| **Zona coloreada** | La sonoridad de **corto plazo** (3 s) a lo largo del tiempo. Cada porción es un instante: cuanto más lejos del centro, más fuerte. La porción se pinta en capas de color desde el centro hasta el valor, así que el **color del borde exterior** de cada porción es el que indica el nivel de ese momento ([sección 8.1](#81-colores-de-sonoridad-comunes-a-todas-las-visualizaciones)) |
| **Hueco delante de la aguja** | La porción justo delante de la aguja se borra. Lo que queda detrás de la aguja es reciente; lo que hay más allá del hueco es de la vuelta anterior y se va sobrescribiendo |
| **Agujero central** | El fondo de la escala: los valores iguales o inferiores a 6 anillos por debajo del objetivo (-36 LU por defecto), como el silencio, quedan ocultos ahí |
| **Anillos** | Niveles fijos de sonoridad, cada **LU entre anillos** (6 LU por defecto). Hay 6 por debajo del objetivo y 2 por encima. El anillo del **objetivo** es más claro y grueso |
| **Números en el radio de las 12** | El valor de los anillos: objetivo, -6, -12, -18 (por defecto), en la unidad elegida. En pantallas pequeñas se omiten algunos números para que no se solapen |
| **Borde exterior de la zona** | La parte superior de la escala: 2 anillos por encima del objetivo (+12 LU por defecto). Los valores superiores tocan el borde |
| **Radios** (líneas del centro hacia fuera) | Dividen la vuelta en 12 partes, como las horas de un reloj. Con 5 min por vuelta, cada radio vale 25 s; con 1 h, 5 min; con 24 h, 2 h |
| **Anillos discontinuos** | Rojo: máximo de corto plazo de la norma. Azul: mínimo. Solo aparecen si la norma los define (por ejemplo EBU R 128 s1) y si **Límites de corto plazo en los gráficos** está activado |
| **Dial momentáneo** (marcas alrededor del círculo) | La sonoridad **momentánea** (400 ms). Vea más abajo |
| **Piloto Pico** (esquina superior izquierda) | Rojo cuando el true peak supera el nivel de alerta. Queda encendido durante el tiempo de **Retención de la lámpara "Pico"** |
| **Piloto Alto** (esquina superior derecha) | Rojo cuando la momentánea supera el objetivo en el valor de **Piloto "Alto"** (8 LU por defecto). Avisa de gritos, explosiones o cortinillas demasiado altas |
| **Preajuste** (esquina inferior izquierda) | El nombre de la norma en uso. Solo en el modo en directo; en el modo archivo el nombre del archivo está en la cabecera de los detalles |
| **Unidad y tiempo** (esquina inferior derecha) | La unidad de sonoridad en uso (LUFS, LKFS o LU) y el **tiempo de medición** desde el último Reiniciar. En modo archivo, la duración del archivo o el tiempo hasta el cursor |

**Cuánto tiempo cabe en una porción:** el radar tiene como máximo 720 porciones por vuelta.
Cuando cada porción cubre más de 100 ms (en vueltas de 2 min o más), muestra el valor de corto
plazo **más alto** de ese intervalo, para que no desaparezca ninguna subida. Con 24 h por
vuelta, cada porción cubre 2 minutos.

#### Dial momentáneo

Las marcas alrededor del círculo forman un medidor en arco, una marca por LU:

- **Inicio** a las 6, muy por debajo del objetivo (dos veces el rango del dial por debajo del
  objetivo: -36 LU con +18 LU, -18 LU con +9 LU).
- **Objetivo** a las 12.
- **+18 LU** (o **+9 LU**) a las 3, según **Radar: rango del dial momentáneo**.
- **Final** a las 4.
- Las marcas se encienden desde el inicio hasta el valor momentáneo actual, con los colores de
  la [sección 8.1](#81-colores-de-sonoridad-comunes-a-todas-las-visualizaciones).
- Una única **marca gris claro** indica la **momentánea máxima** desde el último Reiniciar.
- Los números alrededor aparecen cada tercio del rango: cada 6 LU con +18 LU, cada 3 LU con
  +9 LU.

**Por qué +9 LU:** en un programa mantenido cerca del objetivo (por ejemplo un informativo de
televisión), +9 LU amplía la escala y deja ver variaciones pequeñas. Para música o programas
muy dinámicos, +18 LU evita que el dial esté al máximo todo el tiempo.

#### En modo archivo

- El archivo completo ocupa **una vuelta**. Durante el análisis, el círculo se va llenando.
- Sin cursor, la aguja queda al final y el dial muestra la **momentánea máxima** del archivo.
- Con cursor, el radar muestra el archivo solo hasta el cursor, y el dial muestra la
  momentánea en ese punto.

#### Ajustes que afectan al radar

| Ajuste | Efecto en el radar |
|---|---|
| **Norma** (barra superior) | Posición del objetivo, límites de los colores (tolerancia), anillos discontinuos y nivel del piloto Pico (en el modo "Límite de la norma") |
| **Medidores > Unidad de sonoridad** | Números de los anillos, del dial y unidad de la esquina. En LU, el objetivo aparece como 0 |
| **Medidores > Radar: tiempo por vuelta** | Tiempo de una vuelta: 1 min, 5 min, 15 min, 1 h, 4 h o 24 h. También define la ventana del historial de sonoridad ([sección 8.3](#83-historial-de-sonoridad)) |
| **Medidores > Radar: LU entre anillos** | Distancia entre los anillos (3 a 12 LU) y, con ella, toda la escala: de -6 a +2 anillos alrededor del objetivo |
| **Medidores > Radar: rango del dial momentáneo** | +9 o +18 LU a las 3 |
| **Medidores > Piloto "Alto"** | Cuánto tiene que superar la momentánea el objetivo para encender el piloto |
| **Medidores > Lámpara "Pico" y marca en los medidores de pico** | Nivel que enciende el piloto Pico (límite de la norma, un nivel fijo o desactivado) |
| **Medidores > Retención de la lámpara "Pico"** | Cuánto tiempo queda encendido el piloto |
| **Medidores > Límites de corto plazo en los gráficos** | Muestra u oculta los anillos discontinuos |
| **Reiniciar** | Borra el radar, el máximo del dial, los pilotos y el tiempo |

**Consejo de uso:** en un programa bien nivelado, la zona coloreada forma un anillo casi
redondo, con el borde verde claro pegado al anillo del objetivo. Las puntas amarillas o rojas
muestran pasajes fuertes; los "mordiscos" hacia el centro muestran pasajes bajos o pausas.

### 8.3 Historial de sonoridad

![Historial de sonoridad](images/es-ES/history.png)

Un gráfico de líneas: el tiempo en el eje horizontal y la sonoridad en el eje vertical.

#### Elementos del historial

| Elemento | Qué significa |
|---|---|
| **Línea amarilla gruesa** | Sonoridad de **corto plazo** (3 s). Es la curva principal |
| **Línea azul claro fina** | Sonoridad **momentánea** (400 ms). Más agitada, muestra las subidas rápidas |
| **Línea blanca discontinua** | Sonoridad **integrada** actual. Muestra si el programa en su conjunto está en el objetivo |
| **Franja verde translúcida** | La tolerancia de la norma alrededor del objetivo |
| **Líneas discontinuas roja y azul** | Máximo y mínimo de corto plazo de la norma, cuando los define |
| **Escala de la izquierda** | De 36 LU por debajo a 12 LU por encima del objetivo, con un número cada 6 LU en la unidad elegida. La línea del objetivo es más clara |
| **Leyenda** (esquina superior derecha) | Identifica las tres líneas. Desaparece cuando la ventana es demasiado estrecha |
| **Regla de tiempo** (abajo) | En modo en directo: lo más reciente queda a la derecha, marcado **ahora**, y las demás marcas indican hace cuánto (por ejemplo -2:30). En modo archivo: de 0:00 hasta la duración |
| **Línea azul vertical** | Solo en modo archivo: el cursor. La parte posterior queda oscurecida |

**Detalles:**

- Los valores por debajo de la escala (silencio) no se dibujan: la línea se interrumpe.
- Cuando hay más puntos que píxeles (ventanas largas), cada columna de píxeles muestra el valor
  **más alto** de ese intervalo, para que no desaparezca ninguna subida.
- En modo en directo, el gráfico se desplaza hacia la izquierda y empieza a llenarse por la
  derecha después de un Reiniciar.
- En modo archivo, la línea de la integrada muestra la integrada **hasta el cursor**, si lo hay.

#### Ajustes que afectan al historial

| Ajuste | Efecto |
|---|---|
| **Norma** | Posición del objetivo, franja de tolerancia y líneas de límite |
| **Medidores > Unidad de sonoridad** | Números de la escala |
| **Medidores > Radar: tiempo por vuelta** | **Cuánto tiempo muestra el gráfico en modo en directo**: 1 min, 5 min, 15 min, 1 h, 4 h o 24 h. El nombre cita el radar, pero la opción vale para las dos visualizaciones |
| **Medidores > Límites de corto plazo en los gráficos** | Muestra u oculta las líneas discontinuas |
| **Reiniciar** | Borra el gráfico |

### 8.4 Barras

Medidores de barra verticales, con el formato tradicional de las mesas de mezclas.

#### Elementos de las barras

| Elemento | Qué significa |
|---|---|
| **Barra Momentáneo** | Sonoridad momentánea (400 ms) |
| **Barra Corto plazo** | Sonoridad de corto plazo (3 s) |
| **Barra Integrado** | Sonoridad integrada desde el Reiniciar. Debajo aparece también el **LRA** en LU |
| **Colores dentro de las barras** | Los colores de la [sección 8.1](#81-colores-de-sonoridad-comunes-a-todas-las-visualizaciones), apilados desde abajo hasta el valor |
| **Línea blanca en lo alto de la barra** | El valor exacto |
| **Número debajo de la barra** | El valor en la unidad elegida |
| **Escala de la izquierda** | La misma del historial: de 36 LU por debajo a 12 LU por encima del objetivo, cada 6 LU |
| **Franja verde translúcida** | La tolerancia de la norma |
| **Barra True peak (dBTP)** (a la derecha) | El **true peak máximo** desde el Reiniciar, en su propia escala de -30 a +3 dBTP. La parte por encima del límite de true peak de la norma es roja |
| **Marca roja en la barra de true peak** | El límite de true peak de la norma (-1 dBTP cuando la norma no define ninguno) |
| **Número del true peak** | Se vuelve rojo cuando supera el límite |

**En modo archivo:** sin cursor, las barras Momentáneo y Corto plazo muestran los **máximos**
del archivo y la Integrado el valor del archivo completo. Con cursor, muestran los valores en
ese punto.

#### Ajustes que afectan a las barras

| Ajuste | Efecto |
|---|---|
| **Norma** | Objetivo, franja de tolerancia, colores y límite de la barra de true peak. La barra de true peak usa siempre el límite de la norma, aunque el piloto Pico tenga otro nivel |
| **Medidores > Unidad de sonoridad** | Números de la escala y de los valores |
| **Reiniciar** | Pone a cero la integrada, el LRA y el true peak máximo |

### 8.5 Distribución de sonoridad

Un histograma tumbado: la sonoridad en el eje vertical (la misma escala del historial) y, en el
horizontal, cuánto tiempo pasó el programa en cada nivel.

#### Elementos de la distribución

| Elemento | Qué significa |
|---|---|
| **Barras horizontales** | Cada barra es una franja de 1 LU de sonoridad de corto plazo. La longitud es el tiempo pasado en ese nivel, relativo al nivel más frecuente: la barra más larga es el nivel en el que más estuvo el programa |
| **Colores de las barras** | Los colores de la [sección 8.1](#81-colores-de-sonoridad-comunes-a-todas-las-visualizaciones) |
| **Franja verde translúcida** | La tolerancia de la norma |
| **Franja azul con la etiqueta "LRA"** | El rango de sonoridad: del percentil 10 al percentil 95 de los valores de corto plazo, tras la puerta relativa de -20 LU, como en EBU Tech 3342 |
| **Líneas discontinuas roja y azul** | Máximo y mínimo de corto plazo de la norma, cuando los define |
| **"Dentro de la tolerancia: X %"** (título, a la derecha) | El porcentaje del tiempo en que el corto plazo estuvo dentro de la franja de tolerancia de la norma |
| **"LRA y LU"** (título, a la derecha) | El valor oficial del rango de sonoridad, el mismo de la lectura "Rango de sonoridad" |

**De dónde salen los datos:** en modo en directo se cuenta un valor de corto plazo cada 100 ms
desde el último Reiniciar. En modo archivo cuentan todos los valores a partir de la primera
ventana completa de 3 s, o solo hasta el cursor si lo hay. Mientras no hay datos aparece
"Esperando audio".

**Cómo interpretarla:**

- **Barras concentradas dentro de la franja verde** y porcentaje alto: el programa estuvo en el
  objetivo la mayor parte del tiempo.
- **Distribución estrecha** (LRA bajo): audio uniforme, muy comprimido.
- **Distribución ancha o con dos picos**: partes fuertes y bajas muy distintas, por ejemplo
  música fuerte y voces bajas. La integrada puede estar en el objetivo igualmente, pero el
  oyente tocará el volumen.

#### Ajustes que afectan a la distribución

| Ajuste | Efecto |
|---|---|
| **Norma** | Objetivo, colores, franja de tolerancia y, por tanto, el porcentaje "dentro de la tolerancia"; líneas de límite |
| **Medidores > Unidad de sonoridad** | Números de la escala |
| **Medidores > Límites de corto plazo en los gráficos** | Muestra u oculta las líneas discontinuas |
| **Reiniciar** | Vuelve a empezar el recuento |

### 8.6 Analizador de espectro

![Analizador de espectro](images/es-ES/spectrum.png)

Muestra el nivel de cada banda de frecuencia, de los graves (a la izquierda) a los agudos (a la
derecha), de 20 Hz a 20 kHz.

#### Elementos del espectro

| Elemento | Qué significa |
|---|---|
| **Título** | "Espectro (1/3 de octava)" con 31 bandas o "Espectro (octava)" con 10 bandas |
| **Barras** | El nivel de cada banda, en dB. **0 dB** equivale a una senoide a fondo de escala dentro de esa banda |
| **Color de las barras** | Depende del nivel absoluto: verde azulado en los niveles bajos (cerca de -84 dB), verde en los medios, ámbar cerca de la parte superior y rojo en 0 dB |
| **Línea blanca encima de la barra** | La **retención de pico**: el nivel reciente más alto de la banda. Queda fija 1,5 s y después baja |
| **Escala de la izquierda** | Nivel en dB, cada 6 dB (cada 12 dB con un rango de 84 o 96 dB) |
| **Regla de frecuencia** (abajo) | 31 Hz, 63 Hz, 125 Hz, 250 Hz, 500 Hz, 1 kHz, 2 kHz, 4 kHz, 8 kHz y 16 kHz |
| **Banda resaltada y texto en el título** | Al pasar el ratón sobre una banda, se resalta y el título muestra la frecuencia central, el nivel y el valor retenido. Por ejemplo: "125 Hz   -18.4 dB   (retención -12.0 dB)" |
| **Mensaje en el centro** | Aparece cuando no llega audio durante más de 0,6 s. En modo archivo: "Pulse reproducir para ver el espectro del archivo" |

**Qué entra en el espectro:** el promedio de los dos primeros canales, (L + R) / 2. El espectro
no usa la ponderación K: muestra el nivel de la señal en cada banda, no la sonoridad.

**Cómo interpretarlo:**

- La música y la voz suelen tener más energía en graves y medios, y caer suavemente en los
  agudos.
- Una banda muy por encima de sus vecinas puede indicar una resonancia o un exceso de
  ecualización.
- Mucha energía por debajo de 40 Hz suele ser ruido de baja frecuencia (viento, vibración,
  zumbido) que gasta margen sin oírse en altavoces pequeños.

#### Ajustes que afectan al espectro

Todos en **Ajustes > Analizadores**:

| Ajuste | Efecto |
|---|---|
| **Espectro: bandas** | 31 bandas (1/3 de octava, más detalle) o 10 bandas (octava, visión general). Cada banda de octava suma las tres bandas de tercio que la rodean |
| **Espectro: respuesta** | Velocidad de las barras. **Lento (1 s)**: equilibrio tonal medio, bueno para comparar mezclas. **Rápido (125 ms)**: sigue la música. **Impulso** (subida 35 ms, caída 1,5 s): capta transitorios como golpes y consonantes |
| **Espectro: parte superior de la escala** | El nivel de la parte superior del gráfico. Manual: de 0 a -24 dB. **Auto**: sigue a la banda más alta, redondeada hacia arriba en pasos de 6 dB (entre -48 y 0 dB); sube al instante y baja despacio |
| **Espectro: rango** | Cuántos dB muestra el gráfico por debajo de la parte superior: 48, 60, 72, 84 o 96 dB. Los rangos menores amplían las diferencias pequeñas |
| **Espectro: retención de pico** | Muestra u oculta las líneas blancas de pico |

### 8.7 Vectorscopio

Muestra la imagen estéreo como una nube de puntos. Cada punto es una muestra reciente del par
izquierdo/derecho.

#### Elementos del vectorscopio

| Elemento | Qué significa |
|---|---|
| **Círculo exterior** | El límite de la escala. Con escala fija, es el nivel elegido (0 dBFS por defecto) |
| **Círculo interior** | La mitad de la amplitud del círculo exterior (-6 dB) |
| **Eje vertical "M"** (Mid) | Señal **mono**: izquierdo igual al derecho. Una señal mono se convierte en una línea vertical |
| **Eje horizontal "+S / -S"** (Side) | Señal **fuera de fase**: izquierdo opuesto al derecho. Los puntos repartidos en horizontal indican contenido que se anula en mono |
| **Diagonal "L"** (arriba a la izquierda) | Señal **solo en el canal izquierdo** |
| **Diagonal "R"** (arriba a la derecha) | Señal **solo en el canal derecho** |
| **Nube de puntos** | El sonido actual. Los puntos que superan el círculo quedan fijos en el borde |
| **Texto en la esquina inferior derecha** | Con escala fija, el nivel del borde (por ejemplo "0 dBFS"). Con ganancia automática, la ganancia aplicada ahora (por ejemplo "Auto +12 dB") |
| **Mensaje en el centro** | Aparece cuando no llega audio. En modo archivo: "Pulse reproducir para ver la imagen estéreo del archivo" |

**Cómo leer las formas:**

| Forma de la nube | Significado |
|---|---|
| Línea vertical | Mono |
| Elipse vertical | Estéreo estrecho, con mucho contenido común |
| Nube redonda | Estéreo abierto, canales con poco en común |
| Nube inclinada hacia L o R | La mezcla se inclina hacia un lado |
| Nube tumbada en horizontal | Problema de fase: en mono, partes del sonido desaparecen. Compruébelo con la correlación |

El vectorscopio usa los dos primeros canales.

#### Ajustes que afectan al vectorscopio

| Ajuste | Efecto |
|---|---|
| **Analizadores > Vectorscopio: escala** | **Escala fija**: el borde del círculo es un nivel de 0 a -24 dBFS, en pasos de 6 dB; el tamaño de la nube muestra el nivel real. **Ganancia automática (lenta o rápida)**: amplía los programas bajos (hasta unos +30 dB) para que la nube siempre llene el vectorscopio; la rápida reacciona en una fracción de segundo, la lenta en unos segundos |

---

## 9. Columna de lecturas

La columna junto a la visualización principal muestra **seis valores**, elegidos y ordenados
en **Ajustes > Lecturas** ([sección 12.3](#123-pestaña-lecturas)).

### 9.1 Lecturas disponibles

| Lectura | Qué muestra | Para qué sirve |
|---|---|---|
| **Sonoridad del programa** | Sonoridad integrada, con gating, desde el último Reiniciar (o del archivo completo) | El número principal de la entrega. Es el que tiene que quedar en el objetivo |
| **True peak máx.** | Pico real más alto, con sobremuestreo (dBTP) | Comprobar que se respetó el límite de pico de la norma |
| **Sonoridad máx. (S)** o **(M)** | Valor de corto plazo o momentáneo más alto desde el Reiniciar. Cuál de los dos se elige en **Ajustes > Medidores** | Las normas para anuncios (como EBU R 128 s1) limitan el corto plazo máximo |
| **Rango de sonoridad** | LRA (EBU Tech 3342), en LU | Saber si el programa es demasiado dinámico para el medio de entrega |
| **Pico/sonoridad (PLR)** | True peak máx. menos la sonoridad del programa | Valorar la compresión y la dinámica |
| **Corto plazo (3 s)** | Valor actual de corto plazo | Seguir la sonoridad en tiempo real mientras mezcla |
| **Momentánea (400 ms)** | Valor momentáneo actual | Ver subidas rápidas de sonoridad |
| **Sonoridad deslizante (10 s)** | Sonoridad de los últimos 10 segundos | Tendencia reciente, más estable que el corto plazo |
| **Desviación del downmix** | Sonoridad del downmix estéreo (fuente multicanal) o mono (fuente estéreo) menos la fuente, en LU | Prever si el programa sonará más fuerte o más bajo en equipos estéreo o mono |
| **Ganancia hasta el objetivo** | Cuántos dB aplicar para que la sonoridad del programa llegue al objetivo | Corregir el nivel de un archivo: aplique esta ganancia y vuelva a medir |
| **Por encima / por debajo** | Cuántas veces el corto plazo superó el máximo de la norma o bajó de su mínimo. Muestra "-" en el lado cuyo límite la norma no define | Contar infracciones en normas que limitan el corto plazo |

**Predeterminadas:** Sonoridad del programa, True peak máx., Sonoridad máx., Rango de
sonoridad, PLR, Corto plazo.

### 9.2 Unidad y colores

- Los valores de sonoridad se muestran en **LUFS**, **LKFS** o **LU relativo al objetivo**,
  según **Ajustes > Medidores > Unidad de sonoridad**.
- El **marcador de color** junto a un valor indica la conformidad con la norma elegida
  ([sección 6.3](#63-colores-de-conformidad)).
- Una raya (—) indica que el valor todavía no existe, por ejemplo la integrada en los primeros
  segundos o antes de que el audio supere la puerta.

### 9.3 En modo archivo

- **Sin cursor (lecturas del archivo completo):** corto plazo, momentánea y deslizante
  muestran sus **máximos** en el archivo, y la desviación del downmix se calcula sobre el
  programa completo.
- **Con cursor (lecturas en el cursor):** los valores muestran el archivo desde el principio
  hasta el cursor, y la última lectura pasa a ser el **corto plazo en el cursor**
  ([sección 11.6](#116-reproducción-y-cursor)).

---

## 10. Medidores de pico, correlación e imagen estéreo

Están siempre visibles a la derecha de la visualización principal, en cualquier modo.

### 10.1 Medidores de pico

Una barra vertical segmentada por canal, que muestra el **true peak** de cada canal.

#### Elementos de los medidores de pico

| Elemento | Qué significa |
|---|---|
| **"dBTP"** (parte superior de la escala) | La unidad: decibelios de true peak |
| **Nombre del canal** (encima de cada barra) | L, R, C, LFE, Ls, Rs, etc., según la disposición |
| **Número encima de cada barra** | El **true peak máximo** de ese canal desde el último Reiniciar (en modo archivo, del archivo completo). Se vuelve rojo si superó el nivel de alerta |
| **Barra** | El true peak actual del canal. Sube al instante y baja a 20 dB por segundo |
| **Parte roja de la barra** | El tramo por encima del nivel de alerta |
| **Marca de retención** (línea clara encima de la barra) | El valor reciente más alto, fijo durante el tiempo de retención. Se vuelve roja si está por encima del nivel de alerta |
| **Línea roja horizontal** | El nivel de alerta |
| **Escala** | De +3 a -60 dBTP. No es lineal: de +3 a -30 dBTP ocupa el 78 % de la altura, para dar detalle en la zona que importa; de -30 a -60 dBTP queda comprimido en el 22 % inferior. 0 dBTP y el nivel de alerta siempre tienen marca; las demás marcas aparecen cuando hay espacio |

**Nivel de alerta:** es el mismo nivel del piloto Pico: el límite de true peak de la norma
(predeterminado), un nivel a su elección o desactivado. Cuando la opción está desactivada, o
cuando la norma no define un límite de true peak (como la Portaria 354), los medidores usan
-1 dBTP como referencia para la línea y el color rojo.

**En modo archivo:** detenido, cada barra muestra el true peak máximo del canal en todo el
archivo; durante la reproducción, sigue el audio que se reproduce.

#### Ajustes que afectan a los medidores de pico

| Ajuste | Efecto |
|---|---|
| **Norma** | El nivel de alerta, en el modo "Límite de la norma" |
| **Medidores > Lámpara "Pico" y marca en los medidores de pico** | **Límite de la norma**, **Nivel** (de -12 a 0 dBTP) o **Desactivado** |
| **Medidores > Medidores de pico: tiempo de retención** | **Desactivado**: la marca de retención sigue a la barra. **1 a 10 s**: la marca queda fija ese tiempo y después baja. **Hasta reiniciar**: la marca solo vuelve con el Reiniciar, mostrando el pico más alto desde el principio |
| **Analizadores > Medidores de pico: orden de los canales** | **ITU** (L R C LFE Ls Rs) o **Cine** (L C R Ls Rs LFE). Solo cambia el orden de las barras en pantalla |
| **Reiniciar** | Pone a cero barras, retenciones y máximos |

### 10.2 Correlación

Una barra horizontal de 21 segmentos, de **-1** (izquierda) a **+1** (derecha), con el centro
(**0**) siempre marcado en blanco.

| Elemento | Qué significa |
|---|---|
| **Segmentos encendidos en cian** | Correlación positiva: del centro hasta el valor, hacia la derecha |
| **Segmentos encendidos en naranja** | Correlación negativa: del centro hasta el valor, hacia la izquierda. Señal de un problema de fase |
| **Fila "L/R"** | Correlación entre los dos primeros canales (izquierdo y derecho) |
| **Fila "Ls/Rs"** | Solo en disposiciones surround: correlación entre los surround |

El valor se suaviza para que no tiemble. Lectura de los valores:

| Valor | Significado |
|---|---|
| **+1** | Izquierdo y derecho idénticos: señal mono |
| **Entre 0 y +1** | Estéreo normal. La mayoría de las mezclas quedan entre +0,3 y +0,9 |
| **Cerca de 0** | Estéreo muy abierto, poco en común entre los canales |
| **Negativo** | Inversión de fase: en mono, partes del sonido se anulan. Revise cables, micrófonos y efectos estéreo |

La correlación no tiene ajustes.

### 10.3 Imagen estéreo (Mid/Side)

Un semicírculo con una línea de base y las etiquetas **Izquierda** y **Derecha**. Dentro, un
triángulo muestra el equilibrio y la anchura del sonido:

| Elemento | Qué significa |
|---|---|
| **Inclinación del vértice del triángulo** | Hacia qué lado se inclina el sonido. Vértice en el centro: equilibrado. Vértice a la izquierda o a la derecha: ese lado es más fuerte |
| **Altura del triángulo** | La proporción de contenido mono (Mid). Triángulo alto: señal casi mono |
| **Anchura de la base** | La anchura estéreo. Base ancha y triángulo bajo: señal muy abierta |

El triángulo desaparece cuando no hay señal válida. Ayuda a notar una mezcla que se inclina
hacia un lado o que ha quedado demasiado estrecha. La imagen estéreo no tiene ajustes.

---

## 11. Modo archivo

Analiza archivos de audio y vídeo más rápido que el tiempo real, sin necesidad de
reproducirlos. Úselo para el control de calidad de másteres, episodios, anuncios y entregas.

![Modo archivo: lista de medios, radar, lecturas y línea de tiempo](images/es-ES/file.png)

### 11.1 Añadir archivos

- Haga clic en **+** (Añadir) o **arrastre archivos y carpetas** a la ventana. Una carpeta
  añade todos sus archivos, incluidos los de sus subcarpetas.
- Pase el ratón sobre un archivo para ver su ruta completa.

### 11.2 Estados de un archivo

| Estado | Significado |
|---|---|
| **Pendiente** | En la cola, esperando su turno |
| **Analizando** (con porcentaje) | Se está analizando |
| **Analizado** | Terminado; selecciónelo para ver los detalles |
| **Cancelado** | Usted detuvo el análisis |
| **Error** | No se pudo leer el archivo. Pase el ratón por encima para ver el motivo (formato no compatible, archivo dañado, sin audio) |

### 11.3 Botones de la lista

| Botón | Qué hace |
|---|---|
| **Añadir** (+) | Abre la ventana para elegir archivos |
| **Quitar** | Quita de la lista el archivo seleccionado (o tecla **Supr**). El archivo en el disco no se borra |
| **Analizar** | Un menú: analizar de nuevo el archivo seleccionado, analizar los que fallaron o se detuvieron, o analizar todos. También detiene los análisis en curso |
| **Pausa / Reanudar** | Los análisis en curso esperan donde están y no empieza ninguno nuevo. Útil para liberar el procesador un momento |
| **Vaciar** | Quita todos los archivos de la lista (pide confirmación; los análisis en curso se detienen) |

**Haga clic derecho** en un archivo (o en la parte vacía de la lista) para tener las mismas
acciones en un menú: añadir archivos, analizar (el seleccionado, los que fallaron o se
detuvieron, todos), pausar o reanudar, detener los análisis en curso, **mostrar en la
carpeta**, quitar y vaciar la lista.

### 11.4 Análisis simultáneos

Se analizan varios archivos a la vez: 2 por defecto, de 1 a 8 en
**Ajustes > General > Modo archivo: análisis simultáneos**. Más análisis terminan antes una
lista larga, pero usan más procesador, memoria y disco. En un portátil o durante una
grabación, mantenga 1 o 2.

### 11.5 Detalles del archivo

Al seleccionar un archivo analizado, la zona de la derecha muestra:

- **Cabecera:** formato (contenedor), códec, disposición de canales, frecuencia de muestreo,
  duración y avisos. Por ejemplo: archivo dañado, códec con objetos inmersivos, ADM renderizado
  o "Solo se miden los primeros 32 canales".
- **Pista de audio:** solo en archivos con varias pistas de audio
  ([sección 11.8](#118-formatos-y-pistas-de-audio)).
- **Exportar...:** guarda informes ([sección 11.7](#117-exportar)).
- **Visualización principal:** el radar muestra el archivo completo en una vuelta. Las demás
  visualizaciones también están disponibles.
- **Columna de lecturas:** las mismas que en el modo en directo, con el título "Lecturas del
  archivo completo" o "Lecturas en el cursor".
- **Medidores de pico, correlación e imagen estéreo**
  ([sección 10](#10-medidores-de-pico-correlación-e-imagen-estéreo)).
- **Línea de tiempo:**
  - en los vídeos, miniaturas de fotogramas; en los archivos solo de audio, una corchea y el
    formato;
  - la forma de onda;
  - las curvas de corto plazo (amarilla) y momentánea (azul);
  - la franja de tolerancia del objetivo;
  - los pasajes **por encima** (rojo) o **por debajo** (azul) de los límites de corto plazo de
    la norma;
  - mientras se analiza el archivo, la forma de onda y las curvas aparecen poco a poco y la
    parte aún no analizada aparece sombreada;
  - al pasar el ratón se ven el tiempo y los valores de ese punto.

### 11.6 Reproducción y cursor

- **Reproducir / pausar** reproduce el archivo seleccionado.
- **Detener** vuelve a los resultados del archivo completo.
- **Haga clic o arrastre en la línea de tiempo** para llevar el cursor a ese momento. La
  visualización principal y las lecturas muestran entonces el archivo **hasta el cursor**
  ("Lecturas en el cursor"). Así ve cómo estaba la medición en ese punto, como si hubiera medido
  en directo hasta allí. La última lectura pasa a ser el corto plazo en el cursor.
- El **altavoz** y el control deslizante junto a los botones de reproducción activan y
  desactivan la escucha y ajustan el volumen. En el modo archivo la escucha empieza activada;
  el volumen es el mismo que en el modo en directo.
- Los archivos multicanal se convierten a estéreo **solo para la escucha**; la medición no
  cambia.
- El espectro y el vectorscopio necesitan el propio audio, así que solo muestran el archivo
  durante la reproducción. Los medidores de pico, la correlación y la imagen estéreo siguen el
  audio que se reproduce.

### 11.7 Exportar

**Exportar...** (arriba a la derecha de los detalles, solo en archivos analizados) guarda:

| Formato | Contenido | Para qué sirve |
|---|---|---|
| **Informe (HTML)** | Formato del archivo, norma, cada lectura con su límite y veredicto, por encima / por debajo y el gráfico de sonoridad | Enviarlo al cliente o a la cadena, o adjuntarlo a la entrega. Se abre en el navegador; imprímalo en PDF desde allí si lo necesita. No se carga nada de internet |
| **Medición cada 100 ms (CSV)** | Momentánea, corto plazo, deslizante, true peak y desviación del downmix cada 100 ms | Hojas de cálculo, gráficos propios, otras herramientas |
| **Datos del análisis (JSON)** | Archivo, norma, lecturas, veredictos, por encima / por debajo y cada paso de 100 ms | Scripts, sistemas de gestión de medios, automatización |
| **Datos del análisis, solo el resumen (JSON)** | Lo mismo, sin los pasos de 100 ms | Cuando solo interesa el resultado |

En el JSON, las claves son identificadores fijos en inglés, los números usan punto decimal y
`null` significa "no disponible", para que scripts y otros programas puedan leerlo.

Los informes se guardan por defecto en `Documentos\LOUDNA`.

### 11.8 Formatos y pistas de audio

El programa lee casi cualquier contenedor y códec de audio o vídeo, por ejemplo WAV/BWF, AIFF,
FLAC, MP3, AAC, Opus, AC-3, E-AC-3, MP4, MOV, MKV, MXF y TS.

Si el archivo tiene **varias pistas de audio** (por ejemplo un MXF con versiones en varios
idiomas, o un MKV con doblaje), se mide la primera. Para medir otra, elíjala en el cuadro
**Pista de audio** de la esquina superior derecha de los detalles. En la línea de comandos, use
`--stream`.

### 11.9 Disposiciones y audio inmersivo

- **Disposiciones:** mono, estéreo, 5.1, 7.1, 7.1.4, 9.1.6 y otras de hasta 32 canales. El peso
  de cada canal sigue su posición, como exige BS.1770
  ([sección 2.9](#29-ponderación-de-canales-y-disposiciones)). En archivos con más de 32
  canales, solo se miden los 32 primeros y aparece un aviso.
- **Códecs con objetos** (E-AC-3 JOC, TrueHD, AC-4): se mide la base de canales decodificada y
  el programa muestra un aviso, porque los objetos solo los puede renderizar un decodificador
  propietario.
- **ADM BWF** (Wave/BW64 con los bloques `axml` y `chna`): los objetos y las bases de canales
  fijos se renderizan a una disposición de altavoces con el renderizador abierto ITU-R BS.2127
  y luego se miden.
  - La disposición se elige en **Ajustes > General > Archivos ADM: renderizar a**: 2.0, 5.1,
    5.1.4, **7.1.4** (predeterminada), 9.1.4 o 22.2. Elija la disposición de su entrega. 9.1.6
    no se ofrece porque no es una de las disposiciones de ITU-R BS.2051 que admite el
    renderizador.
  - Los detalles del archivo muestran "ADM renderizado a ..." con el número de pistas de objeto
    y de canal fijo.
  - Si los metadatos no se pueden renderizar, las pistas se miden como canales y un aviso
    explica el motivo.
  - El sonido difuso se renderiza sin filtros de decorrelación. Se conserva su energía, que es
    lo que importa para la sonoridad.
  - Los archivos comunes, basados en canales, no se ven afectados por esta opción.

---

## 12. Ajustes

Ábralos con el **engranaje** de la barra superior. La ventana tiene seis pestañas y se abre en
la última usada. Los cambios se aplican **al instante** en todas las ventanas abiertas,
incluidos los plug-ins del mismo ordenador.

**Restablecer valores predeterminados** (abajo a la izquierda) devuelve todas las opciones a
su valor predeterminado. Se conservan el idioma, el dispositivo de audio, la norma
personalizada y las normas guardadas.

![Ventana de ajustes, pestaña Medidores](images/es-ES/settings.png)

### 12.1 Pestaña General

| Opción | Valores (predeterminado en **negrita**) | Para qué sirve |
|---|---|---|
| **Idioma** | English, Português (Brasil), Español (España) (predeterminado: el idioma elegido en el instalador) | Idioma de la interfaz |
| **Entrada y salida de audio (modo en directo)** | Botón **Ajustes del dispositivo de audio...** | Elige interfaz, controlador (WASAPI, ASIO...), canales activos, frecuencia de muestreo y tamaño del búfer. Incluye dispositivos virtuales y de loopback. Solo en la aplicación; en el plug-in el audio procede de la pista del host |
| **Archivos ADM: renderizar a** | 2.0, 5.1, 5.1.4, **7.1.4**, 9.1.4, 22.2 | Disposición usada para renderizar archivos ADM antes de medirlos ([sección 11.9](#119-disposiciones-y-audio-inmersivo)). El **(?)** explica qué es ADM |
| **Registro de medición: una fila cada** | 100 ms, **1 s**, 10 s | Intervalo entre las filas del CSV que graba el botón Registro |
| **Carpeta del registro de medición** | **Elegir...** / **Predeterminada** / **Abrir** | Dónde guarda el botón Registro sus archivos CSV. Por defecto: `Documentos\LOUDNA\Logs` |
| **Modo archivo: análisis simultáneos** | 1 a 8 (**2**) | Cuántos archivos se analizan a la vez |
| **Icono en el área de notificación** | Mostrar (**desactivado**) | Icono junto al reloj. Solo en la aplicación ([sección 12.7](#127-área-de-notificación-y-segundo-plano)) |
| **Al cerrar la ventana** | Seguir en segundo plano (**desactivado**) | Cerrar la ventana solo la oculta y la medición sigue. Solo en la aplicación |
| **Registro de diagnóstico** | Botón **Abrir carpeta de registros** | Abre la carpeta del registro técnico, para adjuntarlo a un informe de problema |
| **Licencia y términos** | Botón | Muestra la licencia (GNU AGPL v3 o posterior) y los términos de uso |

### 12.2 Pestaña Medidores

| Opción | Valores (predeterminado en **negrita**) | Para qué sirve |
|---|---|---|
| **Unidad de sonoridad** | **LUFS**, LKFS, LU (relativo al objetivo) | LUFS y LKFS son la misma medida con nombres distintos (EBU e ITU/ATSC). Use el nombre que usa su norma. **LU** muestra todo respecto al objetivo: 0 LU = en el objetivo, práctico para ver de inmediato cuánto falta |
| **Radar: tiempo por vuelta** | 1 min, **5 min**, 15 min, 1 h, 4 h, 24 h | Cuánto tiempo cubre una vuelta del radar y cuánto tiempo muestra el historial de sonoridad en modo en directo. Corto para mezclar una canción; largo para seguir una programación completa |
| **Radar: LU entre anillos** | 3 a 12 LU (**6 LU**) | Escala del radar. 6 LU cubre de -36 a +12 LU; 3 LU amplía de -18 a +6 LU |
| **Radar: rango del dial momentáneo** | +9 LU, **+18 LU** | Nivel en la posición de las 3 del dial exterior. +9 LU amplía la escala para programas mantenidos cerca del objetivo |
| **Piloto "Alto": momentáneo por encima del objetivo en** | 2 a 15 LU (**8 LU**) | Cuánto tiene que superar la momentánea el objetivo para que se encienda el piloto Alto |
| **Lectura "Sonoridad máxima"** | **Corto plazo (S)**, Momentánea (M) | Qué máximo muestra la lectura "Sonoridad máx.". Use S para EBU R 128 s1 y M cuando la norma limite la momentánea |
| **Lámpara "Pico" y marca en los medidores de pico** | **Límite de la norma**, Nivel (-12 a 0 dBTP; predeterminado -1), Desactivado | Nivel de true peak que enciende el piloto Pico y aparece como línea roja en los medidores |
| **Retención de la lámpara "Pico"** | Mientras supere, 1, **2**, 5, 10 s, Hasta reiniciar | Cuánto tiempo queda encendido el piloto tras el último pico por encima del nivel. "Hasta reiniciar" garantiza que no se pierda ningún aviso |
| **Medidores de pico: tiempo de retención** | Desactivado, 1, **2**, 3, 5, 10 s, Hasta reiniciar | Cuánto tiempo queda fija la marca de pico de cada canal |
| **Límites de corto plazo en los gráficos** | Mostrar (**activado**) | Líneas discontinuas en el máximo y el mínimo de corto plazo de la norma y pasajes marcados en la línea de tiempo |

### 12.3 Pestaña Lecturas

| Opción | Para qué sirve |
|---|---|
| **Lectura 1** a **Lectura 6** | Qué valor aparece en cada posición de la columna de lecturas, de arriba abajo, en los modos en directo y archivo. Cada posición puede mostrar cualquier lectura de la [sección 9.1](#91-lecturas-disponibles) o quedar vacía |
| **Restaurar las lecturas predeterminadas** | Vuelve a: Sonoridad del programa, True peak máx., Sonoridad máx., Rango de sonoridad, PLR, Corto plazo |

Esta pestaña **no cambia la medición**: LOUDNA calcula todos los valores en todo momento. Solo
elige cuáles seis aparecen en pantalla.

**Ejemplos:**

- **Masterización para streaming:** cambie el PLR por **Ganancia hasta el objetivo** para ver
  cuántos dB faltan para llegar al objetivo.
- **Directo / radiodifusión:** use **Momentánea**, **Sonoridad deslizante (10 s)** y
  **Por encima / por debajo**.
- **Mezcla surround:** incluya **Desviación del downmix**.

### 12.4 Pestaña Norma personalizada

Define la norma **Personalizado**, para especificaciones que no están en la lista. Para usarla,
elija **Personalizado** en la lista de normas de la ventana principal.

| Opción | Valores | Para qué sirve |
|---|---|---|
| **Objetivo (sonoridad del programa)** | -40 a -5 LUFS | La sonoridad integrada esperada |
| **Tolerancia por encima del objetivo** | 0 a 5 LU | Cuánto puede superar la integrada el objetivo |
| **Tolerancia por debajo del objetivo** | 0 a 5 LU | Cuánto puede quedar la integrada por debajo del objetivo |
| **True peak máximo** | -12 a 0 dBTP (opcional) | Límite de pico |
| **Rango de sonoridad máximo** | 1 a 30 LU (opcional) | Límite de LRA |
| **Máximo de corto plazo (por encima)** | -40 a 0 LUFS (opcional) | Límite superior de corto plazo; cada vez que se supera cuenta en "Por encima" |
| **Mínimo de corto plazo (por debajo)** | -60 a -5 LUFS (opcional) | Límite inferior de corto plazo; cada caída cuenta en "Por debajo" |
| **Sonoridad momentánea máxima** | -40 a 0 LUFS (opcional) | Límite de momentánea |

Los límites opcionales tienen una casilla **Verificar**: si está desmarcada, ese límite no se
comprueba.

**Normas guardadas:** guarde varias normas propias, por ejemplo una por cliente. El botón
**Acciones...** ofrece:

| Acción | Qué hace |
|---|---|
| **Cargar en el editor** | Copia la norma guardada elegida en el editor (y en "Personalizado") |
| **Guardar el editor como...** | Guarda los valores del editor con un nombre |
| **Cambiar nombre...** | Cambia el nombre de la norma guardada |
| **Eliminar** | Borra la norma guardada |
| **Importar...** | Lee normas de un archivo JSON |
| **Exportar...** | Guarda la norma elegida en un archivo JSON, para compartirla con colegas |

Las normas guardadas aparecen en la lista de normas de la ventana principal.

### 12.5 Pestaña Downmix

Define cómo se calcula la **desviación del downmix** ([sección 2.10](#210-downmix)).

| Opción | Valores (predeterminado en **negrita**) | Para qué sirve |
|---|---|---|
| **Ganancia del canal central** | -12 a 0 dB (**-3 dB**) | Ganancia del canal C en el downmix estéreo |
| **Ganancia de los canales surround** | -12 a 0 dB (**-3 dB**) | Ganancia de los surround en el downmix estéreo |
| **Estéreo a mono** | **-3 dB por canal (sonoridad igual)**, Suma simple (L + R) | Cómo se convierte el estéreo en mono. Con -3 dB por canal, un programa con izquierdo y derecho idénticos lee 0 LU. La suma simple imita a un receptor mono sencillo (canales idénticos leen +3 LU) |

Los valores predeterminados son los coeficientes de ITU-R BS.775. El LFE no se usa en el
downmix.

**Cómo interpretar la desviación:** cerca de 0 LU, el programa suena igual en estéreo o en
mono. Una desviación grande (por ejemplo -3 LU) indica que quien lo escuche en estéreo o en mono
lo oirá más bajo, normalmente por un problema de fase o por depender demasiado de los surround.

**Archivos:** después de cambiar esta pestaña, analice de nuevo los archivos para actualizar
la desviación.

### 12.6 Pestaña Analizadores

| Opción | Valores (predeterminado en **negrita**) | Para qué sirve |
|---|---|---|
| **Espectro: bandas** | **31 bandas (1/3 de octava)**, 10 bandas (octava) | Resolución del espectro. 31 bandas para el detalle; 10 bandas para una visión general |
| **Espectro: respuesta** | Lento (1 s), **Rápido (125 ms)**, Impulso (subida 35 ms, caída 1,5 s) | Velocidad con la que suben y bajan las barras. Lento muestra el equilibrio tonal medio; impulso permite ver los transitorios |
| **Espectro: parte superior de la escala** | Auto o manual de -24 a 0 dB (**0 dB, manual**) | Nivel de la parte superior del gráfico. Auto sigue a la banda más alta |
| **Espectro: rango** | 48, 60, 72, **84**, 96 dB | Cuántos dB cubre el gráfico por debajo de la parte superior |
| **Espectro: retención de pico** | Mostrar (**activado**) | Marca el nivel reciente más alto de cada banda |
| **Vectorscopio: escala** | Escala fija (-24 a 0 dBFS), Ganancia automática (lenta), **Ganancia automática (rápida)** | Escala fija: el borde del círculo es el nivel elegido. La ganancia automática amplía los programas bajos para que la imagen siempre llene el vectorscopio |
| **Medidores de pico: orden de los canales** | **ITU (L R C LFE Ls Rs)**, Cine (L C R Ls Rs LFE) | Orden de los canales en los medidores de pico. La medición es la misma |

### 12.7 Área de notificación y segundo plano

Solo en la aplicación, en **Ajustes > General**:

- **Icono en el área de notificación:** un icono junto al reloj. Haga clic para mostrar la
  ventana; clic derecho para el menú (mostrar LOUDNA, salir).
- **Al cerrar la ventana: seguir en segundo plano:** cerrar la ventana solo la oculta. La
  medición en directo, el registro de medición y los análisis de archivos siguen. Vuelva a
  mostrar la ventana desde el icono y elija **Salir** en su menú para cerrar LOUDNA. Esta
  opción activa el icono, porque es el camino de vuelta a la ventana.

Las dos están desactivadas por defecto: cerrar la ventana cierra la aplicación.

**Para qué sirve:** dejar LOUDNA grabando el registro de una retransmisión todo el día sin
ocupar espacio en la pantalla.

---

## 13. Plug-in VST3

- Inserte el plug-in en el **bus máster** o en la pista que quiera medir. El plug-in **no
  modifica el audio**.
- La entrada es siempre la pista o el bus del host; no hay modo archivo ni lista de entradas.
- La norma elegida se guarda con el proyecto.
- Los ajustes (pestaña Medidores, Lecturas, etc.) se comparten entre la aplicación y todos los
  plug-ins del ordenador.
- **VST2** no se ofrece, porque su SDK ya no se licencia a nuevos desarrolladores.

Opciones de la barra inferior, guardadas con el proyecto:

| Opción | Qué hace | Cuándo usarla |
|---|---|---|
| **Seguir transporte** | Mide solo mientras el host reproduce; la medición se pausa cuando se detiene | Para que las pausas entre una escucha y otra no entren en la medición |
| **Reiniciar al reproducir** | Empieza una nueva medición cada vez que el host empieza a reproducir | Para medir siempre desde el punto de reproducción, por ejemplo desde el comienzo de una canción o de una escena |

La barra de estado muestra el transporte del host ("reproduciendo" / "detenido").

**Consejo:** para medir la canción completa con precisión, active las dos opciones, coloque el
cursor al principio y reproduzca hasta el final. O exporte el archivo y analícelo en modo
archivo, que es más rápido que el tiempo real.

---

## 14. OBS Studio

OBS Studio no entrega el audio de un plug-in VST2/VST3 a otro programa, por eso LOUDNA incluye
un **filtro nativo de OBS** (Windows, OBS 33 o posterior, 64 bits):

1. Instálelo con el instalador (componente **Filtro de OBS Studio**) o copie `loudna-obs.dll`
   en `C:\ProgramData\obs-studio\plugins\loudna-obs\bin\64bit\`.
2. Reinicie OBS. En la fuente de audio que quiera medir (o en una fuente que lleve la mezcla
   del programa), abra **Filtros** y añada **LOUDNA**. El filtro no modifica el audio.
3. En la aplicación LOUDNA, en modo **EN DIRECTO**, elija **OBS: <nombre de la fuente>** en la
   lista de entradas. Elija un dispositivo de audio para volver a la tarjeta de sonido.

La barra de estado muestra "OBS: <fuente> (recibiendo audio)" y cuenta los cortes de audio. Si
se cierra OBS o se quita el filtro, el medidor espera y se reconecta por el nombre de la
fuente.

El audio circula solo dentro del ordenador, por memoria compartida; no se envía nada por la
red. Se pueden ofrecer hasta ocho fuentes con el filtro a la vez.

**Para streamers:** elija la norma **YouTube** (o **Streaming - voz / pódcast** para contenido
hablado) y siga el corto plazo durante el directo. Manténgalo cerca del objetivo y el true peak
por debajo del límite.

---

## 15. Línea de comandos

`loudna-analyze` mide archivos sin abrir la interfaz, para lotes de archivos y para scripts.

### 15.1 Uso

```text
loudna-analyze [--standard <id>] [--json] [--stream <n>] [--adm-layout <id>]
               [--ffmpeg <carpeta> | --no-ffmpeg] <archivo> [<archivo> ...]
loudna-analyze --list-standards
```

| Opción | Qué hace |
|---|---|
| `--standard <id>` | Compara con una norma y muestra el resultado. Sin esta opción, solo se muestran los valores |
| `--list-standards` | Lista los identificadores de las normas (`ebu-r128`, `atsc-a85`, `br-portaria-354`, `spotify`...). La tabla completa está en [STANDARDS.md](STANDARDS.md) |
| `--json` | Salida en JSON en lugar de texto |
| `--stream <n>` | Elige la pista de audio del archivo (0 = la primera) |
| `--adm-layout <id>` | Disposición de renderizado de archivos ADM: `0+2+0` (2.0), `0+5+0` (5.1), `4+5+0` (5.1.4), `4+7+0` (7.1.4, predeterminada), `4+9+0` (9.1.4) o `9+10+3` (22.2) |
| `--ffmpeg <carpeta>` | Carpeta del FFmpeg usado para decodificar vídeo y códecs, si no es la predeterminada |
| `--no-ffmpeg` | Usa solo los decodificadores integrados (WAV, AIFF, FLAC, Ogg y MP3) |
| `--help` | Muestra la ayuda |

### 15.2 Ejemplos

```text
loudna-analyze --standard ebu-r128 programa.wav
loudna-analyze --json --standard br-portaria-354 *.mxf
loudna-analyze --stream 1 pelicula.mkv
loudna-analyze --adm-layout 9+10+3 master_atmos_adm.wav
loudna-analyze --list-standards
```

### 15.3 Salida

En texto, cada archivo muestra el formato, el códec, la frecuencia de muestreo, la
disposición, la duración y:

```text
  Integrated      -23.1 LUFS
  Loudness range  7.4 LU
  True peak       -1.8 dBTP
  Sample peak     -2.0 dBFS
  Max momentary   -15.2 LUFS
  Max short-term  -18.9 LUFS
  EBU R 128: pass (integrated pass, true peak pass, LRA n/a)
```

Con `--json`, la salida es una lista con un objeto por archivo, con las claves
`integratedLufs`, `loudnessRangeLu`, `truePeakDbtp`, `samplePeakDbfs`, `maxMomentaryLufs`,
`maxShortTermLufs`, el formato y, con `--standard`, un objeto `compliance` con el resultado de
cada comprobación (`pass`, `near-limit`, `fail` o `n/a`).

### 15.4 Códigos de salida

| Código | Significado |
|---|---|
| `0` | Medido y conforme |
| `1` | No conforme |
| `2` | No se pudo medir (archivo no encontrado, formato no compatible, norma o disposición desconocida) |

Los códigos permiten usar el analizador en scripts de control de calidad, por ejemplo para
rechazar automáticamente los archivos no conformes.

---

## 16. Flujos de trabajo recomendados

### Masterización de música para streaming

1. Norma **Streaming - música** (o la de la plataforma principal: **Spotify**,
   **Apple Music**...).
2. Lecturas sugeridas: Sonoridad del programa, True peak máx., Rango de sonoridad, PLR,
   Ganancia hasta el objetivo, Corto plazo.
3. Mida la canción completa: en el plug-in con **Reiniciar al reproducir**, o exporte y analice
   en modo archivo.
4. Mantenga el true peak por debajo de -1 dBTP (-2 dBTP si el máster es más fuerte que
   -14 LUFS), para que no distorsione al codificarse.
5. Masterizar muy por encima del objetivo no hace que la canción suene más fuerte en la
   plataforma, porque la normalización baja el volumen. Use el PLR para valorar cuánta dinámica
   está sacrificando.

### Pódcast y contenido hablado

1. Norma **Apple Podcasts** o **Streaming - voz / pódcast** (-16 LUFS).
2. Durante la grabación, siga el corto plazo; en la edición, analice el episodio final en modo
   archivo.
3. Use **Ganancia hasta el objetivo** para saber cuánto ajustar el nivel del episodio completo.

### Televisión y radiodifusión

1. La norma de la cadena: **EBU R 128**, **Brasil - Portaria MC 354/2012**, **ATSC A/85**...
2. Para anuncios: **EBU R 128 s1** o **Brasil - anuncios de TV**. Ponga **Sonoridad máx. (S)**
   y **Por encima / por debajo** en las lecturas.
3. Exporte el **informe HTML** y adjúntelo a la entrega.
4. En antena, use el radar con 15 min o 1 h por vuelta y active el **Registro** como
   justificante.

### Posproducción de cine y streaming de vídeo

1. Norma **Netflix**, **HBO Max** o **Prime Video**, teniendo en cuenta la observación sobre la
   puerta de diálogo de Netflix.
2. En mezclas surround o inmersivas, siga la **Desviación del downmix**.
3. Para ADM, elija la disposición de renderizado de la entrega en **Ajustes > General**.

### Retransmisión en directo (OBS)

1. Instale el filtro de OBS y elija **OBS: <fuente>** como entrada.
2. Norma **YouTube** o **Streaming - voz / pódcast**.
3. Piloto **Pico** con retención **Hasta reiniciar**, para no perder ningún aviso durante el
   directo.

### Control de calidad por lotes

1. Arrastre la carpeta completa al modo archivo, o use
   `loudna-analyze --json --standard <id> *.wav` en un script.
2. Ordene por resultado y corrija los archivos marcados como **No conforme**.

---

## 17. Solución de problemas

| Problema | Qué hacer |
|---|---|
| **Sin señal / "Esperando audio"** | Revise el dispositivo de entrada y los canales activos en **Ajustes > General > Ajustes del dispositivo de audio...** |
| **El loopback muestra "silencio"** | El sonido va a otra salida. Revise la salida del programa que reproduce o elija **Loopback: salida predeterminada** |
| **Los demás programas se quedaron sin sonido** | LOUDNA está usando ASIO o WASAPI exclusivo. Elija un dispositivo Windows Audio (compartido) |
| **Los "Cortes de audio" aumentan** | Aumente el búfer en los ajustes del dispositivo o cierre los programas que usan la misma interfaz |
| **La integrada aparece como una raya** | Todavía no hay suficiente audio por encima de la puerta (-70 LUFS). Reproduzca unos segundos de audio |
| **Valores distintos de otro medidor** | Compruebe que los dos midieron el mismo pasaje (el mismo Reiniciar), la misma unidad y el mismo tipo de pico (true peak o pico de muestra). Los medidores con puerta de diálogo dan valores distintos |
| **Espectro o vectorscopio vacío en modo archivo** | Pulse reproducir: necesitan el audio sonando |
| **Archivo con "Error"** | Pase el ratón por encima para ver el motivo. El archivo puede estar dañado o usar un formato no compatible |
| **"Falta el soporte de vídeo y códecs"** | Falta una parte de la instalación. Reinstale el programa |
| **La desviación del downmix no cambió tras ajustar el downmix** | Analice de nuevo los archivos |
| **El plug-in no aparece en el host** | Compruebe que el host busca plug-ins en la carpeta VST3 común del sistema y haga que vuelva a buscar |
| **La fuente de OBS no aparece** | Compruebe que añadió el filtro LOUDNA a la fuente, que reinició OBS tras la instalación y que es OBS 33 o posterior, de 64 bits |

**Registro técnico:** está en `%APPDATA%\LOUDNA\logs` (botón **Abrir carpeta de registros** en
**Ajustes > General**). Los archivos de más de 30 días se borran automáticamente. No contiene
datos personales ni audio. Para informar de un problema, adjunte el registro al abrir una
*issue* en el repositorio.

---

## 18. Archivos y carpetas del programa

| Carpeta | Contenido |
|---|---|
| `%APPDATA%\LOUDNA` | Ajustes, normas guardadas |
| `%APPDATA%\LOUDNA\logs` | Registro técnico (diagnóstico) |
| `Documentos\LOUDNA` | Informes exportados (predeterminado) |
| `Documentos\LOUDNA\Logs` | Registros de medición `live-*.csv` (predeterminado) |
| `C:\ProgramData\obs-studio\plugins\loudna-obs\` | Filtro de OBS Studio |

---

## 19. Privacidad

El programa no recopila, no guarda y no transmite ninguna información sobre el usuario, y no
realiza conexiones de red. Las preferencias y los registros se quedan solo en su ordenador.
Consulte los [términos de uso](../legal/TERMS_OF_USE.es.md).

---

## 20. Glosario

| Término | Definición |
|---|---|
| **ADM** | *Audio Definition Model* (ITU-R BS.2076). Metadatos que describen audio inmersivo (objetos y canales) dentro de archivos BWF/WAV |
| **ASIO** | Controlador de audio de baja latencia, habitual en interfaces profesionales |
| **BS.1770** | Recomendación de la ITU que define cómo medir la sonoridad y el true peak. LOUDNA sigue la revisión 5 |
| **Corte de audio (dropout)** | Interrupción del audio porque el búfer no se llenó a tiempo |
| **Corto plazo (S)** | Sonoridad de los últimos 3 segundos |
| **dBFS** | Decibelios relativos al fondo de escala digital (0 dBFS es el máximo) |
| **dBTP** | Decibelios de true peak |
| **Downmix** | Suma de canales en una disposición menor (5.1 a estéreo, estéreo a mono) |
| **EBU R 128** | Recomendación europea de sonoridad para radiodifusión: -23 LUFS |
| **Integrada (I)** | Sonoridad del programa completo, con gating |
| **LFE** | Canal de efectos de baja frecuencia (subwoofer); no entra en la medición |
| **LKFS** | Lo mismo que LUFS, denominación de la ITU y la ATSC |
| **Loopback** | Captura de lo que reproduce una salida de audio |
| **LRA** | *Loudness Range*: variación de sonoridad del programa, en LU |
| **LU** | Unidad de diferencia de sonoridad (1 LU = 1 dB) |
| **LUFS** | Unidad de sonoridad relativa al fondo de escala |
| **Momentánea (M)** | Sonoridad de los últimos 400 ms |
| **Normalización** | Ajuste automático del volumen que hacen las plataformas para que todas las pistas tengan la misma sonoridad |
| **Objetivo** | Sonoridad integrada que pide la norma |
| **Pico de muestra** | Valor de muestra más alto, sin sobremuestreo |
| **PLR** | *Peak to Loudness Ratio*: true peak máximo menos la integrada |
| **Ponderación K** | Filtro que imita la sensibilidad del oído, usado en BS.1770 |
| **Puerta (gate)** | Umbral por debajo del cual los bloques de audio no entran en la integrada ni en el LRA |
| **True peak** | Pico real de la señal reconstruida, incluidos los picos entre muestras |
| **VST3** | Formato de plug-in de audio que usan las DAW y los editores |
| **WASAPI** | Sistema de audio nativo de Windows (Windows Audio) |
