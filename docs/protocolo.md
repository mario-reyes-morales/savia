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

La búsqueda de canal hará falta en la fase 4: al conectarse al router, la ESP32 tendrá que usar el canal que este le marque.

## Recuperación

- Cada nodo envía un latido 10 s después del último ACK.
- El campo `activas` viaja siempre. Si el avisador se reinicia durante un fuego, lo recupera con el siguiente mensaje.
- Un timbre sin entregar caduca a los 30 s, porque avisar tarde confunde.

## Latencia

Cada ACK deja en el monitor serie una línea como esta:

```
ACK sec=12 latencia_ms=5 intentos=1 canal=1
```

Los valores son un ejemplo de formato. La latencia va desde que se crea el aviso hasta que vuelve su confirmación, medida con el reloj del propio nodo. No incluye los 30 ms del filtro del pulsador.
