# Protocolo

Mensajes de 16 bytes sobre ESP-NOW, con los números en little-endian.

| Byte | Campo | Contenido |
|---|---|---|
| 0-1 | magia | `0xA1E7`, para descartar mensajes ajenos |
| 2 | versión | 1 |
| 3 | tipo | 1 latido, 2 evento, 3 ACK |
| 4 | nodo | 1 pasillo, 2 cocina. En un ACK, el nodo al que se responde |
| 5 | alerta | 0 nodo perdido, 1 timbre, 2 agua, 3 gas, 4 fuego |
| 6 | activa | 1 empieza, 0 termina |
| 7 | activas | Una marca por cada alerta activa en el nodo |
| 8-11 | arranque | Número aleatorio de cada encendido |
| 12-15 | secuencia | Crece con cada mensaje nuevo, no con los reintentos |

## Entrega

1. El nodo envía un mensaje y espera 80 ms. Si no llega el ACK, lo repite.
2. Tras 4 intentos fallidos da por perdido al avisador y lo busca en los canales 1 a 13, con 2 intentos por canal.
3. El primer contacto se hace a todos los dispositivos. Con el ACK, el nodo aprende la dirección del avisador y ya le habla directamente. No hay que escribir direcciones MAC en el código.
4. El avisador descarta los repetidos comparando arranque y secuencia, pero los confirma igualmente.

La búsqueda hace falta porque la ESP32, al conectarse al Wi-Fi, pasa a usar el canal del router.

## Recuperación

- Cada nodo envía un latido 10 s después del último ACK.
- El campo `activas` viaja siempre. Si el avisador se reinicia durante un fuego, lo recupera con el siguiente mensaje.
- Un timbre sin entregar caduca a los 30 s, porque avisar tarde confunde.

## Prueba de enlace

El pasillo y la cocina escriben una línea por cada mensaje resuelto:

```
RES,tipo,secuencia,entregado,latencia_ms,intentos,canal
```

La latencia va desde que se crea el aviso hasta que vuelve su confirmación, medida con el reloj del propio nodo. No incluye los 30 ms del filtro del pulsador. `entregado` vale 0 si un timbre caduca sin llegar.

Para hacer una prueba:

1. Abre el monitor guardando la salida: `pio device monitor -e pasillo -p COM4 -f log2file`. Crea un archivo `platformio-device-monitor-….log` en la carpeta.
2. Escribe `p`. Envía 100 timbres, con al menos un segundo entre ellos. Otra `p` la detiene.
3. Al terminar: `python herramientas/resumen.py` seguido del nombre de ese archivo.

Muestra la tasa de entrega y la latencia media, mediana, percentil 95 y máxima. El número de envíos y la pausa están en `config.h`.
