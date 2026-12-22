# SAVIA

**Sistema de Alertas para discapacidad VIsual y Auditiva**

TFG de Ingeniería de Computadores. Es un **timbre para casa** y un sistema de alertas, pensado para personas con discapacidad auditiva o visual:

- **Timbre.** Cuando llaman a la puerta avisa en la lámpara con luz, sonido y vibración, y si se configura, también en el móvil. Puede usar un botón inalámbrico de 433 MHz que ya haya en casa o un pulsador propio.
- **Alertas de la cocina.** Avisa de fuego, agua o gas.

Cada alerta se distingue por cuatro vías: color, ritmo de la luz y la vibración, melodía y, cuando esté montada, texto en una pantalla. Ninguna depende solo del color.

| Nodo | Placa | Qué hace |
|---|---|---|
| Pasillo | D1 Mini (ESP8266) | Es el timbre: recibe el botón inalámbrico de la puerta o un pulsador con cable |
| Cocina | D1 Mini (ESP8266) | Detecta llama, agua y gas |
| Avisador | ESP32-WROOM-32D | Es la lámpara: muestra la alerta y tiene el botón «Apagar alarma» para quitarla |

Son dos botones distintos: el de la **puerta** llama y el de la **lámpara**, «Apagar alarma», quita el aviso.

Los nodos hablan entre sí por ESP-NOW, sin router ni servidor.

> Es un prototipo académico. No sustituye a un detector de humo o de gas homologado.

## Estado

- El código de los tres nodos está completo y compila para sus placas. **Todavía no se ha probado en placas reales.**
- La lógica (reintentos, repetidos, prioridades, nodos caídos) tiene pruebas automáticas que se ejecutan en el ordenador.
- La pantalla está programada para una OLED de 128x64 por I2C y desactivada: falta confirmar el modelo.
- El programa que aprende el botón de 433 MHz está hecho y desactivado. Falta comprobar que el botón transmite de una forma que el receptor entienda.
- Falta calibrar los sensores y medir la latencia y la fiabilidad.

La guía completa, paso a paso, está en [montaje](docs/montaje.md).

## Primera prueba, sin sensores

Bastan la ESP32 y una D1 Mini conectadas por USB.

1. Usa cables USB de datos: USB-C para la D1 Mini y Micro-USB para la ESP32, enchufado en la propia ESP32 y no en la placa de expansión.
2. Instala [VS Code](https://code.visualstudio.com/) con la extensión PlatformIO y abre esta carpeta.
3. Mira qué puerto tiene cada placa con `pio device list`. La D1 Mini aparece como CH340 y la ESP32 como CP2102.
4. Carga cada programa, cambiando el puerto por el tuyo:

   ```
   pio run -e avisador -t upload --upload-port COM3
   pio run -e pasillo -t upload --upload-port COM4
   ```

5. Abre un monitor por placa, en dos terminales:

   ```
   pio device monitor -e avisador -p COM3
   pio device monitor -e pasillo -p COM4
   ```

6. Escribe `t` en el del pasillo. El avisador debe mostrar `TIMBRE` y el pasillo una línea `RES,evento` con la latencia.
7. Escribe `r` en el del avisador para apagar la alarma.

Si la ESP32 no entra en modo de carga, mantén pulsado BOOT al empezar la subida.

## Comandos del monitor serie

| Nodo | Tecla | Qué hace |
|---|---|---|
| Pasillo | `t` | Simula el timbre |
| Pasillo | `p` | Empieza o detiene la [prueba de enlace](docs/protocolo.md#prueba-de-enlace) |
| Pasillo | `c` | Aprende el botón inalámbrico de la puerta: hay 20 segundos para llamar |
| Pasillo | `d` | Escucha 5 segundos y escribe la señal de 433 MHz tal como llega, para estudiarla |
| Cocina | `f`, `a`, `g` | Pone o quita fuego, agua o gas simulados |
| Cocina | `l` | Escribe las lecturas de los sensores, para calibrar (agua en tantos por mil; `no` si está desactivado en `config.h`) |
| Avisador | `r` | Lo mismo que el botón «Apagar alarma» |
| Avisador | `w` | Abre el portal de configuración |
| Avisador | `o` | Olvida los nodos conocidos. Hace falta si se retira uno para siempre; si no, avisará de que falta |

## Avisos al móvil

1. En Telegram, crea un bot con [@BotFather](https://t.me/BotFather) y copia su token. Escríbele un mensaje cualquiera al bot.
2. Abre `https://api.telegram.org/bot<TOKEN>/getUpdates` en el navegador y copia el número `id` que aparece dentro de `chat`.
3. Enciende el avisador con el botón «Apagar alarma» pulsado durante 3 segundos, o escribe `w`.
4. Conecta el móvil a la red `SAVIA`, con clave `avisador`, y abre `http://192.168.4.1`.
5. Rellena los datos y guarda. Se quedan en la placa, nunca en el código. Para cambiar solo uno, deja los demás en blanco.

Si no guardas nada, el portal se cierra solo a los 10 minutos.

## Pruebas automáticas

```
pio test -e ordenador
```

En Windows hace falta tener `gcc` instalado.

## Carpetas

- `src/nodos/`: programa principal de cada placa
- `src/config.h`: pines, sensores conectados, tiempos y umbrales
- `src/radio/`, `sensores/`, `control/`, `actuadores/`, `red/`: módulos
- `test/`: pruebas de la lógica
- `herramientas/`: resumen de las pruebas de enlace
- `docs/`: [el código, archivo por archivo](docs/codigo.md), [arquitectura](docs/arquitectura.md), [protocolo](docs/protocolo.md), [conexiones](docs/conexiones.md), [montaje](docs/montaje.md), [compra](docs/compra.md) y [requisitos del PFG](docs/requisitos-memoria.md)
