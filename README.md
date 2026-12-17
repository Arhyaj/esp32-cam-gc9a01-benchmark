# ESP32-CAM · OV2640 → GC9A01

¿Cuánto tarda la ESP32 en capturar una imagen, recortarla y enviarla a una pantalla SPI? Este proyecto compara dos formas de transferir vídeo RGB565 en una ESP32 clásica de dos núcleos.

> **V18 repite un patrón de cuatro filas en PSRAM.** Para ver vídeo real, cambia INTERNAL_MEMORY_TEST y SYNTHETIC_IMAGE a false en [display_config.hpp](Bsp/display_config.hpp). Para reproducir la mejor configuración secuencial usa [v14](https://github.com/Arhyaj/esp32-cam-gc9a01-benchmark/tree/v14).

**Mejor resultado con vídeo real en pantalla — 24,94 FPS** en modo secuencial (V9 y V14). Al solapar copia y DMA (V10), la salida se redujo de 38,28 a 25,01 ms por imagen, pero el sistema entregó 12,51 FPS y aparecieron desbordamientos continuos en la cámara. Optimizar una etapa puede reducir el rendimiento del conjunto.

[Mediciones CSV](results/measurements.csv) · [Código de captura](Camera/camera.cpp) · [Transferencias](main/stream.hpp) · [Prueba de PC](test.cpp)

## Cómo circula una imagen

~~~mermaid
flowchart LR
    A["OV2640<br/>320 × 240 RGB565"] --> B["Recepción I2S y DMA<br/>SRAM interna"]
    B --> C["PSRAM<br/>2 × 153 600 bytes"]
    C --> D["Recorte central<br/>240 × 240"]
    D --> E["Bloques en SRAM<br/>1 o 2 en uso"]
    E --> F["SPI DMA a 40 MHz<br/>GC9A01"]
~~~

Cada fila de cámara ocupa 640 bytes. El recorte salta 80 bytes al inicio de cada fila y copia 480. Una imagen de pantalla contiene 115 200 bytes. A 40 MHz, el tiempo mínimo para transmitir sus píxeles es **23,04 ms**, sin comandos ni pausas.

| Modo en [main.cpp](main/main.cpp) | Nombre CSV | Operación |
|---|---|---|
| 0 | camera | Obtiene, valida y devuelve el framebuffer. Omite la inicialización de la LCD en la versión actual. |
| 1 | serial | Espera el final de cada bloque antes de copiar el siguiente. |
| 2 | overlap | Alterna dos búferes y permite copiar mientras el SPI transmite. |

Los modos 1 y 2 utilizan DMA. La captura puede avanzar mientras se atiende la pantalla en ambos casos. El firmware reserva dos búferes internos en los tres modos.

## Resultados en placa

Medias de los FPS impresos por el firmware. Cada fila del [CSV](results/measurements.csv) corresponde a una ventana observada de unos 30 s tras 2 s de calentamiento. Las ventanas consecutivas pueden pertenecer al mismo arranque. V7 agotó el tiempo de espera sin entregar una muestra válida.

| Prueba | CPU MHz | CLKRC | Captura | Salida o cambio | FPS | Aviso observado |
|---|---:|---:|---|---|---:|---|
| V1 | 160 | 3 | QVGA | Serial, 16 filas | 12,51 | — |
| V2 | 160 | 3 | QVGA | Solo cámara | 12,51 | — |
| V3 | 160 | 3 | QQVGA | Solo cámara | 12,51 | — |
| V4 | 160 | 2 | QQVGA | Solo cámara | 16,62 | VSYNC |
| V5 | 160 | 2 | QVGA | Solo cámara | 16,64 | VSYNC |
| V6 | 160 | 2 | QVGA | Sin inicializar LCD | 16,63 | VSYNC |
| V7 | 160 | 1 | QVGA | Solo cámara | — | VSYNC y timeout |
| V8 | 240 | 1 | QVGA | Solo cámara | 24,94 | VSYNC |
| V9 | 240 | 1 | QVGA | Serial, 16 filas | 24,94 | VSYNC |
| V10 | 240 | 1 | QVGA | Doble búfer, 16 filas | 12,51 | EOF continuo |
| V11 | 240 | 1 | QVGA | ISR SPI en núcleo 1 | 12,50 | EOF continuo |
| V12 | 240 | 1 | QVGA | -O2 y flash blanco apagado | 12,51 | EOF continuo |
| V13 | 240 | 1 | QVGA | Doble búfer, 8 filas | 12,44 | EOF continuo |
| V14 | 240 | 1 | QVGA | Serial, 8 filas | 24,94 | VSYNC |
| V15 | 240 | 1 | QVGA | Doble búfer, 4 filas | 12,51 | EOF continuo |
| V16 | 240 | 1 | QVGA | Doble búfer, 4 filas, blanco sintético | 25,01 | Sin avisos de cámara visibles |
| V17 | 240 | 1 | QVGA | Doble búfer, patrón en SRAM | 24,93 | VSYNC |
| V18 | 240 | 1 | QVGA | Doble búfer, patrón en PSRAM | 24,94 | VSYNC |

QVGA corresponde a 320 × 240 y QQVGA a 160 × 120. Los ensayos QQVGA usaron una validación de tamaño específica y la pantalla desactivada. El código actual requiere QVGA. Las versiones V1–V12 identifican ensayos históricos. La etiqueta [v13](https://github.com/Arhyaj/esp32-cam-gc9a01-benchmark/tree/v13) conserva la configuración de doble búfer de 8 filas.

### Comparación controlada con bloques de 8 filas

Con CPU a 240 MHz, CLKRC = 1, optimización -O2 e ISR SPI en el núcleo 1, el cambio de profundidad de 2 a 1 recuperó 24,94 FPS.

| Prueba | Ventanas | Espera media (ms) | Salida media (ms) | FPS |
|---|---:|---:|---:|---:|
| V13 · solapada | 2 | 55,926 | 24,466 | 12,44 |
| V14 · secuencial | 3 | 2,332 | 37,755 | 24,94 |

En V14 la salida tardó 13,29 ms más y la espera cayó 53,59 ms. El registro muestra un aviso EV-VSYNC-OVF antes de la primera muestra y ningún EV-EOF-OVF visible. Cada ventana completó 749 imágenes. Queda por determinar por qué el solapamiento afecta a la recepción. El monitor identificó la compilación como d94b474-dirty (ELF 6165fef79…), con cambios locales respecto a V13.

### Cómo interpretar las medidas

- **fps** cuenta imágenes válidas completadas por segundo. En modos de pantalla incluye la espera de la última transferencia. El refresco óptico y la latencia de extremo a extremo quedan fuera de esta medición.
- **get_ms** mide la espera media en esp_camera_fb_get(). La captura puede haber empezado antes de esa llamada.
- **output_ms** mide el tiempo medio desde la devolución del framebuffer al programa hasta terminar la salida, incluida la copia y la espera del DMA.
- **errors** cuenta capturas nulas o con formato, dimensiones o tamaño inválidos. Un cero puede coexistir con pérdidas internas del controlador.
- **EV-EOF-OVF / EV-VSYNC-OVF** indican que el controlador no pudo encolar un evento de recepción o sincronización. El registro agrupa avisos. La contención de PSRAM sigue siendo una hipótesis.

## Montaje probado

ESP32-D0WD-V3, OV2640, 2 MB de PSRAM a 40 MHz y pantalla GC9A01 de 240 × 240. El sensor recibe XCLK a 20 MHz. Consulta el [mapa de la cámara](Camera/camera.h) y la [inicialización de la pantalla](Bsp/screen.cpp).

| Señal LCD | GPIO ESP32 |
|---|---:|
| MOSI / SDA | 13 |
| SCLK / SCL | 14 |
| CS | 15 |
| DC | 2 |
| RST | 12 |
| BLK | Sin conectar en el módulo probado |

El GPIO 4 controla el flash blanco integrado. El firmware lo mantiene bajo al inicializar la pantalla. En este montaje la retroiluminación permanece encendida con BLK desconectado. Otros módulos pueden requerir una conexión diferente.

## Compilar y ejecutar

Usa ESP-IDF **5.5.2**, objetivo **esp32**. El gestor de componentes resuelve las versiones de [dependencies.lock](dependencies.lock), incluida esp32-camera 2.1.4. Desde una terminal ESP-IDF con Git disponible ejecuta lo siguiente.

~~~powershell
git clone https://github.com/Arhyaj/esp32-cam-gc9a01-benchmark.git
cd esp32-cam-gc9a01-benchmark
idf.py build
~~~

En VS Code abre la raíz del proyecto con la extensión de Espressif. En un clon nuevo, [sdkconfig.defaults](sdkconfig.defaults) activa PSRAM, CPU a 240 MHz y optimización -O2. Si ya existe sdkconfig, revisa los valores con idf.py menuconfig. La placa probada tiene 4 MB de flash y el firmware usa 2 MB. Esa diferencia genera una advertencia al arrancar.

Con el adaptador USB-serie del ensayo, conecta GPIO0 a GND y pulsa RST para entrar en el cargador. Sustituye COM5 por el puerto local.

~~~powershell
idf.py -p COM5 -b 115200 flash
~~~

Retira el puente GPIO0–GND, abre el monitor y pulsa RST. Para salir pulsa Ctrl + ].

~~~powershell
idf.py -p COM5 monitor
~~~

## Prueba de recorte en PC

La prueba de recorte de test.cpp corresponde a V15. Desde V17 falta adaptar la llamada al nuevo parámetro de stream240 y la referencia al patrón. Para ejecutar la prueba original en una copia de V15 con GCC y PowerShell usa los siguientes comandos.

~~~powershell
git archive v15 -o v15-test.zip
Expand-Archive v15-test.zip v15-test
cd v15-test
g++ -std=c++17 -O2 -Wall -Wextra -I Bsp test.cpp -o test.exe
.\test.exe
~~~

La prueba compara las 240 filas con una referencia independiente y comprueba que ningún búfer se reutilice antes de retirar la transferencia simulada. Pasaron ambas profundidades con 4, 8, 12, 16, 24, 30 y 40 filas. El DMA físico y la estabilidad de captura requieren pruebas en placa.

## V15 · Doble búfer con 4 filas

El ELF del ensayo comienza por 5843355df. Las dos ventanas de 30,068 s registraron 376 imágenes cada una, 55,242 ms de espera y 24,723 ms de salida. Con 4, 8 y 16 filas (V15, V13 y V12) persisten los avisos EV-EOF-OVF. Los dos bloques de salida de 4 filas ocupan 3840 bytes en total. Cambiar su tamaño no cambia el búfer DMA de recepción de cámara de 30 720 bytes.

## V16 · Aislar el acceso a la imagen

La cámara sigue capturando en PSRAM. La salida envía el mismo volumen de datos por SPI, pero memset llena el búfer DMA con blanco en vez de copiar píxeles desde el framebuffer. El ELF comienza por d286b1163. Se completaron cuatro ventanas de 751 imágenes en 30,028 s cada una, sin avisos de desbordamiento visibles.

| Prueba | Espera media (ms) | Salida media (ms) | FPS |
|---|---:|---:|---:|
| V15 · imagen de cámara | 55,242 | 24,723 | 12,51 |
| V16 · blanco sintético | 15,510 | 24,466 | 25,01 |

La espera se redujo 39,732 ms, aproximadamente un periodo de captura. La prueba cambia tanto el acceso a memoria como la operación de copia y su temporización. No aísla por sí sola el ancho de banda de la PSRAM. Los FPS de V16 cuentan capturas y envíos de blanco, no imágenes de vídeo visualizadas.

## V17 · Patrón repetido desde SRAM interna

El firmware (ELF 0ac839536) confirmó que el bloque de 1920 bytes está en DRAM interna, en 0x3ffb5430. Se copia el mismo bloque 60 veces por imagen. La cámara sigue capturando en PSRAM. En cinco ventanas se completaron 3743 capturas y envíos de patrón en 150,140 s. La espera media por ventana fue de 15,643 ms y la salida de 24,462 ms. Apareció EV-VSYNC-OVF antes de la primera muestra y no se observaron avisos EOF.

V15 y V17 usan memcpy. Cambian tanto la memoria de origen como la cantidad de direcciones distintas que se leen.
## V18 · Patrón repetido desde PSRAM

La placa confirmó memoria externa en 0x3f84be04 para el patrón de 1920 bytes (ELF 38f5d98d4). Aunque la variable se llama internalImage, la reserva usa MALLOC_CAP_SPIRAM. Se reutilizan las mismas cuatro filas 60 veces por imagen. La cámara sigue capturando mientras la pantalla recibe el patrón.

| Origen | FPS medios | Espera (ms) | Salida (ms) |
|---|---:|---:|---:|
| V17 · SRAM | 24,93 | 15,643 | 24,462 |
| V18 · PSRAM | 24,94 | 15,369 | 24,715 |

Las tres ventanas de V18 completaron 749 imágenes cada una en 30,028 s. Hay un aviso EV-VSYNC-OVF antes de la primera muestra y ningún EV-EOF-OVF visible. Usar PSRAM con este bloque pequeño mantiene la cadencia. No se midieron aciertos de caché. El siguiente control repetirá el contenido en 60 bloques distintos de PSRAM, manteniendo el tamaño de las transferencias.

## Repetir la comparación V13–V14

Para recuperar la configuración de 8 filas, usa la etiqueta v13 o v14.

1. Mantén 8 filas en [display_config.hpp](Bsp/display_config.hpp), la misma iluminación, escena, frecuencia y cableado.
2. Selecciona mode = 2 para V13 o mode = 1 para V14. Compila y graba tras cada cambio.
3. Guarda al menos tres ventanas por modo, junto con los avisos del controlador y cualquier defecto visible en la imagen.
4. Compara los FPS y los tiempos de salida. Para medir pérdidas con precisión hará falta instrumentar el controlador.

El siguiente objetivo es repetir el recorte sobre una secuencia común en Zynq y RK3566, midiendo por separado el procesamiento en memoria y la salida a pantalla.
