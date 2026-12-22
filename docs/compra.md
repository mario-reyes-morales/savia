# Qué falta por conseguir

Los precios son orientativos. Los marcados con * se consultaron en OpenELAB en diciembre de 2026, sin envío; el resto son estimaciones.

## Para empezar

| Pieza | Cantidad | Precio | Dónde |
|---|---|---|---|
| Pulsador de panel con rosca de 12 mm, de los que vuelven solos y con un fondo máximo de 22 mm: uno para la lámpara y, si no sirve el botón inalámbrico, otro para la puerta | 1 o 2 | 1-2 € | Laboratorio o compra |
| Receptor **RXB6** de 433 MHz, para el botón inalámbrico de la puerta | 1 | 2-5 € | Compra |
| Hilo rígido de 17,3 cm, para la antena del RXB6 | 1 | 0 € | Un trozo de cable de red sirve |
| LED y resistencia de 330 Ω, para la puerta | 1 | < 1 € | Laboratorio |
| Módulo de llama con salida digital DO | 1 | 3 €* | Laboratorio o compra |
| Sensor de agua analógico | 1 | 4 €* | Laboratorio o compra |
| Lámpara impresa en 3D, con el difusor | 1 | por ver | Laboratorio o servicio de impresión |
| 10 tornillos M3x8 allen (DIN 912): 6 para la lámpara y 4 para el sensor de gas | 1 | 1-2 € | Ferretería |
| 8 tornillos M3x12 avellanados (DIN 965), para las cajas de los nodos | 1 | 1-2 € | Ferretería |
| 4 patas adhesivas, para la lámpara | 1 | 1-2 € | Ferretería |
| Módulo de vibración con transistor incluido | 1 | 2-4 € | Compra |
| Módulo de zumbador **pasivo** con transistor, activado a nivel alto | 1 | 1-3 € | Laboratorio o compra |
| Cables Dupont hembra-hembra, 40 | 1 | 3-4 € | Compra |
| Protoboard pequeña con raíles de alimentación, para repartir 3V3 y G en la cocina | 1 | 1-2 € | Laboratorio o compra |
| Cables Dupont macho-hembra, 20 | 1 | 1-2 € | Compra |
| Cable Micro-USB **de datos**, para la ESP32 | 1 | 0 € | Seguramente haya uno en casa |
| Cable USB-C de datos, para las D1 Mini | 1 | 0 € | Seguramente haya uno en casa |
| Soldador, estaño y polímetro | 1 | 0 € | Prestados, laboratorio |
| Cargadores USB de 5 V y 1 A o más | 3 | 0 € | Sirven los de móvil |

Total aproximado comprándolo todo: 22-38 €, sin contar la impresión.

Ya disponibles: anillo LED CJMCU-2812, que parece de 12 LED (falta confirmarlo), una pantalla pequeña (falta el modelo) y un relé de 5 V, que [no hace falta](montaje.md#relé).

## Después

| Pieza | Precio | Nota |
|---|---|---|
| Módulo de gas | 3-6 € | MQ-4 si en casa hay gas natural; MQ-2 si hay butano o propano |
| Resistencias de 22 kΩ y 39 kΩ | < 1 € | Para el divisor del sensor de gas. Laboratorio |
| Módulo de voz DFPlayer Mini, altavoz y microSD | 6-12 € | Ampliación: diría «fuego en la cocina» en vez de solo pitar |

## Al elegir

- El módulo de llama debe tener pin **DO** y funcionar a **3,3 V**.
- El receptor de 433 MHz debe ser superheterodino, como el RXB6. Evita el verde barato (XY-MK-5V o MX-RM-5V): necesita 5 V y recibe peor. No hace falta el emisor.
- Si el botón inalámbrico que ya hay no se reconoce, compra uno de 433 MHz con chip EV1527. No lo compres antes de probar.
- El zumbador debe ser **pasivo**, para poder tocar melodías. Evita los de «low level trigger». Un zumbador pequeño puede quedarse corto en otra habitación: hay que probar el volumen en casa.
- El sensor de agua tipo peine se corroe si está siempre alimentado. Para el prototipo sirve.
- El módulo de gas necesita 5 V, de 10 a 15 minutos de calentamiento en cada encendido y al menos 48 horas de rodaje la primera vez.
