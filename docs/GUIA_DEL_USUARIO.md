# Guía del usuario

[English](USER_GUIDE.md) · [Português](GUIA_DO_USUARIO.md) · **Español**

LOUDNA mide la sonoridad (loudness) y el true peak según ITU-R BS.1770-5 y EBU R 128.
Funciona como aplicación independiente y como plug-in VST3 en estaciones de trabajo de audio,
editores de vídeo y programas de streaming.

## 1. Instalación

1. Ejecute el instalador y elija el idioma. La aplicación usará el mismo idioma.
2. Lea y acepte los términos de uso.
3. Elija los componentes: aplicación, plug-in VST3 y analizador de línea de comandos.
4. Confirme las carpetas. Por defecto se usan la carpeta de programas y la carpeta VST3 común
   del sistema.

Los archivos de vídeo y los códecs de audio más comunes funcionan tras la instalación: no
hace falta instalar nada más.

**Desinstalar:** en Configuración de Windows > Aplicaciones. Después de quitar el programa,
el desinstalador pregunta si también quiere borrar (no hay nada marcado):
- **ajustes, normas guardadas y registro de diagnóstico** (`%APPDATA%\LOUDNA`);
- **archivos generados**: registros de medición e informes guardados en la carpeta
  predeterminada (`Documentos\LOUDNA`). Si eligió otra carpeta para los registros,
  solo se borran los archivos `live-*.csv` de esa carpeta.

## 2. Ventana principal

![Modo en directo: radar de sonoridad, lecturas y medidores de true peak](images/es-ES/live.png)

| Zona | Contenido |
|---|---|
| Barra superior | Modos **EN DIRECTO** y **ARCHIVO** (solo en la aplicación), visualización principal, entrada (aplicación, modo en directo), norma de entrega y botón de ajustes (engranaje: el único botón de ajustes, con todas las opciones) |
| Centro | Vista del modo actual |
| Barra inferior | Pausa y Reiniciar (modo en directo), estado del audio, objetivo de la norma, monitor (altavoz y volumen) y resultado (Conforme / Cerca del límite / No conforme) |

### Elegir la norma

![Lista de normas de entrega, agrupada por categoría, con barra de desplazamiento](images/es-ES/standards.png)

La lista agrupa los preajustes por categoría: radiodifusión, streaming, plataformas de
streaming (audio: Spotify, Apple Music, Apple Podcasts, YouTube Music, Deezer, TIDAL, Amazon
Music; vídeo: YouTube, Netflix, Prime Video, HBO Max, Vimeo), música y cine. Pase el ratón
sobre la lista para ver de dónde vienen los valores del preajuste elegido (especificación
oficial o nivel ampliamente difundido). La norma
define el objetivo, las tolerancias y el límite de true peak, que determinan los colores del
radar y de las lecturas. Los valores de cada preajuste y sus fuentes están en
[STANDARDS.md](STANDARDS.md).

**Personalizado** (último elemento de la lista) es su propia norma: defina el objetivo,
las tolerancias y los límites opcionales (true peak, rango de sonoridad, máximo y mínimo de
corto plazo, máximo momentáneo) en **Ajustes > Norma personalizada**.

## 3. Modo en directo

Mide en tiempo real la entrada de audio.

- **Aplicación:** elija la entrada en la lista de entradas de la barra superior. Muestra todos
  los dispositivos de audio encontrados en el ordenador, agrupados por tipo de controlador: en
  Windows, Windows Audio (WASAPI), DirectSound y ASIO. Aparece cada controlador ASIO instalado
  en el sistema (el de su interfaz de audio, un controlador ASIO genérico, etc.), sin ninguna
  configuración adicional. La lista se lee de nuevo cada vez que se abre, así que también
  aparece un dispositivo o controlador instalado o conectado con el programa abierto. Las
  fuentes de OBS Studio que tienen el filtro LOUDNA aparecen como "OBS: nombre" (vea
  la sección 7). La frecuencia de muestreo, el búfer y el dispositivo de salida están en
  *Ajustes → Ajustes del dispositivo de audio*.
- **Loopback (aplicación, Windows):** los elementos "Loopback: ..." miden lo que reproduce un
  dispositivo de salida: un navegador, un reproductor, una aplicación de streaming o de
  reuniones, o la mezcla completa del sistema. No necesita cable virtual. "Loopback: salida
  predeterminada" sigue a la salida predeterminada cuando la cambia en Windows. Cuando no se
  reproduce nada se mide silencio, así que el tiempo de medición sigue corriendo; tras 3 s de
  silencio la barra de estado lo indica (compruebe que el sonido va a la salida elegida). Un
  controlador ASIO (incluido ASIO4ALL) o el modo exclusivo de WASAPI quitan la tarjeta de
  sonido a Windows y silencian los demás programas; por eso, al elegir una entrada loopback,
  el dispositivo de la propia aplicación vuelve a Windows Audio compartido.

- **Monitor (aplicación):** el botón de altavoz de la barra inferior envía la entrada al
  dispositivo de salida para escucharla; el control deslizante ajusta el volumen. Está
  apagado al iniciar el programa, para evitar realimentación. (Con una entrada loopback ya
  oye la propia salida; deje el monitor apagado.)
- **Plug-in:** la entrada es la pista o el bus donde se insertó el plug-in. El audio pasa sin
  ninguna modificación.

### Visualización principal

| Historial | Espectro |
|---|---|
| ![Historial](images/es-ES/history.png) | ![Espectro](images/es-ES/spectrum.png) |

El cuadro junto a los botones de modo elige lo que muestra la zona más grande de la ventana.
La elección se guarda y se usa en el modo en directo y en el modo archivo.

| Visualización | Contenido |
|---|---|
| Radar | Sonoridad de corto plazo en un historial circular, sonoridad momentánea en el anillo exterior |
| Historial de sonoridad | Sonoridad de corto plazo (trazo grueso) y momentánea (trazo fino) a lo largo del tiempo, objetivo, franja de tolerancia y sonoridad integrada |
| Barras | Sonoridad momentánea, de corto plazo e integrada, rango de sonoridad y true peak máximo en barras |
| Distribución de sonoridad | Proporción del tiempo en cada nivel de corto plazo, rango de sonoridad (P10 a P95) y tiempo dentro de la tolerancia |
| Analizador de espectro | Analizador en tiempo real en 31 (1/3 de octava) o 10 (octava) bandas de 20 Hz a 20 kHz, con respuesta lenta / rápida / impulso, retención de pico opcional y escala manual o automática (Ajustes > Analizadores). Pase el ratón sobre una banda para leer la frecuencia y el nivel |
| Vectorscopio | Imagen estéreo: mono en el eje vertical, fuera de fase en el eje horizontal. Escala fija (0 a -24 dBFS) o ganancia automática, lenta o rápida |

Las lecturas, los medidores de pico, la correlación y la imagen estéreo siguen visibles con
todas las visualizaciones.

### Radar

- Cada vuelta cubre el tiempo elegido en los ajustes, de 1 min a 24 h.
- La distancia al centro es la sonoridad de corto plazo (3 s) respecto al objetivo. Los colores
  indican la franja:
  - azul: muy por debajo del objetivo;
  - verde azulado: por debajo;
  - verde: en el objetivo;
  - amarillo: por encima;
  - rojo: muy por encima.
- Los anillos están a 6 LU entre sí por defecto (6 anillos por debajo del objetivo y 2 por
  encima). **Ajustes > Medidores > Radar: LU entre anillos** cambia la separación de 3 a 12 LU
  (3 LU amplía de -18 a +6 LU).
- El anillo exterior muestra la sonoridad momentánea (400 ms). El objetivo está a las 12 y
  +18 LU a las 3; elija **+9 LU** en los ajustes para una escala más fina.
- Anillos discontinuos: máximo (rojo) y mínimo (azul) de corto plazo de la norma, cuando los
  define.
- Piloto **Pico**: el true peak superó el nivel de alerta (el límite de la norma por defecto,
  o un nivel a su elección) y queda encendido durante el tiempo de retención de los ajustes.
- Piloto **Alto**: la sonoridad momentánea superó el objetivo en el valor fijado en los
  ajustes (8 LU por defecto).

### Lecturas

La columna muestra seis valores, elegidos y ordenados en **Ajustes > Lecturas**.
Disponibles:

| Lectura | Significado |
|---|---|
| Sonoridad del programa | Sonoridad integrada con gating desde el último reinicio |
| True peak máx. | Pico real más alto entre muestras (dBTP), con sobremuestreo |
| Sonoridad máx. (S o M) | Valor de corto plazo o momentáneo más alto (elección en Ajustes > Medidores) |
| Rango de sonoridad | LRA (EBU Tech 3342), en LU |
| Pico/sonoridad (PLR) | True peak máx. menos la sonoridad del programa |
| Corto plazo (3 s) | Valor actual de corto plazo |
| Momentánea (400 ms) | Valor momentáneo actual |
| Sonoridad deslizante (10 s) | Sonoridad de los últimos 10 segundos |
| Desviación del downmix | Sonoridad del downmix estéreo (multicanal) o mono (estéreo) menos la fuente, en LU |
| Ganancia hasta el objetivo | Ganancia que lleva la sonoridad del programa al objetivo (dB) |
| Por encima / por debajo | Veces que el corto plazo superó el máximo de la norma / bajó del mínimo |

Los valores de sonoridad se muestran en LUFS, LKFS (la misma magnitud, denominación de la ITU)
o LU relativos al objetivo (**Ajustes > Medidores > Unidad de sonoridad**). El marcador de
color junto a un valor indica la conformidad con la norma elegida. En modo archivo sin cursor,
corto plazo, momentánea y deslizante muestran sus máximos y la desviación del downmix se
calcula sobre todo el programa. La línea de tiempo del archivo resalta las partes por encima
(rojo) o por debajo (azul) de los límites de corto plazo.

### Medidores de pico, correlación e imagen estéreo

- **Medidores de pico:** una barra segmentada por canal muestra el true peak, con retención
  de pico (tiempo de retención en Ajustes > Medidores). Los canales siguen el orden ITU
  (L R C LFE Ls Rs) o el orden de cine (L C R Ls Rs LFE), elegido en Ajustes > Analizadores. La línea roja marca el nivel de alerta
  (el límite de la norma por defecto).
- **Correlación:** +1 indica una señal mono, 0 una señal muy abierta y los valores negativos
  un problema de fase. Se calcula entre los dos primeros canales; en disposiciones surround
  aparece también una fila **Ls/Rs** para el par surround.
- **Imagen estéreo:** el triángulo se inclina hacia el lado más fuerte. Un triángulo alto
  indica una señal mono y uno bajo una señal abierta.

### Pausa y Reiniciar

- **Pausa** detiene la medición y conserva los resultados.
- **Reiniciar** lo borra todo y vuelve a empezar. Reinicie al comienzo de cada programa.

**Registro** guarda las lecturas en un archivo CSV mientras está activado (carpeta elegida en
Ajustes > General; por defecto Documentos\LOUDNA\Logs): una fila cada 100 ms, 1 s o 10 s (Ajustes > General) con hora, momentánea,
corto plazo, integrada, rango de sonoridad, true peak máx., sonoridad deslizante, desviación
del downmix, por encima y por debajo. La ayuda del botón muestra el archivo que se escribe.

La barra inferior también cuenta los **cortes de audio**, los fallos del búfer de audio que informa el
dispositivo. Si el número aumenta, use un búfer mayor.

## 4. Modo archivo

Analiza archivos de audio y vídeo más rápido que el tiempo real.

1. Pulse **+** (Añadir) o arrastre archivos y carpetas a la ventana.
2. Cada archivo pasa por estos estados:
   - **Pendiente**: se acaba de añadir a la lista;
   - **Analizando**: se muestra con un porcentaje;
   - **Analizado** o **Error**: el análisis ha terminado.
3. Seleccione un archivo para ver los detalles.

![Modo archivo: lista de medios, radar, lecturas y línea de tiempo](images/es-ES/file.png)

Botones de la lista:
- **Añadir**;
- **Quitar** el archivo seleccionado (o pulsar Supr);
- **Analizar**: el archivo seleccionado de nuevo, los que fallaron o se detuvieron, o todos;
  también detiene los análisis en curso;
- **Pausa / Reanudar**: los análisis en curso esperan donde están y no empieza ninguno nuevo;
- **Vaciar** la lista (pide confirmación).

**Haga clic derecho** en un archivo (o en la parte vacía de la lista) para tener las mismas
acciones en un menú: añadir archivos, analizar (el archivo seleccionado, los que fallaron
o se detuvieron, todos), pausar o reanudar, detener los análisis en curso, mostrar el
archivo en su carpeta, quitarlo y vaciar la lista.

Se analizan varios archivos a la vez: 2 por defecto, de 1 a 8 en **Ajustes > General > Modo
archivo: análisis simultáneos**. En un portátil o durante una grabación, mantenga 1 o 2.
Pase el ratón sobre un archivo para ver la ruta completa.

### Detalles del archivo

- **Cabecera:** formato, códec, disposición de canales, frecuencia de
  muestreo, duración y avisos.
- **Radar:** el archivo entero en una sola vuelta, con las mismas lecturas que el modo en
  directo.
- **Pico, correlación e imagen estéreo:** detenido, los medidores de pico muestran el true
  peak máximo de cada canal en todo el archivo; durante la reproducción, los medidores de
  pico, la correlación y la imagen estéreo siguen el audio que se reproduce (estéreo).
- **Línea de tiempo:**
  - los vídeos muestran miniaturas de fotogramas;
  - los archivos solo de audio muestran una corchea y el formato del archivo;
  - la forma de onda, la curva de corto plazo (amarilla) y la momentánea (azul) se dibujan
    sobre la franja de tolerancia del objetivo;
  - la forma de onda y las curvas aparecen mientras se analiza el archivo; la parte aún no
    analizada aparece sombreada;
  - al pasar el ratón se ven el tiempo y los valores de ese punto.

### Exportar

**Exportar...** (arriba a la derecha de los detalles, archivos analizados) guarda:

- un **informe** (HTML): formato, norma, cada lectura con su límite y veredicto, por encima /
  por debajo y el gráfico de sonoridad. Se abre en el navegador; imprímalo en PDF desde allí
  si lo necesita. No se carga nada de internet;
- la **medición cada 100 ms** (CSV): momentánea, corto plazo, sonoridad deslizante, true peak
  y desviación del downmix, para hojas de cálculo u otras herramientas;
- los **datos del análisis** (JSON): archivo, norma, lecturas, veredictos, por encima / por
  debajo y, salvo que se elija "solo el resumen", cada paso de 100 ms. Las claves son
  identificadores fijos en inglés, los números usan punto y `null` significa "no disponible",
  para que scripts y otros programas puedan leerlo.

### Reproducción y cursor

- **Reproducir / pausar** reproduce el archivo seleccionado; **Detener** vuelve a los
  resultados del archivo completo.
- Haga clic o arrastre en la línea de tiempo para llevar el cursor de reproducción a ese
  momento. La visualización principal y las lecturas muestran entonces el archivo **hasta el
  cursor** ("Lecturas en el cursor"), para ver cómo estaba la medición en ese punto; la última
  lectura pasa a ser la sonoridad de corto plazo en el cursor.
- El botón de altavoz y el control deslizante junto a los botones de reproducción activan y
  desactivan la escucha y ajustan el volumen. En el modo archivo la escucha empieza activada;
  el volumen es el mismo que en el modo en directo. Los archivos multicanal se convierten a estéreo
  solo para la escucha; la medición no cambia.
- El espectro y el vectorscopio necesitan el propio audio, así que muestran el archivo durante
  la reproducción.

### Formatos compatibles

La aplicación lee casi cualquier contenedor y códec de audio o vídeo, por ejemplo WAV/BWF,
AIFF, FLAC, MP3, AAC, Opus, AC-3, E-AC-3, MP4, MOV, MKV, MXF y TS.

Si el archivo tiene varias pistas de audio, se mide la primera. Para medir otra, elíjala en el
cuadro **Pista de audio** de la esquina superior derecha de los detalles del archivo. En la
línea de comandos, use `--stream`.

### Disposiciones de canales y audio inmersivo

- **Disposiciones:** mono, estéreo, 5.1, 7.1, 7.1.4, 9.1.6 y otras de hasta 32 canales. Cada
  canal se pondera según su posición, como exige BS.1770.
- **Códecs con objetos** (E-AC-3 JOC, TrueHD, AC-4): se mide la base de canales decodificada
  y se muestra un aviso. Los objetos solo los puede renderizar un decodificador propietario.
- **ADM BWF** (Wave/BW64 con `axml` + `chna`): los objetos y las bases de canales fijos se
  renderizan a una disposición de altavoces con el renderizador abierto ITU-R BS.2127 y luego
  se miden. La disposición se elige en **Ajustes > Archivos ADM: renderizar a**: 2.0, 5.1,
  5.1.4, **7.1.4** (predeterminada), 9.1.4 o 22.2. 9.1.6 no se ofrece porque no es una de las
  disposiciones de ITU-R BS.2051 que admite el renderizador. Los detalles del archivo muestran
  "ADM renderizado a ..." con el número de pistas. Si los metadatos no se pueden renderizar,
  las pistas se miden como canales y un aviso indica el motivo. El sonido difuso se renderiza
  sin filtros de decorrelación (se conserva su energía), que es lo que importa para la
  sonoridad.

## 5. Ajustes

La ventana de ajustes tiene seis pestañas y se abre en la última usada. Los cambios se
aplican al instante en todas las ventanas abiertas. **Restablecer valores predeterminados**
(abajo a la izquierda) devuelve todas las opciones a su valor predeterminado; se conservan el
idioma, el dispositivo de audio, la norma personalizada y las normas guardadas.

![Ventana de ajustes, pestaña Medidores](images/es-ES/settings.png)

| Pestaña | Opciones |
|---|---|
| General | Idioma; ajustes del dispositivo de audio (solo en la aplicación); disposición de renderizado ADM, con un **(?)** que explica qué es ADM; intervalo y carpeta del registro de medición (Elegir... / Predeterminada / Abrir); modo archivo: análisis simultáneos (1 a 8); icono en el área de notificación y seguir en segundo plano al cerrar la ventana (solo en la aplicación); registro de diagnóstico; licencia y términos |
| Medidores | Unidad de sonoridad (LUFS, LKFS, LU); radar: tiempo por vuelta, LU entre anillos y rango del dial momentáneo (+9 / +18 LU); umbral del piloto "Alto"; lectura "Sonoridad máxima" (corto plazo o momentánea); piloto "Pico" y marca en los medidores de pico (límite de la norma, un nivel de -12 a 0 dBTP, o desactivado) y su retención; tiempo de retención de los medidores de pico (desactivado, 1 a 10 s, hasta reiniciar); líneas de los límites de corto plazo |
| Lecturas | Los seis valores de la columna de lecturas, en orden |
| Norma personalizada | Objetivo, tolerancias y límites opcionales de la norma **Personalizado**. **Normas guardadas**: guarde varias normas propias (guardar el editor con un nombre, cargar, cambiar nombre, eliminar); aparecen en la lista de normas. Importe y exporte en archivos JSON para compartirlas |
| Downmix | Ganancias del central y de los surround en el downmix estéreo (ITU-R BS.775: -3 dB) y la regla de estéreo a mono (-3 dB por canal o suma simple). Analice los archivos de nuevo después de un cambio |
| Analizadores | Espectro: 31 o 10 bandas, respuesta (lenta 1 s, rápida 125 ms, impulso), parte superior de la escala (manual o automática), rango, retención de pico. Vectorscopio: escala fija o ganancia automática. Medidores de pico: orden de los canales (ITU o cine) |

### Área de notificación y segundo plano

En la aplicación, **Ajustes > General** tiene dos opciones:

- **Icono en el área de notificación**: un icono junto al reloj. Haga clic para mostrar la
  ventana; clic derecho para el menú (mostrar LOUDNA, salir).
- **Al cerrar la ventana: seguir en segundo plano**: cerrar la ventana solo la oculta. La
  medición en directo, el registro de medición y los análisis de archivos siguen. Vuelva a
  mostrar la ventana desde el icono y elija **Salir** en su menú para cerrar LOUDNA. Esta
  opción activa el icono, porque es el camino de vuelta a la ventana.

Las dos están desactivadas por defecto: cerrar la ventana cierra la aplicación.

## 6. Plug-in

- Inserte el plug-in en el bus máster o en la pista que quiera medir. No modifica el audio.
- La norma elegida se guarda con el proyecto.
- **VST2** no se ofrece, porque su SDK ya no se licencia a nuevos desarrolladores.
- **Seguir transporte** (barra inferior): mide solo mientras el host reproduce; la medición se
  pausa cuando se detiene. **Reiniciar al reproducir**: empieza una nueva medición cada vez que
  el host empieza a reproducir. Ambas opciones se guardan con el proyecto, y la barra de estado
  muestra el transporte del host.

## 7. OBS Studio

OBS Studio no entrega el audio de un plug-in VST2/VST3 a otro programa, por eso LOUDNA
incluye un filtro nativo de OBS (Windows, OBS 33 o posterior, 64 bits):

1. Instálelo con el instalador (componente **Filtro de OBS Studio**) o copie
   `loudna-obs.dll` en
   `C:\ProgramData\obs-studio\plugins\loudna-obs\bin\64bit\`.
2. Reinicie OBS. En la fuente de audio que quiera medir (o en una fuente que lleve la mezcla
   del programa), abra **Filtros** y añada **LOUDNA**. El filtro no modifica el audio.
3. En la aplicación LOUDNA, en modo **EN DIRECTO**, elija **OBS: <nombre de la
   fuente>** en el cuadro de entrada junto a la norma. Elija **Dispositivo de audio** para
   volver a la tarjeta de sonido.

La barra de estado muestra "OBS: <fuente> (recibiendo audio)" y cuenta los cortes. Si se
cierra OBS o se quita el filtro, el medidor espera y se reconecta por el nombre. El audio
circula solo dentro del ordenador, por memoria compartida; no se envía nada por la red. Se
pueden ofrecer hasta ocho fuentes con el filtro a la vez.

## 8. Línea de comandos

```text
loudna-analyze --standard ebu-r128 programa.wav
loudna-analyze --json --standard br-portaria-354 *.mxf
loudna-analyze --stream 1 pelicula.mkv
loudna-analyze --adm-layout 9+10+3 master_atmos_adm.wav
loudna-analyze --list-standards
```

`--adm-layout` acepta 0+2+0, 0+5+0, 4+5+0, 4+7+0 (predeterminada), 4+9+0 o 9+10+3.

Códigos de salida: `0` medido y conforme, `1` no conforme, `2` no se pudo medir.

## 9. Registro y solución de problemas

- **Registro:** el registro técnico está en `%APPDATA%\LOUDNA\logs`. Los archivos de
  más de 30 días se borran automáticamente. No contiene datos personales ni audio.
- **Sin señal:** revise el dispositivo de entrada y los canales activos en los ajustes de
  audio.
- **Cortes:** aumente el tamaño del búfer o cierre otros programas que usen la misma interfaz.
- **"Falta el soporte de vídeo y códecs":** falta una parte de la instalación; reinstale la
  aplicación.
- **Informar de un problema:** adjunte el registro al abrir una *issue* en el repositorio.

## 10. Privacidad

El programa no recopila, no guarda y no transmite ninguna información sobre el usuario, y no
realiza conexiones de red. Las preferencias y el registro se quedan solo en su ordenador.
Consulte los [términos de uso](../legal/TERMS_OF_USE.es.md).
