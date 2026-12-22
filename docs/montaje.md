# Montaje y puesta en marcha

Ve paso a paso y no pases al siguiente hasta que el anterior funcione: así, si algo falla, será lo último que has conectado. Los pines están en [conexiones](conexiones.md) y lo que falta por conseguir, en [compra](compra.md).

**Siempre:** desconecta el USB antes de tocar cables. Nada de este montaje se conecta a la red eléctrica.

## 1. Preparar el ordenador

1. Instala [Git](https://git-scm.com/downloads) y [VS Code](https://code.visualstudio.com/) con la extensión PlatformIO.
2. Descarga el proyecto con Git, para poder guardar tus cambios y saber qué versión probaste:

   ```
   git clone https://github.com/mario-reyes-morales/savia
   cd savia
   git config user.name "Tu nombre"
   git config user.email "tu correo"
   ```

   Si no quieres publicar tu correo, usa el que termina en `@users.noreply.github.com`: está en GitHub, en Settings > Emails. La primera vez que subas algo con `git push` se abrirá el navegador para iniciar sesión. Si solo quieres echar un vistazo, vale «Code» > «Download ZIP», pero así no podrás guardar versiones.
3. Abre la carpeta en VS Code. La primera vez tarda varios minutos, porque descarga las herramientas.
4. Los comandos `pio` se escriben en el terminal de PlatformIO: icono del terminal en la barra inferior, «PlatformIO: New Terminal». En un terminal normal de Windows no se reconocen.
5. Conecta una placa y escribe `pio device list`. La D1 Mini aparece como CH340 y la ESP32 como CP2102. Apunta el puerto de cada una.
   - La D1 Mini va con un cable USB-C.
   - La ESP32 lleva Micro-USB. Enchúfalo en **la propia ESP32**: el USB de la placa de expansión morada parece servir solo para alimentar. No enchufes los dos a la vez.
6. Si no aparece, prueba otro cable: muchos cables USB solo cargan. Si sigue igual, falta el controlador CH340 o CP210x.
7. Pega una etiqueta en cada placa: PASILLO, COCINA, AVISADOR.

## 2. Probar la radio, sin montar nada

1. Carga el avisador en la ESP32 y el pasillo en una D1 Mini:

   ```
   pio run -e avisador -t upload --upload-port COM3
   pio run -e pasillo -t upload --upload-port COM4
   ```

2. Abre un monitor por placa: `pio device monitor -e avisador -p COM3`, y lo mismo con el pasillo.
3. Escribe `t` en el del pasillo.

| Dónde | Qué debe salir |
|---|---|
| Pasillo, al arrancar | `RES,tipo,secuencia,...` y su LED encendido a los pocos segundos |
| Pasillo, tras la `t` | `RES,evento,...,1,...` (el 1 es «entregado») |
| Avisador | `TIMBRE` y, a los 15 s, `Sin alertas` |

Si no llega: acerca las placas a un metro, reinicia las dos con su botón y comprueba que cada una lleva su programa.

## 3. Soldar los pines

Las D1 Mini vienen con las tiras de pines sueltas. Para la prueba anterior no hacen falta, pero sí para conectar cualquier pieza: meter los pines en los agujeros sin soldar da falsos contactos.

1. Suelda las tiras en dos D1 Mini, la del pasillo y la de la cocina, con la placa desenchufada. Clava antes las tiras en una protoboard: así quedan rectas.
2. Comprueba con el polímetro que 3V3 y G no se tocan, ni tampoco dos pines vecinos.
3. Vuelve a cargar el programa y repite la prueba de la `t`.

El botón de la lámpara y los cables del anillo quizá también haya que soldarlos. Suelda en un sitio ventilado y lávate las manos después. Si nunca lo has hecho, practica antes con una de las dos placas de repuesto o pide ayuda en el laboratorio.

## 4. Montar el avisador

Añade una pieza cada vez. Para provocar una alerta, escribe `t` en el pasillo.

1. **Botón «Apagar alarma»** entre P25 y GND. Al pulsarlo se quita el timbre.
2. **Anillo LED.** Al encender hace rojo, verde y azul, y el timbre se ve blanco.
   - No se enciende: revisa que el cable de datos esté en DI y no en DO.
   - Colores cambiados: cambia `NEO_GRB` por `NEO_RGB` en `src/actuadores/avisos.cpp`.
   - Se enciende solo una parte: ajusta `ANILLO_NUM_LEDS`.
3. **Vibración** en P26. Vibra al ritmo de la luz.
4. **Zumbador** en P32. El timbre hace ding-dong. Si da siempre el mismo tono, es un zumbador activo y no sirve. Si no calla nunca, es de los que se activan a nivel bajo.
5. **Pantalla.** Mira [cómo activarla](#pantalla).

## 5. Montar el pasillo

Es el timbre de la casa. Empieza por el botón inalámbrico y, si no se puede leer, usa el pulsador.

### Botón inalámbrico de 433 MHz

1. Conecta el receptor RXB6 como dice [conexiones](conexiones.md#botón-inalámbrico-de-la-puerta), alimentado a **3V3**.
2. Pon `HAY_TIMBRE_433` a `1` en `src/config.h` y vuelve a cargar el pasillo.
3. Abre su monitor, escribe `c` y llama al timbre, con el botón a unos metros.
4. Si sale `aprendido`, ya está: queda guardado aunque se desenchufe. Llama otra vez y la lámpara debe avisar.
5. Llama 20 veces desde la puerta y apunta cuántas avisa.

| Si pasa esto | Prueba |
|---|---|
| `no se ha repetido ningun codigo` | Repite más cerca y mantén pulsado el botón. Si sigue igual, escribe `d` y llama varias veces: la línea `RF,...` que sale sirve para ajustar el programa |
| Con `d` sale `RF,0` o muy pocos pulsos | Revisa DATA, la alimentación y la antena |
| Con `d` salen muchos pulsos, pero no cambian al llamar | Puede que el botón no use OOK. Prueba con un botón EV1527 de 433 MHz, que sirve con el mismo receptor; el pulsador con cable queda como último recurso |
| Aprende, pero luego no avisa nunca | Escribe `c` y vuelve a llamar. Si pone `distinto del anterior`, el código cambia en cada pulsación y no sirve: usa también un botón EV1527 |
| Aprende, pero a veces no avisa | Acerca el nodo a la puerta y revisa la antena |
| Avisa sin que llame nadie | Vuelve a aprenderlo: pudo guardar otro mando cercano. Si sigue, sube `RF_REPETICIONES` a 3 |

### Pulsador con cable

1. **Pulsador** entre D2 y G. Al pulsarlo debe pasar lo mismo que con la `t`.
2. **LED de llamada** en D1, con su resistencia. Al llamar parpadea y enseguida queda fijo 3 s. Suele ser tan rápido que el parpadeo no se ve.
3. Apaga la lámpara y llama: el LED debe parpadear sin quedarse fijo, y apagarse a los 30 s.
4. Pulsa varias veces seguidas: el ding-dong empieza de nuevo cada vez.

## 6. Montar la cocina

1. Carga el programa: `pio run -e cocina -t upload --upload-port COM5`.
2. Sin sensores, prueba con `f`, `a` y `g` en su monitor. Cada tecla pone la alerta, y otra vez la misma tecla la quita. Después hay que apagarla en el avisador.
3. Conecta un sensor, con los cables de alimentación [repartidos en una protoboard](conexiones.md#cocina-d1-mini), pon su línea a `1` en `src/config.h` (`HAY_LLAMA`, `HAY_AGUA` o `HAY_GAS`) y vuelve a cargar.
4. Escribe `l` para ver las lecturas.

**Agua.** Apunta la lectura en seco y mojado. Pon `AGUA_ENCIENDE` a dos tercios del camino entre las dos y `AGUA_APAGA` a un tercio.

**Llama.** Gira el tornillo del módulo hasta que su LED se encienda solo con la llama. Usa una vela sobre un plato, a unos 50 cm, lejos de cortinas y papeles, con agua a mano y sin dejarla sola. Prueba también con sol y con la luz de la cocina, que pueden engañarlo. Si avisa al revés, cambia `LLAMA_NIVEL_ON`.

**Gas.** Antes de unirlo a D6, mide el divisor con el polímetro: nunca más de 3,3 V. Necesita 48 horas de rodaje la primera vez y 15 minutos en cada encendido. **No lo pruebes abriendo el gas de la cocina.** Este prototipo no sustituye a un detector homologado.

## 7. Avisos al móvil

Es opcional. Los pasos están en el [README](../README.md#avisos-al-móvil).

## 8. Dejarlo montado

1. Alimenta cada placa con su cargador USB.
2. Pon cada nodo en su sitio y lanza la prueba de enlace con `p` desde el pasillo, conectado a un portátil.
3. Desenchufa un nodo. A los 35 s el avisador debe indicar «nodo perdido».
4. Desenchufa y vuelve a enchufar la lámpara: a los pocos segundos los nodos se conectan solos.
5. Mete el avisador en la lámpara cuando todo funcione fuera. Deja acceso al USB y al botón. Cambia las protoboards por empalmes soldados y aislados: un cable suelto dentro de una caja no se ve. Coloca la placa antes que el botón y el zumbador. Si montas el sensor de gas, va atornillado: no uses silicona cerca, porque sus vapores pueden dañarlo.

## Pantalla

El programa está preparado para una OLED de 128x64 por I2C, la más habitual entre las pequeñas. Está desactivado hasta confirmar el modelo. La imagen es una simulación:

![Pantallas de cada alerta](pantalla.png)

| Si la tuya tiene | Es | Qué hacer |
|---|---|---|
| 4 patillas (GND, VCC, SCL, SDA) y unos 0,96" | OLED SSD1306 | Pon `HAY_PANTALLA` a `1` en `src/config.h` |
| 4 patillas y unos 1,3" | OLED SH1106, normalmente | Lo mismo, y cambia el modelo en `src/actuadores/pantalla.cpp` |
| 7 u 8 patillas (SCK, SDA/MOSI, CS, DC, RES...) | SPI, a menudo de color | Falta programarla: hace falta saber el modelo |
| 16 patillas, o 4 con una placa detrás y letras sobre fondo azul o verde | LCD de texto | Falta programarla |

Mira el orden de las patillas en la propia placa: GND y VCC cambian de sitio según el fabricante. Conéctala a 3V3, con SDA en P21 y SCL en P22. Si la imagen sale desplazada o con ruido en un borde, prueba con el otro modelo de OLED.

## Relé

El diseño no lo necesita. Tiene sentido como ampliación: encender un aparato **de baja tensión** (5 o 12 V) con su propia fuente, por ejemplo un vibrador para debajo de la almohada que avise de noche a quien no oye. **Nunca con aparatos enchufados a la red de 230 V.**

- El pin reservado es P33. El código no está hecho.
- La bobina necesita 5 V y no se puede alimentar desde un pin. Tiene que ser un módulo con transistor, no el relé suelto.
- Muchos módulos de 5 V no responden bien a los 3,3 V de la ESP32: algunos se quedan siempre activados. Hay que probar el tuyo. Si falla, se intercala un transistor.
- Hace ruido y se desgasta, así que se activaría de forma continua durante la alerta, no al ritmo de la luz.
