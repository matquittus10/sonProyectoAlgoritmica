# Caso de Ejemplo Paso a Paso para la Exposición

Este documento presenta un **caso práctico real y completo** usando el escenario precargado **"Turno Mañana (Hora Pico, N=16)"** del sistema, con los **números exactos** que el programa calcula y anima en vivo durante la exposición.

---

## Contexto del Escenario

Una empresa de distribución urbana inicia el **Turno Mañana** (`08:00` a `16:00`), dividido en **$N = 16$ franjas horarias de 30 minutos**. Al mediodía se acerca un pico fuerte de pedidos, hay **$M = 12$ pedidos pendientes** ordenados por prioridad/zona que deben despacharse desde el **Almacén Central (Nodo `0`)**, y el tráfico en el centro de la ciudad está congestionado.

```mermaid
flowchart LR
    P1["Paso 1: Segment Tree\nConsulta [6, 11] -> 196 ped, pico 42\nDecide K = 5 repartidores"]
    P2["Paso 2: Busqueda Binaria\n12 pedidos en K = 5 repartidores\nCapacidad optima C* = 58 (8 iters)"]
    P3["Paso 3: Dijkstra\nRutas optimas con trafico\nDesvio automatico por anillo sur"]

    P1 --> P2 --> P3
```

---

## Paso 0 — Punto de Partida en la Aplicación

1. Ejecutar `mingw32-make run`.
2. Verificar en el **Panel de Control** (izquierda) que está seleccionado el escenario:  
   **`Turno Manana (Hora Pico, N=16)`**.
3. En la pantalla **`Resumen / Flujo Integrado`** se ve el panorama general de los 3 módulos y el mapa urbano con los 12 nodos (`0` = Almacén Central, `1..11` = zonas de entrega) y 25 calles dirigidas.

---

## Paso 1 — Módulo 1: Monitoreo de Demanda en Tiempo Real (`Segment Tree`)

**Clic en el menú lateral:** `1. Demanda (Segment Tree)`

### 1.1 Datos cargados (16 franjas horarias)
| Índice | `0` | `1` | `2` | `3` | `4` | `5` | **`6`** | **`7`** | **`8`** | **`9`** | **`10`** | **`11`** | `12` | `13` | `14` | `15` |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **Hora** | 08:00 | 08:30 | 09:00 | 09:30 | 10:00 | 10:30 | **11:00** | **11:30** | **12:00** | **12:30** | **13:00** | **13:30** | 14:00 | 14:30 | 15:00 | 15:30 |
| **Pedidos** | 4 | 6 | 9 | 11 | 14 | 18 | **24** | **31** | **38** | **42** | **35** | **26** | 17 | 13 | 10 | 7 |

Cada nodo del **Segment Tree** almacena `{suma, maximo}` de su subrango `[izq, der]`. Por ejemplo, la raíz (nodo `1`, rango `[0, 15]`) guarda `S:285 | M:42`.

### 1.2 Consulta de rango crítico: `query(6, 11)` (`11:00` a `13:30`)
- **En la interfaz:** dejar `L = 6 (11:00)` y `R = 11 (13:30)` y presionar **`Animar query(L, R)`**.
- **Cómo funciona paso a paso en la animación:**
  1. Empieza en la raíz `Nodo 1 [0, 15]` → **solape parcial (amarillo)** → baja a sus dos hijos `[0, 7]` y `[8, 15]`.
  2. En el subárbol izquierdo `[0, 7]`:
     - `[0, 3]` está totalmente fuera de `[6, 11]` → **descartado (gris)** en 1 paso (se podan 4 franjas de golpe).
     - `[4, 7]` tiene solape parcial → descarta `[4, 5]` (**gris**) e **incluye `[6, 7]` (verde)** aportando `S:55, M:31`.
  3. En el subárbol derecho `[8, 15]`:
     - **`[8, 11]` está 100% contenido en `[6, 11]`** → **incluido (verde)** inmediatamente sin seguir bajando, aportando `S:141, M:42`.
     - `[12, 15]` queda fuera → **descartado (gris)**.
  4. Al combinar ambos resultados incluidos:
     - **Total acumulado (`sum`):** $55 + 141 = \mathbf{196}$ pedidos.
     - **Pico máximo (`max`):** $\max(31, 42) = \mathbf{42}$ pedidos (franja `12:30`).
     - **Nodos visitados:** solo **9 nodos** ($O(\log N)$).
- **Decisión operativa:** Con 196 pedidos acumulados y un pico de 42 ($\ge 35$), el sistema sugiere activar **$K = 5$ repartidores** (4 por volumen + 1 de refuerzo por pico).

### 1.3 Actualización en tiempo real: `update(9, +10)` (opcional en vivo)
- **En la interfaz:** hacer clic sobre la barra `[9] 12:30` (42 pedidos), ingresar `+10` (o presionar `+5` dos veces) y observar la animación:
  - El algoritmo desciende por **una sola rama** desde la raíz `[0, 15]` → `[8, 15]` → `[8, 11]` → `[8, 9]` → hoja `[9]` (**cyan**), cambia `42` a `52`, y sube recalculando `suma` y `maximo` solo en esos **5 nodos ancestros** (**verde brillante**) en $O(\log N)$.
  - *(Si quieres continuar con el ejemplo exacto de $K = 5$, vuelve a dejar la franja `[9]` en `42` o presiona **`Usar K sugerido en Modulo 2 ->`**).*

### 1.4 Conexión al siguiente módulo
- Presionar **`Usar K sugerido en Modulo 2 ->`**: el sistema transfiere **$K = 5$** al balanceador y ejecuta automáticamente el Módulo 2.

---

## Paso 2 — Módulo 2: Balanceo de Carga (`Búsqueda Binaria en la Respuesta`)

**Pantalla actual:** `2. Carga (Busqueda Binaria)` con **$M = 12$ pedidos** y **$K = 5$ repartidores**.

### 2.1 Pedidos pendientes en orden contiguo
| # | Código | Peso $w_i$ | Nodo Destino | Zona |
| :-: | :---: | :-: | :-: | :--- |
| 1 | `PED-01` | 14 | `4` | Norte (Miraflores) |
| 2 | `PED-02` | 22 | `7` | Parque Industrial |
| 3 | `PED-03` | 18 | `10` | Zona Este |
| 4 | `PED-04` | 25 | `5` | Centro (Prado) |
| 5 | `PED-05` | 16 | `8` | Sopocachi |
| 6 | `PED-06` | **30** | `11` | Calacoto |
| 7 | `PED-07` | 12 | `2` | Plaza Centro |
| 8 | `PED-08` | 28 | `6` | Mercado Central |
| 9 | `PED-09` | 20 | `9` | Obrajes |
| 10 | `PED-10` | 15 | `11` | Calacoto |
| 11 | `PED-11` | 24 | `10` | Zona Este |
| 12 | `PED-12` | 19 | `8` | Sopocachi |

- **Límite inferior:** `low` = $\max(w_i) = \mathbf{30}$ (ningún repartidor puede llevar menos que `PED-06`).
- **Límite superior:** `high` = $\sum w_i = \mathbf{243}$ (un solo repartidor cargaría todo).

### 2.2 Ejecución paso a paso de `obtener_respuesta` (8 iteraciones)
Presionar **`Animar Busqueda Binaria`** y observar cómo la recta superior `[izq, der]` se parte a la mitad en cada iteración mientras los carriles inferiores simulan `factibilidad(mid)` en $O(M)$:

| Iteración | Rango `[izq, der]` | `mid` probado | Resultado `factibilidad(mid)` | Decisión |
| :-: | :---: | :-: | :---: | :--- |
| 1 | `[30, 243]` | `136` | **FACTIBLE** (usa 2 repartidores $\le 5$) | `der = 136` |
| 2 | `[30, 136]` | `83` | **FACTIBLE** (usa 4 repartidores $\le 5$) | `der = 83` |
| 3 | `[30, 83]` | `56` | **INFACTIBLE** (necesita 6 $> 5$) | `izq = 57` |
| 4 | `[57, 83]` | `70` | **FACTIBLE** (usa 5 repartidores $\le 5$) | `der = 70` |
| 5 | `[57, 70]` | `63` | **FACTIBLE** (usa 5 repartidores $\le 5$) | `der = 63` |
| 6 | `[57, 63]` | `60` | **FACTIBLE** (usa 5 repartidores $\le 5$) | `der = 60` |
| 7 | `[57, 60]` | `58` | **FACTIBLE** (usa 5 repartidores $\le 5$) | `der = 58` |
| 8 | `[57, 58]` | `57` | **INFACTIBLE** (necesita 6 $> 5$) | `izq = 58` (converge: `izq == der`) |

### 2.3 Resultado óptimo: $C^* = 58$
En solo **8 iteraciones** (en lugar de probar 214 capacidades una por una), el algoritmo encuentra la menor carga máxima posible ($C^* = 58$) y asigna los lotes contiguos:

| Repartidor | Bloque contiguo de pedidos | Carga total | Destinos asignados (nodos) |
| :---: | :--- | :-: | :--- |
| **Repartidor 1** | `PED-01` (14), `PED-02` (22), `PED-03` (18) | **54** / 58 | `4` (Miraflores), `7` (P. Industrial), `10` (Zona Este) |
| **Repartidor 2** | `PED-04` (25), `PED-05` (16) | **41** / 58 | `5` (Prado), `8` (Sopocachi) |
| **Repartidor 3** | `PED-06` (30), `PED-07` (12) | **42** / 58 | `11` (Calacoto), `2` (Plaza Centro) |
| **Repartidor 4** | `PED-08` (28), `PED-09` (20) | **48** / 58 | `6` (Mercado Central), `9` (Obrajes) |
| **Repartidor 5** | `PED-10` (15), `PED-11` (24), `PED-12` (19) | **58** / 58 | `11` (Calacoto), `10` (Zona Este), `8` (Sopocachi) |

### 2.4 Conexión al siguiente módulo
- Presionar **`Despachar Lotes en Modulo 3 ->`** para calcular las rutas óptimas de cada repartidor en el mapa urbano.

---

## Paso 3 — Módulo 3: Rutas Óptimas con Tráfico (`Grafos — Dijkstra`)

**Pantalla actual:** `3. Rutas (Grafo + Dijkstra)`

### 3.1 Modelado de la red urbana
- **12 nodos ($V$):** Almacén Central (`0`) + 11 intersecciones/zonas.
- **25 calles dirigidas ($E$):** cada arista tiene peso $t = \text{distancia} \times \text{factor\_trafico}$:
  - 🟢 **Fluido:** `1.0x`
  - 🟡 **Moderado:** `1.6x`
  - 🔴 **Congestionado (centro en hora pico):** `2.2x`

### 3.2 Ejecución paso a paso de `DIJKSTRA(0)`
Al presionar **`Animar DIJKSTRA(Almacen)`**, se observa en simultáneo el mapa (izquierda) y las estructuras internas `set pq`, `dist[]` y `p[]` (derecha):

1. **Inicialización:** `dist[0] = 0.0`, todos los demás `INF`, `pq = {(0.0, 0)}`.
2. **Primera extracción (`nodo 0`):** evalúa sus 3 salidas desde el Almacén:
   - `0 -> 1` (Av. Norte, fluido `1.0x`): $4.0 \times 1.0 = \mathbf{4.0\text{ min}}$ → relaja `dist[1] = 4.0`, `p[1] = 0`.
   - `0 -> 3` (Av. Sur, fluido `1.0x`): $4.5 \times 1.0 = \mathbf{4.5\text{ min}}$ → relaja `dist[3] = 4.5`, `p[3] = 0`.
   - `0 -> 2` (Plaza Centro, congestionado `2.2x`): $3.5 \times 2.2 = \mathbf{7.7\text{ min}}$ → relaja `dist[2] = 7.7`, `p[2] = 0`.
   - En `pq` queda ordenado: `MIN -> (4.0, 1)`, `(4.5, 3)`, `(7.7, 2)`.
3. **Extracciones sucesivas:** en cada paso extrae el par mínimo `*(pq.begin())`, marca el nodo en **verde (visitado definitivo)** y relaja sus aristas salientes (**arista cyan** si mejora `dist[v]`, **naranja** si no mejora).
4. **Finalización:** procesa los **12 nodos** con **13 relajaciones exitosas** en $O((V + E)\log V)$ y reconstruye las rutas óptimas mediante `p[]`:

| Destino | Ruta Óptima en Hora Pico (`p[]` reconstruido) | Tiempo Estimado |
| :--- | :--- | :-: |
| `4` — Zona Miraflores | `0 -> 1 -> 4` | **12.0 min** |
| `5` — Rotonda Prado | `0 -> 1 -> 5` *(evita Plaza Centro congestionada)* | **10.0 min** |
| `6` — Mercado Central | `0 -> 3 -> 6` | **8.5 min** |
| `7` — Parque Industrial | `0 -> 1 -> 4 -> 7` | **17.0 min** |
| `8` — Sopocachi | `0 -> 3 -> 6 -> 8` | **15.7 min** |
| `9` — Obrajes | `0 -> 3 -> 6 -> 9` | **13.5 min** |
| `10` — Zona Este | `0 -> 1 -> 4 -> 7 -> 10` | **21.0 min** |
| `11` — Calacoto | `0 -> 3 -> 6 -> 9 -> 11` | **17.5 min** |

### 3.3 Demostración en vivo del impacto del tráfico (ideal para la exposición)
Seleccionar el destino **`[11] Calacoto`** (o hacer clic directo sobre el nodo `11` en el mapa) y comparar los dos botones rápidos del panel lateral:

| Condición de tráfico | Botón en la UI | Ruta hacia Calacoto (`11`) | Tiempo | Ruta hacia Sopocachi (`8`) | Tiempo |
| :--- | :---: | :--- | :-: | :--- | :-: |
| **Sin tráfico (`1.0x`)** | `Despejar Todo` | `0 -> 2 -> 5 -> 8 -> 11` *(cruza el centro)* | **16.5 min** | `0 -> 2 -> 5 -> 8` | **11.5 min** |
| **Centro colapsado (`2.6x`)** | `Trafico Centro` | `0 -> 3 -> 6 -> 9 -> 11` *(desvío por el sur)* | **17.5 min** | `0 -> 3 -> 6 -> 8` | **13.0 min** |

Esto demuestra en vivo que Dijkstra **no busca la ruta con menos aristas**, sino la de **menor tiempo total ponderado por tráfico**.

### 3.4 Inspección de rutas por repartidor
Cambiar el selector superior de `Destino` a **`Por Repartidor`** para ver las rutas animadas de cada lote asignado en el Módulo 2 (por ejemplo, **Repartidor 5**: destinos `11`, `10` y `8`).

---

## Paso 4 — Cierre en `Resumen / Flujo Integrado`

**Clic en el menú lateral:** `Resumen / Flujo Integrado`

El panel resume todo el ciclo del turno en un solo vistazo:

| Repartidor | Pedidos asignados | Carga (Mód. 2) | Suma de tiempos de ruta (Mód. 3) |
| :---: | :-: | :-: | :-: |
| **Repartidor 1** | 3 (`PED-01..03`) | 54 | 50.0 min |
| **Repartidor 2** | 2 (`PED-04..05`) | 41 | 25.7 min |
| **Repartidor 3** | 2 (`PED-06..07`) | 42 | 25.2 min |
| **Repartidor 4** | 2 (`PED-08..09`) | 48 | 22.0 min |
| **Repartidor 5** | 3 (`PED-10..12`) | 58 | 54.2 min |

Al hacer clic en cualquier repartidor de la lista lateral izquierda, el mapa aísla sus rutas óptimas con su color asignado, cerrando visualmente la integración de los 3 módulos del proyecto.
