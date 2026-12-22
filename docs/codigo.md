# El código, archivo por archivo

Para leerlo con el código delante. El orden recomendado es el de este documento: primero las ideas, después el camino de un aviso y por último cada módulo. Los pines y los tiempos citados están todos en `src/config.h`.

## Cinco ideas para entenderlo todo

1. **Un programa por placa.** `src/nodos/` tiene un archivo para cada una: `pasillo`, `cocina` y `avisador`. El resto son módulos que esos programas usan. `platformio.ini` dice qué archivos entran en cada uno.
2. **Nada espera.** `loop()` da vueltas sin parar, cerca de mil por segundo. En cada vuelta, cada módulo mira la hora y decide si le toca hacer algo. No se usa `delay()` para esperar, porque mientras tanto la placa no se enteraría de nada. El `delay(1)` del final solo cede un momento al sistema.
3. **La hora se pasa como parámetro.** Casi todas las funciones reciben `ahora`, los milisegundos desde el encendido. Así toda la vuelta usa la misma hora, y las pruebas pueden inventarse el tiempo.
4. **El estado es privado.** Las variables `static` de un archivo solo se ven dentro de él. Desde fuera se usan las funciones de su `.h`.
5. **La lógica no toca la placa.** Los módulos que deciden (`protocolo`, `enlace`, `alertas`, `filtro`, `codigo433`, `melodias`) no usan nada de Arduino. Por eso se prueban en el ordenador.

## El camino de un aviso

Alguien pulsa el botón de la puerta:

| Paso | Dónde | Qué pasa |
|---|---|---|
| 1 | `pulsador.cpp` | El botón lleva 30 ms apretado: no es un rebote |
| 2 | `pasillo.cpp`, `llamar()` | El LED de la puerta parpadea y se pide el envío |
| 3 | `enlace.cpp`, `enlace_llamada()` | El aviso entra en la cola. En la siguiente vuelta sale con un número de secuencia nuevo |
| 4 | `protocolo.cpp` y `radio.cpp` | Se convierte en 16 bytes y se envía por ESP-NOW |
| 5 | `radio.cpp` del avisador | Llega y se guarda en una cola, porque la recepción se ejecuta en otra tarea |
| 6 | `avisador.cpp`, `recibir_mensajes()` | Se saca de la cola, se pasa a `alertas` y se responde con un ACK |
| 7 | `alertas.cpp` | Comprueba que no es repetido y pone el timbre como pendiente |
| 8 | `avisos.cpp` y `pantalla.cpp` | Luz, sonido, vibración y texto |
| 9 | `telegram.cpp` | Otra tarea lo envía al móvil |
| 10 | `enlace.cpp` del pasillo | Llega el ACK: el aviso está entregado y el LED de la puerta queda fijo 3 s |

Si el ACK no llega en 80 ms, el pasillo repite desde el paso 4 con **el mismo** número de secuencia. Por eso el avisador sabe que es una repetición y no llama dos veces.

## Archivos comunes

**`config.h`.** Pines, tiempos y umbrales de los tres nodos. Es lo único que se toca al cambiar el montaje. `HAY_LLAMA`, `HAY_PANTALLA` y similares activan cada pieza cuando está montada.

**`tipos.h`.** Las listas de nodos y de alertas. El orden de las alertas es su prioridad. `MASCARA(alerta)` da a cada alerta un bit, y así todas caben en un byte. `ES_LLAMADA` separa el timbre, que caduca, de los peligros, que no.

## `nodos/`

**`pasillo.cpp`.** Junta los dos botones posibles, el de 433 MHz y el de cable: los dos acaban en `llamar()`. También lleva la prueba de enlace: `prueba_update()` envía 100 llamadas, y espera a que se resuelva cada una antes de la siguiente.

**`cocina.cpp`.** En cada vuelta dice a `enlace` el estado de los tres sensores. Con `f`, `a` y `g` se simulan, y con `l` se leen para calibrar.

**`nodo_sensor.cpp`.** Lo que pasillo y cocina tienen igual: arrancar la radio, recoger los ACK, escribir la línea `RES` y encender el LED de la placa cuando hay conexión.

**`avisador.cpp`.** Une todo en la lámpara. Merece la pena leer `loop()` entero, porque es el resumen del sistema: recibir, mirar el botón, actualizar alertas, mostrarlas y avisar al móvil. Además:
- `piden_portal()`: con el botón apretado 3 s al encender, se abre la configuración.
- `recordar_nodos()`: guarda qué nodos existen. Si uno se estropea en un apagón, la lámpara lo nota al volver la luz.
- `enableLoopWDT()`: es un perro guardián. Si `loop()` se queda atascado 5 s, la placa se reinicia.

## `radio/`

**`protocolo.cpp`.** Convierte la estructura `mensaje_t` en 16 bytes y al revés. Los números se escriben byte a byte, sin copiar la estructura de golpe, para que las dos familias de placas los entiendan igual. Al recibir se comprueba todo: tamaño, marca, versión y que cada campo tenga un valor posible.

**`radio.cpp`.** Lo que cambia entre ESP32 y ESP8266 está solo aquí, dentro de `#if defined(ESP32)`. La función de recepción se ejecuta fuera de `loop()`, así que solo copia el mensaje a una cola. `BLOQUEAR` y `DESBLOQUEAR` evitan que las dos partes la toquen a la vez.

**`enlace.cpp`.** La parte más importante de los nodos: consigue que un aviso llegue aunque se pierdan mensajes.
- Solo hay un mensaje en curso (`en_vuelo`). Hasta que se confirma no sale el siguiente.
- `enlace_update()` repite cada 80 ms. Tras 4 fallos cambia de canal con `cambiar_de_canal()` y recorre del 1 al 13.
- Si no hay nada que contar, cada 10 s envía un latido para que la lámpara sepa que el nodo sigue vivo.
- Una llamada caduca a los 30 s (`caducado()`). Fuego, gas y agua no caducan.
- El campo `activas` va en todos los mensajes. Aunque se perdiera un aviso, el siguiente trae el estado completo.

## `control/`

**`alertas.cpp`.** Decide qué se muestra. Cada alerta tiene dos datos independientes:

| `activa` (la causa sigue) | `pendiente` (nadie la ha apagado) | Se ve |
|---|---|---|
| sí | sí | Parpadeo, sonido y vibración |
| no | sí | Lo mismo: que el fuego termine no borra el aviso |
| sí | no | Luz fija, sin sonido. A los 5 minutos vuelve a avisar |
| no | no | Nada |

- `alertas_recibir()` descarta repetidos comparando `arranque` y `secuencia`. El número de arranque hace falta porque un nodo reiniciado empieza a contar desde uno.
- `alertas_update()` detecta los nodos que llevan 35 s callados y apaga las llamadas a los 15 s.
- `alertas_aviso()` busca primero la pendiente más importante y, si no hay, la activa más importante.
- `alertas_apagar()` apaga solo la que se está viendo. Si no, se podría quitar una alerta que nadie ha visto.

## `actuadores/`

**`avisos.cpp`.** Anillo, vibración y zumbador. La tabla `PATRONES` tiene el color y el ritmo de cada alerta. El ritmo sale de una cuenta: tiempo desde que empezó el aviso, módulo la duración del ciclo.

**`melodias.cpp`.** Una tabla de notas por alerta. `melodias_tono()` responde a «¿qué nota toca en este milisegundo?».

**`pantalla.cpp`.** Solo se dibuja cuando cambia el aviso, porque enviar la imagen tarda unos 25 ms.

**`luz_llamada.cpp`.** El LED de la puerta, con tres estados: apagado, enviando y recibido.

## `sensores/`

**`filtro.cpp`.** Dos herramientas contra el ruido. `filtro_update()` acepta un cambio solo si se mantiene un tiempo. `filtro_histeresis()` usa dos umbrales, uno para encender y otro más bajo para apagar, y así una lectura que baila junto al límite no enciende y apaga sin parar.

**`pulsador.cpp`.** Usa la resistencia interna de la placa: suelto lee 1 y apretado, 0.

**`sensor_llama.cpp`, `sensor_agua.cpp`, `sensor_gas.cpp`.** Los tres tienen la misma forma: leer, filtrar y devolver sí o no. El agua se lee cada 200 ms, porque leer la entrada analógica sin pausa molesta a la radio. El gas no cuenta durante los primeros 15 minutos, mientras se calienta.

**`timbre433.cpp`.** Mide la señal del botón inalámbrico. Una interrupción apunta cuánto dura cada pulso y `loop()` los procesa después. El código aprendido se guarda en la memoria de la placa.

**`codigo433.cpp`.** Reconoce el botón sin saber su protocolo. Clasifica cada pulso en corto o largo, calcula con todos un número (la huella, con el algoritmo FNV-1a) y lo da por bueno si llega 2 veces seguidas. El ruido no se repite igual.

## `red/`

**`ajustes.cpp`.** Lee y guarda la configuración en la memoria permanente de la ESP32.

**`portal.cpp`.** Crea la red `SAVIA` con una página para configurarla. Se cierra a los 10 minutos si no hay ninguna alerta, reiniciando la placa. Solo acepta en el token y el chat los caracteres que pueden llevar, porque acaban dentro de una dirección web.

**`wifi_manager.cpp`.** Una máquina de estados: sin configurar, esperando, buscando, conectando y conectada. Mientras busca la red, la ESP32 cambia de canal y no oye a los nodos. Por eso mira un solo canal cada vez, unos 120 ms, y vuelve con ellos. Solo intenta conectarse cuando ha visto la red.

**`telegram.cpp`.** Envía los avisos en una tarea aparte: una conexión segura puede tardar segundos y no debe parar la lámpara. `portENTER_CRITICAL` protege los datos que comparten las dos tareas. Comprueba el certificado del servidor.

## Pruebas y herramientas

**`test/test_logica/test_main.cpp`.** Simula una casa en el ordenador: un nodo, el avisador y una radio que pierde mensajes. `avanzar(ms)` hace pasar el tiempo milisegundo a milisegundo. La prueba más completa pierde el 40 % de los mensajes y comprueba que llegan los 200 timbres, ni uno más ni uno menos. No prueban la radio real, los sensores ni el Wi-Fi: eso solo se ve en las placas.

**`herramientas/resumen.py`.** Lee lo guardado del monitor serie y calcula la tasa de entrega y las latencias.

**`.github/workflows/ci.yml`.** Con cada subida, GitHub compila los tres programas y pasa las pruebas.

## Preguntas para comprobar que se entiende

<details><summary>¿Por qué ESP-NOW y no Wi-Fi o MQTT?</summary>

Con Wi-Fi, un fallo del router dejaría la casa sin avisos. ESP-NOW comunica las placas directamente. El Wi-Fi se usa solo para el móvil, que es un extra.
</details>

<details><summary>Si ESP-NOW ya confirma los envíos, ¿para qué otro ACK?</summary>

Esa confirmación dice que la radio del otro lado recibió el mensaje, no que el programa lo procesara. Si la cola estuviera llena, se perdería sin saberlo. Además, no existe en los envíos a todos, que se usan para encontrar al avisador.
</details>

<details><summary>¿Qué pasa si se pierde el ACK y no el mensaje?</summary>

El nodo repite con la misma secuencia. El avisador ve que ya lo tiene, no avisa otra vez y vuelve a confirmar.
</details>

<details><summary>¿Y si se reinicia la lámpara durante un fuego?</summary>

El siguiente mensaje de la cocina, como mucho unos 10 s después, trae el fuego en `activas` y la alerta vuelve a saltar. Lo que se pierde es un aviso cuya causa ya había terminado y que nadie había apagado.
</details>

<details><summary>¿Qué pasa cuando se cae el router?</summary>

Las alertas locales siguen. La lámpara se queda en el canal de siempre y cada 2 s se asoma a otro, unos 120 ms, para ver si la red ha vuelto. Un aviso que llegue justo entonces se retrasa unas décimas, porque el nodo lo repite cada 80 ms.
</details>

<details><summary>¿Por qué se restan los tiempos en vez de comparar con una hora de fin?</summary>

`millis()` vuelve a cero a los 49 días. La resta `ahora - inicio` con números sin signo sigue dando bien al pasar por ese punto. Hay una prueba para ello.
</details>

<details><summary>¿Qué puede fallar que el sistema no detecte?</summary>

Un sensor desconectado se lee como «sin peligro», salvo el de gas. Un apagón deja sin aviso, porque no hay batería. Y los mensajes no van cifrados: alguien cercano podría falsificarlos.
</details>

<details><summary>¿Por qué 80 ms, 10 s y 35 s?</summary>

80 ms deja margen de sobra a un ACK que suele tardar pocos milisegundos; hay que confirmarlo con las medidas. El latido de 10 s ocupa poco la radio. 35 s son tres latidos y un margen, para no dar por perdido un nodo por un fallo puntual.
</details>
