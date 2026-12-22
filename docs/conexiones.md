# Conexiones

Desconecta el USB antes de cambiar cables. **No conectes nada del timbre ni del telefonillo reales a estas placas**: pueden llevar 230 V.

## Pasillo (D1 Mini)

| Componente | Pin |
|---|---|
| Pulsador de la puerta, una patilla | D2 |
| Pulsador de la puerta, otra patilla | G (GND) |
| LED de llamada, patilla larga, con una resistencia de 330 Ω | D1 |
| LED de llamada, patilla corta | G (GND) |

### Botón inalámbrico de la puerta

Receptor **RXB6** de 433 MHz, para usar el botón que ya hay en la puerta. No se toca nada del timbre: solo se escucha su señal.

| Patilla del RXB6 | Pin de la D1 Mini |
|---|---|
| VCC | **3V3**, no 5V |
| GND | G |
| DATA | D5 |
| ANT | Un cable rígido de 17,3 cm, recto |

El RXB6 funciona de 3 a 5,5 V y su salida llega hasta su tensión de alimentación. Con 5 V podría dañar la D1 Mini. Guíate por las letras de la placa: el orden de las patillas cambia según el fabricante.

### Pulsador con cable

Es la alternativa si el botón inalámbrico no se puede leer. La placa va dentro de casa y solo el pulsador y el LED salen a la puerta. Si con un cable de varios metros llama solo, añade una resistencia de 4,7 kΩ entre D2 y 3V3. El LED es opcional.

## Cocina (D1 Mini)

| Componente | Pin | Alimentación |
|---|---|---|
| Llama, salida DO | D5 | 3V3 y GND |
| Agua, salida S | A0 | 3V3 y GND |
| Gas, salida DO | D6, **con divisor** | 5V y GND |

La D1 Mini solo tiene una entrada analógica. Se reserva para el agua, y llama y gas usan su salida digital.

El módulo de gas trabaja a 5 V y su salida también puede dar 5 V, demasiado para la D1 Mini. Divisor: DO → 22 kΩ → D6, y D6 → 39 kΩ → GND. Con 5 V en DO deja 3,2 V en D6. Si el cable de DO se suelta, el nodo avisa de gas: es a propósito, para que el fallo se note. Mide con el polímetro que D6 no pase de 3,3 V antes de conectarlo.

La D1 Mini tiene un solo pin 3V3 y un solo G, y los comparten todos los sensores. Lleva un cable de 3V3 y otro de G a los raíles de una protoboard pequeña, y reparte desde ahí. En el pasillo pasa lo mismo con G si montas más de una pieza. En el montaje final, empalmes soldados y aislados.

Los sensores están desactivados en `src/config.h` (`HAY_LLAMA`, `HAY_AGUA`, `HAY_GAS`). Ponlos a `1` según los montes.

## Avisador (ESP32 en la placa de expansión)

| Componente | Pin | Alimentación |
|---|---|---|
| Botón «Apagar alarma» | P25 y GND | no lleva |
| Módulo de vibración, IN | P26 | según el módulo |
| Anillo LED, DI | P27 | 5V y GND |
| Zumbador pasivo, entrada | P32 | según el módulo |

- Alimenta la ESP32 por un solo conector: o el suyo, o el de la placa de expansión. Nunca los dos a la vez.
- La placa de expansión tiene un puente amarillo que parece elegir 3,3 V o 5 V para las filas V. **Compruébalo con el polímetro** antes de conectar nada a V. Los pines de señal no admiten 5 V.
- Un motor suelto no se conecta a un pin: necesita transistor y diodo. Con un módulo que ya los traiga no hace falta nada más.
- El zumbador debe ser **pasivo** (el activo solo da un tono) y llevar transistor. Tiene que activarse con nivel **alto**: los que ponen «low level trigger» se quedarían encendidos en reposo. Con piezas sueltas: P32 → 1 kΩ → base de un transistor NPN, zumbador entre 5V y el colector, emisor a GND, y un diodo 1N4148 en paralelo con el zumbador, con la raya hacia 5V.
- El anillo a 5 V espera una señal algo mayor que los 3,3 V de la ESP32. Suele funcionar con un cable corto. Si parpadea raro, hace falta un adaptador de nivel 74AHCT125.
- El anillo es un CJMCU-2812 con 6 cables, seguramente tres de entrada y tres de salida para encadenar otro. Solo se usa la entrada. **Guíate por las letras de la placa, no por el color**: DI o IN es la entrada, DO u OUT la salida. Los cables de salida se dejan sin conectar y aislados.
- El código supone 12 LED. Cámbialo en `ANILLO_NUM_LEDS`, en `src/config.h`. Al encender, el anillo hace una prueba en rojo, verde y azul.
- Puede que la ESP32 no tenga LED de usuario. Hasta montar el anillo, el aviso se ve en el monitor serie.

### Consumo

Estimado a partir de valores típicos, sin medir. Hay que comprobarlo con un medidor USB.

| Pieza | Máximo aproximado |
|---|---|
| ESP32 transmitiendo | 250 mA |
| Anillo de 12 LED en blanco, con el brillo a 60 de 255 | 170 mA |
| Vibración | 100 mA |
| Zumbador y pantalla | 60 mA |
| **Total** | **unos 580 mA** |

Basta un cargador de 1 A. Un puerto USB 2.0 de ordenador da 500 mA: para las pruebas puede ir justo si todo funciona a la vez. Si la placa se reinicia al saltar una alerta, sospecha primero de la alimentación. No subas `ANILLO_BRILLO` a 255 con el cargador de 1 A.

### Pines reservados en el avisador

No los uses para otra cosa. La pantalla está programada solo para el caso I2C, y desactivada: ver [montaje](montaje.md#pantalla).

| Para | Pines |
|---|---|
| Pantalla I2C (4 patillas) | P21 SDA, P22 SCL |
| Pantalla SPI (7 u 8 patillas) | P18 SCK, P23 MOSI, P5 CS, P19 DC, P4 RST |
| [Relé](montaje.md#relé), como ampliación | P33 |
| Mensajes de voz, como ampliación | P16 RX, P17 TX |

La pantalla se alimenta a 3V3, salvo que su modelo indique otra cosa.

## Memoria de las D1 Mini

El anuncio indica «4 Mbit» (512 KB), pero los módulos ESP-12F suelen llevar 4 MB. Se comprueba así, con la placa conectada:

```
pio pkg exec -p tool-esptoolpy -- esptool.py flash_id
```

El programa ocupa unos 270 KB, así que cabe en ambos casos. Actualizar por Wi-Fi solo sería viable con 4 MB.
