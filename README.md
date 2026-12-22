# Alertas domésticas accesibles

TFG de Ingeniería de Computadores. Varios nodos repartidos por la casa detectan el timbre, fuego, agua o gas, y un avisador lo convierte en luz y vibración para personas con discapacidad auditiva.

| Nodo | Placa | Qué hace |
|---|---|---|
| Pasillo | D1 Mini (ESP8266) | Detecta el timbre |
| Cocina | D1 Mini (ESP8266) | Detecta llama, agua y gas |
| Avisador | ESP32-WROOM-32D | Muestra la alerta y permite confirmarla |

Los nodos hablan entre sí por ESP-NOW, sin router ni servidor.

> Es un prototipo académico. No sustituye a un detector de humo o de gas homologado.

## Estado

- La lógica (reintentos, repetidos, prioridades, nodos caídos) tiene pruebas automáticas que se ejecutan en el ordenador.
- El firmware compila para las dos placas. **Todavía no se ha probado en placas reales.**
- Falta calibrar los sensores, fijar los umbrales y enviar avisos al móvil.

## Primera prueba, sin sensores

Bastan la ESP32 y una D1 Mini conectadas por USB.

1. Instala [VS Code](https://code.visualstudio.com/) con la extensión PlatformIO y abre esta carpeta.
2. Mira qué puerto tiene cada placa con `pio device list`. La D1 Mini aparece como CH340 y la ESP32 como CP2102.
3. Carga cada programa, cambiando el puerto por el tuyo:

   ```
   pio run -e avisador_esp32 -t upload --upload-port COM3
   pio run -e pasillo_d1mini -t upload --upload-port COM4
   ```

4. Abre un monitor por placa, en dos terminales:

   ```
   pio device monitor -p COM3
   pio device monitor -p COM4
   ```

5. Escribe `t` en el del pasillo. El avisador debe mostrar `TIMBRE` y el pasillo una línea `ACK` con la latencia.
6. Escribe `r` en el del avisador para confirmar la alerta.

La cocina se prueba igual con `cocina_d1mini`: `f`, `a` y `g` simulan fuego, agua y gas.

Si la ESP32 no entra en modo de carga, mantén pulsado BOOT al empezar la subida.

## Pruebas automáticas

```
pio test -e ordenador
```

En Windows hace falta tener `gcc` instalado.

## Carpetas

- `src/`: programa de cada nodo
- `include/config.h`: pines, sensores conectados y umbrales
- `lib/nucleo/`: lógica sin dependencias de la placa
- `lib/radio/`: ESP-NOW para ESP32 y ESP8266
- `docs/`: [arquitectura](docs/arquitectura.md), [protocolo](docs/protocolo.md), [conexiones](docs/conexiones.md), [compra](docs/compra.md) y [requisitos del PFG](docs/requisitos-memoria.md)
