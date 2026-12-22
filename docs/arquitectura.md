# Arquitectura

```mermaid
flowchart LR
  T[Pulsador o timbre] --> P[Pasillo<br/>D1 Mini]
  S[Llama, agua, gas] --> C[Cocina<br/>D1 Mini]
  P -- ESP-NOW --> A[Avisador<br/>ESP32]
  C -- ESP-NOW --> A
  A -. ACK .-> P
  A -. ACK .-> C
  A --> L[Anillo LED y vibración]
  B[Botón enterado] --> A
  A -. fase 4 .-> M[Aviso al móvil]
```

## Decisiones

| Decisión | Motivo |
|---|---|
| ESP32 en el avisador | Es el nodo con más trabajo: luz, vibración y, más adelante, Wi-Fi y avisos al móvil. |
| D1 Mini en los sensores | Son pequeñas, ya las tenemos y sobran dos de repuesto. |
| ESP-NOW | Las alertas dentro de casa funcionan aunque se caigan el router o Internet. |
| Confirmación propia (ACK) | Que ESP-NOW entregue un mensaje a la radio no garantiza que el programa lo procese. |
| Lógica separada de la placa | Se prueba en el ordenador, con pérdidas simuladas, sin montar nada. |

## Comportamiento de las alertas

Prioridad, de mayor a menor: fuego, gas, agua, timbre, nodo perdido. Si coinciden varias, se muestra la más prioritaria.

- **Timbre:** parpadea en blanco 15 s o hasta confirmarlo.
- **Fuego, gas y agua:** parpadean hasta confirmarlas, aunque la causa desaparezca, para que no pasen inadvertidas. Si se confirman y la causa sigue, la luz queda fija y vuelve a parpadear a los 5 minutos.
- **Nodo perdido:** si un nodo no da señales en 35 s, destello morado corto sin vibración. Se borra solo cuando el nodo vuelve. Solo se vigilan los nodos que ya han hablado alguna vez, salvo que se indique `NODOS_ESPERADOS`.

Los parpadeos no pasan de 2 por segundo, por debajo del límite de 3 destellos por segundo de las WCAG.

## Fases

1. Pulsador simulado y aviso entre dos placas. Código hecho; falta probarlo en las placas.
2. Pulsador, anillo LED, vibración y botón de confirmar.
3. Sensores de la cocina: llama y agua primero, gas después.
4. Avisos al móvil desde la ESP32.
5. Medidas de latencia, fiabilidad y recuperación.
6. Timbre y telefonillo reales, y caja difusora impresa en 3D.

## Limitaciones conocidas

- Los mensajes van sin cifrar ni autenticar: alguien cercano con otra placa podría falsificar una alerta. Es una ampliación posible.
- Un sensor de llama con el cable suelto se lee como «sin fuego». El sistema detecta la caída de un nodo, no la de un sensor.
- Si el avisador se apaga, no hay aviso. Los nodos de sensores solo lo indican apagando su LED.
- El sensor de llama ve luz infrarroja, así que el sol o una lámpara pueden engañarlo.
