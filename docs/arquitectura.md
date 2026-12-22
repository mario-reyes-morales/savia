# Arquitectura

```mermaid
flowchart LR
  T[Botón de la puerta<br/>433 MHz o con cable] --> P[Pasillo<br/>D1 Mini]
  S[Llama, agua, gas] --> C[Cocina<br/>D1 Mini]
  P -- ESP-NOW --> A[Avisador<br/>ESP32]
  C -- ESP-NOW --> A
  A -. ACK .-> P
  A -. ACK .-> C
  A --> L[Anillo LED, vibración y zumbador]
  A -. pendiente .-> D[Pantalla]
  B[Botón «Apagar alarma»] --> A
  A -. Wi-Fi .-> M[Telegram en el móvil]
```

## Decisiones

| Decisión | Motivo |
|---|---|
| ESP32 en el avisador | Es el nodo con más trabajo: luz, sonido, vibración, Wi-Fi y avisos al móvil. |
| D1 Mini en los sensores | Son pequeñas, ya las tenemos y sobran dos de repuesto. |
| ESP-NOW | Las alertas dentro de casa funcionan aunque se caigan el router o Internet. |
| Confirmación propia (ACK) | Que ESP-NOW entregue un mensaje a la radio no garantiza que el programa lo procese. |
| Lógica separada de la placa | Se prueba en el ordenador, con pérdidas simuladas, sin montar nada. |

## Módulos

Cada módulo es un par `.h` y `.cpp` con funciones que empiezan por su nombre: `xxx_init()` al arrancar y `xxx_update()` o similar en cada vuelta de `loop()`.

| Carpeta | Módulo | Función |
|---|---|---|
| `src/` | `config.h`, `tipos.h` | Pines, tiempos, umbrales y tipos comunes |
| `nodos/` | `pasillo`, `cocina`, `avisador` | Programa principal de cada placa |
| | `nodo_sensor` | Lo que comparten pasillo y cocina |
| `radio/` | `protocolo` | Convierte un mensaje en 16 bytes y al revés |
| | `radio` | ESP-NOW en ESP32 y ESP8266 |
| | `enlace` | ACK, reintentos y búsqueda de canal |
| `sensores/` | `sensor_llama`, `sensor_agua`, `sensor_gas` | Un módulo por sensor |
| | `timbre433`, `codigo433` | Botón inalámbrico: captura la señal y reconoce su código |
| | `pulsador`, `filtro` | Botón y filtros contra rebotes y ruido |
| `control/` | `alertas` | Prioridades, apagado y nodos perdidos |
| `actuadores/` | `luz_llamada` | LED que confirma la llamada en la puerta |
| | `avisos` | Anillo LED, vibración y zumbador |
| | `melodias` | Sonido de cada alerta |
| | `pantalla` | Texto e icono, para una OLED de 128x64. Desactivado hasta confirmar el modelo |
| `red/` | `ajustes`, `portal`, `wifi_manager`, `telegram` | Configuración, Wi-Fi y avisos al móvil |

`protocolo`, `enlace`, `filtro`, `codigo433`, `alertas` y `melodias` no dependen de la placa: por eso se pueden probar en el ordenador.

## Wi-Fi y móvil

Es opcional. Sin Wi-Fi, las alertas dentro de casa funcionan igual.

La ESP32 usa la misma radio para el Wi-Fi y para ESP-NOW, así que ambos comparten canal. Al conectarse adopta el del router y los nodos la encuentran solos. Si se cae el router, sigue en ese canal y busca la red a ratos: mira un solo canal durante unos 120 ms, vuelve con los nodos y 2 s después mira el siguiente. En ese hueco no oye a los nodos, pero ellos repiten cada 80 ms y no se rinden hasta los 320 ms. En la simulación, el peor retraso queda por debajo de 0,3 s. Falta medirlo en las placas.

Hay dos casos en los que un aviso puede tardar más, unos segundos, porque los nodos tienen que buscar el canal: al encender la lámpara y cuando el router vuelve en un canal distinto. Si la red aparece pero la clave no vale, los intentos se espacian a 2 minutos.

Los mensajes de Telegram salen desde una tarea aparte. Primero va la alerta más importante. Si no hay conexión se reintenta durante 10 minutos, o 1 minuto si es el timbre.

## Comportamiento de las alertas

Prioridad, de mayor a menor: fuego, gas, agua, timbre, nodo perdido. Si coinciden varias, se muestra la más prioritaria.

| Alerta | Color | Encendido / apagado | Vibra | Sonido |
|---|---|---|---|---|
| Fuego | Rojo anaranjado | 250 / 250 ms | Sí | Tres pitidos largos y pausa |
| Gas | Magenta | 1200 / 300 ms | Sí | Cuatro pitidos cortos y pausa |
| Agua | Azul | 500 / 500 ms | Sí | Dos gotas |
| Timbre | Blanco | 1000 / 1000 ms | Sí | Ding-dong |
| Nodo perdido | Ámbar | 200 / 2800 ms | Con el sonido | Dos notas graves cada 20 s |

La vibración sigue el ritmo de la luz, salvo en «nodo perdido», que solo vibra con sus dos notas para no molestar. El sonido lleva el suyo y solo se oye hasta apagar la alarma.

**Sonidos.** Se parecen a lo que avisan (ding-dong, gotas) o a alarmas conocidas: el fuego usa el ritmo de tres pitidos de las señales de evacuación (ISO 8201) y el gas uno parecido al de los detectores de monóxido. El fuego mezcla 520 Hz, que oye mejor quien ha perdido audición, y 2600 Hz, que es más fuerte en un zumbador pequeño. Son provisionales hasta oírlos en el zumbador real.

**Colores.** Se eligieron simulando los tres tipos de daltonismo (protanopia, deuteranopia y tritanopia, modelo de Machado de 2009) y midiendo la distancia entre cada par de colores en el diagrama u'v'. Con el gas en naranja, como estaba antes, fuego y gas quedaban casi iguales (distancia de 0,00). En magenta, la menor distancia entre dos alertas cualesquiera es de 0,04. Es un cálculo: falta comprobarlo con el anillo y el difusor reales, y mejor aún con personas con daltonismo. Aun así, el color nunca es la única señal.

- **Botón «Apagar alarma»:** apaga solo la alerta que se está mostrando. Si hay otra pendiente, aparece a continuación.
- **Timbre:** avisa 15 s o hasta apagarlo. Cada nueva llamada vuelve a empezar el ding-dong y los 15 s. Mantener el botón apretado cuenta como una sola llamada. El LED de la puerta parpadea mientras se envía y queda fijo 3 s cuando la lámpara lo recibe: indica que el aviso ha llegado, no que alguien vaya a abrir.
- **Fuego, gas y agua:** parpadean hasta apagar la alarma, aunque la causa desaparezca, para que no pasen inadvertidas. Si se apaga y la causa sigue, la luz queda fija y vuelve a parpadear a los 5 minutos.
- **Nodo perdido:** si un nodo no da señales en 35 s, destello ámbar corto y dos notas graves con vibración cada 20 s. Se borra solo cuando el nodo vuelve. El avisador recuerda los nodos que ha oído alguna vez, también después de un apagón. Si se pierde un segundo nodo, vuelve a avisar.

Los parpadeos no pasan de 2 por segundo, por debajo del límite de 3 destellos por segundo de las WCAG.

### Botón inalámbrico de 433 MHz

No hace falta conocer el protocolo del botón. El nodo mide la duración de cada pulso, los clasifica en cortos y largos, y resume cada trama en una huella. En modo aprendizaje guarda en la placa la primera que llega 2 veces seguidas. Después, cuando la vuelve a oír, avisa como «timbre».

- Una llamada larga cuenta una sola vez: hace falta 1 s de silencio para que cuente otra.
- Solo sirve si el botón transmite encendiendo y apagando la señal (OOK), lo más habitual en timbres sencillos, y siempre con el mismo código. Si usa FSK o un código que cambia, el RXB6 no vale y se usa el pulsador con cable.
- El código no es secreto: cualquiera con un transmisor podría imitarlo. Es así también con el timbre original.

### Añadir otra llamada

El timbre con cable que ya hay en casa y el telefonillo podrían avisar por separado, cada uno con su sonido y su color. El programa admite 8 alertas y usa 5. Los pasos son:

1. `src/tipos.h`: añadir, por ejemplo, `ALERTA_TELEFONILLO` justo después de `ALERTA_TIMBRE`, e incluirla en `ES_LLAMADA`. Con eso ya dura 15 s y caduca igual que el timbre.
2. Darle nombre en `control/alertas.cpp`, color en `actuadores/avisos.cpp`, melodía en `actuadores/melodias.cpp` y dibujo en `actuadores/pantalla.cpp`. Las tablas siguen el orden de `tipos.h`.
3. Escribir en `sensores/` el módulo que la detecta y llamar a `enlace_llamada()` desde su nodo.
4. Volver a cargar los tres programas, porque cambian los números del protocolo.

La detección se haría sin tocar los cables de esos aparatos: por ejemplo, con un micrófono junto al altavoz o un sensor de luz sobre su piloto. Depende de cada aparato.

## Fases

| Fase | Código | Probado en placas |
|---|---|---|
| 1. Timbre simulado entre dos placas | Hecho | No |
| 2. Pulsador, anillo LED, vibración y botón «Apagar alarma» | Hecho | No |
| 2b. Zumbador con un sonido por alerta | Hecho | No |
| 2c. Pantalla | Hecho para OLED I2C, falta confirmar el modelo | No |
| 3. Sensores de llama, agua y gas | Hecho, falta calibrar | No |
| 4. Wi-Fi, portal y Telegram | Hecho | No |
| 5. Medidas de latencia y fiabilidad | Herramienta hecha | No |
| 5b. Botón inalámbrico de la puerta | Hecho, falta comprobar su señal | No |
| 6. Avisar también del timbre o el telefonillo que ya hay en casa | Ampliación, depende de los aparatos | No |

## Limitaciones conocidas

- Los mensajes van sin cifrar ni autenticar: alguien cercano con otra placa podría falsificar una alerta. Es una ampliación posible.
- Un sensor de llama con el cable suelto se lee como «sin fuego». El sistema detecta la caída de un nodo, no la de un sensor.
- Con un apagón no hay avisos: ningún nodo lleva batería.
- Si el avisador se apaga, no hay aviso. Los nodos de sensores solo lo indican apagando su LED.
- El sensor de llama ve luz infrarroja, así que el sol o una lámpara pueden engañarlo.
- El token de Telegram y la clave del Wi-Fi se guardan sin cifrar en la memoria de la ESP32. Quien tenga la placa en la mano puede leerlos.
- La clave del portal es pública, porque está en el código. El portal solo se abre pulsando el botón al encender o desde el monitor serie, y se cierra solo a los 10 minutos.
