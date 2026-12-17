# ESP32-CAM y GC9A01 | Medición reproducible

## Inicio rápido

Abre la carpeta del proyecto desde una ruta sin espacios. En VS Code selecciona ESP-IDF v5.5.2 en la extensión de Espressif y abre su terminal. El objetivo es ESP32 clásico con PSRAM. La configuración inicial usa 160 MHz.

```powershell
idf.py build
idf.py -p COM5 flash monitor
```

Sustituye COM5 por el puerto real. Comprueba en el monitor el modelo y PID del sensor. Durante la primera fase la pantalla queda fija. Para salir del monitor pulsa Ctrl+].

El archivo sdkconfig.defaults permite regenerar la configuración al clonar el repositorio. El gestor de componentes descarga las dependencias de dependencies.lock durante la primera compilación.

## Medición
 El firmware repite tres fases, cada una con 2 s de calentamiento y 30 s medidos.

| Fase | Qué mide |
|---|---|
| camera | Obtiene y devuelve RGB565 QVGA. La pantalla queda fija. |
| serial | Copia 16 filas y espera el envío antes de copiar otras 16. |
| overlap | Alterna dos bloques de 7680 bytes. La CPU copia mientras SPI transmite. |

Ambos modos de pantalla usan la misma API de cola y la misma ventana para aislar el efecto del solapamiento. La cámara mantiene dos frames en PSRAM en los tres modos. El modo serial solo serializa copia y salida. La comparación no reproduce los logs ni la secuencia de arranque originales.

Guarda tres ciclos con luz y escena constantes. Compara la mediana de fps por modo y calcula 100 × (overlap / serial − 1). Descarta ensayos con errores o corrupción visible. get_ms es espera media por frame válido, no exposición. output_ms incluye ventana, copia y espera hasta finalizar SPI. FPS cuenta frames válidos por tiempo total, no refresco físico ni latencia óptica. Los errores contabilizan capturas inválidas. Un fallo SPI detiene la prueba.

Si camera y overlap coinciden, prueba optimizar captura. Si output_ms domina, repite cambiando solo CPU a 240 MHz en menuconfig. Con SPI a 40 MHz el mínimo teórico por imagen es 23,04 ms. No cambies simultáneamente CPU y SPI.

## Comparación con Zynq y RK3566

1. Guarda una misma secuencia RGB565 de 320×240, 640 bytes por fila. Recorta x=40..279 e y=0..239 sin cambiar el orden de bytes. Comprueba igualdad byte a byte frente a la referencia de CPU. test.cpp verifica el recorte con datos sintéticos en PC.
2. Mide primero memoria a memoria sin LCD. En Zynq compara ARM secuencial con HLS en PL usando AXI DMA para datos y AXI4-Lite para control. Incluye sincronización de caché y transferencias en el tiempo total. Registra por separado los ciclos del núcleo HLS y el intervalo de iniciación obtenido en síntesis.
3. En PL compara bucle secuencial, PIPELINE II=1 como objetivo y dos píxeles por ciclo si el bus lo permite. Para medir cálculo añade el mismo filtro de luminancia entera en todas las plataformas como ensayo separado.
4. Repite con la misma pantalla y SPI a 40 MHz. Si usas otra interfaz, publica por separado sus resultados. Registra placa, reloj, compilador, resolución, FPS, tiempo por frame y errores. En FPGA añade LUT, FF, BRAM y DSP.
