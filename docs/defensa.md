# Guía de Exposición y Defensa — Algorítmica II (UPB)

**Proyecto:** Sistema de Optimización Logística y Despacho Urbano (C++17 + Raylib + Dear ImGui)

---

## 1. Guion Sugerido para la Exposición en Vivo (~6 minutos)

> **Consejo clave de la rúbrica:** Exponer con fluidez apoyándose en las animaciones en tiempo real (evitar leer texto memorizado).

1. **Contexto del problema (45 s) — Pantalla `Resumen / Flujo Integrado`:**
   - Explicar el ciclo real de un turno de reparto urbano: monitoreo de demanda → asignación equitativa de carga → cálculo de rutas considerando tráfico.
   - Mostrar las 3 tarjetas superiores y el mapa de rutas por repartidor (filtrar un repartidor en la barra lateral).
2. **Módulo 1: Segment Tree (1 min 30 s) — Pestaña `1. Demanda (Segment Tree)`:**
   - Explicar que el arreglo $A$ de $N$ franjas se modela en un Segment Tree donde cada nodo guarda `{suma, maximo}`.
   - Ejecutar **`Animar query(L, R)`** en las franjas pico (`[6, 11]`, 11:00 a 13:30) en modo paso a paso: señalar nodos **amarillos** (solape parcial), **verdes** (incluidos por completo) y **grises** (podados).
   - Hacer clic en una barra y presionar **`+5`** para animar **`update(franja, delta)`**: mostrar que solo baja por una rama raíz → hoja y recalcula padres hacia arriba en $O(\log N)$.
   - Hacer clic en **`Usar K sugerido en Modulo 2 ->`** para demostrar la integración real.
3. **Módulo 2: Búsqueda Binaria en la Respuesta (1 min 30 s) — Pestaña `2. Carga (Busqueda Binaria)`:**
   - Explicar el problema: repartir $M$ pedidos contiguos entre $K$ repartidores minimizando la carga máxima $C$.
   - Presionar **`Animar Busqueda Binaria`**: señalar en la recta superior cómo `[izq, der]` parte en $[\max(w_i), \sum w_i]$ y se reduce a la mitad en cada iteración.
   - Señalar los carriles de los $K$ repartidores y la línea roja `Limite C = mid`: cuando el barrido greedy cabe en $\le K$ repartidores (**FACTIBLE**), movemos `der = mid`; cuando excede $K$ (**INFACTIBLE**), movemos `izq = mid + 1`.
   - Agregar un pedido nuevo en vivo (`+ Agregar Pedido`) o cambiar $K$ para demostrar la interactividad.
   - Presionar **`Despachar Lotes en Modulo 3 ->`**.
4. **Módulo 3: Dijkstra con Tráfico (1 min 45 s) — Pestaña `3. Rutas (Grafo + Dijkstra)`:**
   - Explicar el grafo dirigido donde cada calle tiene peso positivo $t = \text{distancia} \times \text{factor\_trafico}$.
   - Mostrar la animación de **`DIJKSTRA(Almacen)`** paso a paso: señalar en el panel derecho cómo `set pq` siempre entrega el nodo de menor tiempo acumulado (`MIN ->`), cómo se relajan las aristas (actualizando `dist[]` y `p[]`) y cómo al final se reconstruye el camino óptimo mediante `p[]`.
   - **Golpe visual para la defensa:** hacer clic en **`Trafico Centro`** y luego en **`Despejar Todo`** para demostrar cómo la ruta óptima desde el Almacén Central hacia un destino (ej. Calacoto) cambia dinámicamente cuando sube el tráfico en el centro.
5. **Cierre (30 s):**
   - Volver a **`Resumen / Flujo Integrado`**, resumir la complejidad de los 3 módulos y dar paso a las preguntas.

---

## 2. Demostración del "Porqué" de la Complejidad Algorítmica (20% de Defensa)

> La rúbrica exige explicar **el porqué** de la complejidad, no solo memorizar la notación Big-O.

### A) Segment Tree — `consulta(L, R)` y `actualizar(pos, delta)` en $O(\log N)$
- **Por qué tiene altura $O(\log N)$:** En cada nivel del árbol binario, el rango `[izq, der]` se divide exactamente a la mitad (`medio = (izq + der) / 2`). Para pasar de $N$ elementos a hojas de tamaño $1$ se necesitan $\lceil \log_2 N \rceil$ divisiones.
- **Por qué `actualizar` es $O(\log N)$:** En cada nivel solo elige **un único hijo** (`pos <= medio` va a la izquierda; si no, a la derecha). Recorre una sola rama raíz → hoja y vuelve recalculando padres: visita $\approx \log_2 N + 1$ nodos.
- **Por qué `consulta(L, R)` es $O(\log N)$:** Un nodo solo se abre (solape parcial) si contiene uno de los dos extremos $L$ o $R$ de la consulta. En cada nivel existen a lo sumo **2 nodos frontera** (uno para $L$ y otro para $R$), generando a lo sumo **4 llamadas recursivas por nivel**. Como hay $\lceil \log_2 N \rceil$ niveles, el total de nodos visitados es a lo sumo $4 \lceil \log_2 N \rceil = O(\log N)$, en contraste con $O(N)$ de recorrer el arreglo linealmente.
- **Espacio:** $4N = O(N)$ (árbol 1-indexado en arreglo `st`).

### B) Búsqueda Binaria en la Respuesta — $O(M \log(\sum w_i))$
- **Por qué se puede aplicar búsqueda binaria:** La función `factibilidad(C)` es **monótona**: si es posible repartir los pedidos con capacidad máxima $C$, también es posible con cualquier $C' > C$. Esto genera una secuencia de evaluaciones del tipo `false, false, ..., false, true, true, ..., true`, y buscamos el primer `true`.
- **Por qué el factor $\log(\sum w_i)$:** El rango de búsqueda tiene tamaño $R = \sum w_i - \max(w_i) \le \sum w_i$. En cada paso del `while (izq < der)`, descartamos exactamente la mitad del intervalo (`der = mid` o `izq = mid + 1`), por lo que el bucle ejecuta a lo sumo $\lceil \log_2(\sum w_i) \rceil$ iteraciones.
- **Por qué el factor $M$:** En cada iteración se invoca `factibilidad(mid)`, que recorre linealmente los $M$ pedidos exactamente una vez (barrido greedy en $O(M)$).
- **Total:** $\text{iteraciones} \times \text{costo por iteración} = O(\log(\sum w_i)) \times O(M) = O(M \log(\sum w_i))$.

### C) Dijkstra con `set<pair<double, int>>` — $O((V + E) \log V)$
- **Estructura de cola de prioridad:** Usamos `std::set<pair<double, int>> pq` (implementado como árbol rojo-negro balanceado), que mantiene los pares `(distancia, nodo)` ordenados. Cada inserción (`insert`), eliminación (`erase`) y extracción del mínimo (`pq.begin()`) cuesta $O(\log |pq|) \le O(\log V)$, ya que hay a lo sumo una entrada por vértice en `pq`.
- **Extracciones:** Cada vértice $v \in V$ se extrae con su distancia definitiva a lo sumo una vez → $O(V \log V)$.
- **Relajaciones:** Al procesar cada vértice extraído se recorren sus aristas salientes. Cada arista $e \in E$ se inspecciona una sola vez; si mejora `dist[nodoVecino]`, borra la pareja anterior e inserta la nueva en `pq` en $O(\log V)$ → $O(E \log V)$.
- **Total:** $O(V \log V + E \log V) = O((V + E) \log V)$.
- **Precondición crítica:** Todos los pesos $t = \text{distancia} \times \text{factor\_trafico}$ son **estrictamente positivos** ($t > 0$). Si existieran pesos negativos, un nodo ya extraído podría recibir un camino más corto después, rompiendo el principio greedy de Dijkstra (en ese caso se requeriría Bellman-Ford en $O(VE)$).

---

## 3. Mapa Rápido del Código (Para Responder Preguntas Técnicas)

| Pregunta del docente | Archivo exacto | Función / Estructura |
| :--- | :--- | :--- |
| ¿Dónde se construye y consulta el Segment Tree? | `src/algorithms/SegmentTree.cpp` | `crear_segment_tree`, `consulta_rec`, `actualizar_rec`, `unir` |
| ¿Cómo evitan pedidos negativos al cancelar? | `src/algorithms/SegmentTree.cpp` | `actualizar` usa `max(0, v[pos] + delta)` |
| ¿Cómo validan si una capacidad $C$ alcanza? | `src/algorithms/LoadBalancer.cpp` | `BalanceadorCarga::factibilidad` |
| ¿Cómo eligen `izq` y `der` en Búsqueda Binaria? | `src/algorithms/LoadBalancer.cpp` | `obtener_respuesta`: `max_element` y `accumulate` |
| ¿Por qué `std::set` en Dijkstra? | `src/algorithms/DijkstraRouter.cpp` | `DIJKSTRA`: permite `decrease-key` con `pq.erase(...)` + `pq.insert(...)` |
| ¿Cómo reconstruyen la ruta final? | `src/algorithms/DijkstraRouter.cpp` | `reconstruir_camino`: retrocede por `p[actual]` y aplica `reverse` |
| ¿Cómo logran que la animación muestre el algoritmo real sin ensuciar el código? | `src/animation/AlgorithmTracer.cpp` | Los algoritmos puros viven limpios en `src/algorithms/`, y `AlgorithmTracer` genera los snapshots paso a paso (`PasoSegmentTree`, `PasoBusquedaBinaria`, `PasoDijkstra`) para el reproductor |
| ¿Dónde se conectan los 3 módulos? | `src/core/SistemaLogistico.cpp` | `ejecutar_flujo_completo` (Módulo 1 → 2 → 3) |

---

## 4. Preguntas Frecuentes de Defensa y Respuestas Clave

1. **¿Por qué usar `4 * N` de memoria en el Segment Tree?**  
   Cuando $N$ no es potencia de 2, el árbol binario completo que cubre $N$ hojas puede tener hasta $2^{\lceil \log_2 N \rceil + 1} < 4N$ nodos (indexado desde 1). Reservar `4 * N` garantiza que nunca haya desbordamiento de índice en `nodo * 2 + 1`.
2. **¿Por qué cada nodo del Segment Tree guarda `suma` y `maximo` a la vez?**  
   Ambas son operaciones **asociativas** con elemento neutro (`0` para suma y `0` para máximo con demandas no negativas). Combinar ambas en un solo `NodoST` permite responder volumen total y pico máximo en una sola consulta $O(\log N)$ sin duplicar el árbol.
3. **¿Qué pasa en el Módulo 2 si $K \ge M$ (más repartidores que pedidos)?**  
   La capacidad óptima converge a `low = max(w_i)` (ningún repartidor puede cargar menos que el pedido más pesado), y los repartidores sobrantes quedan con carga `0`.
4. **¿Por qué el algoritmo greedy dentro de `factibilidad(C)` es correcto para bloques contiguos?**  
   Al asignar pedidos en orden fijo `0..M-1`, meter tantos pedidos consecutivos como quepan en el repartidor actual sin exceder $C$ nunca empeora la solución para los pedidos restantes (deja el menor sufijo posible para los demás repartidores).
5. **¿Qué pasaría si el tráfico de una calle fuera negativo o cero?**  
   En `construir_grafo` filtramos pesos $\le 0$ porque una calle física siempre toma tiempo positivo ($t > 0$) y Dijkstra requiere pesos no negativos para garantizar optimalidad al extraer `*(pq.begin())`.
6. **¿Cuál es la ventaja de usar `set<pair<double,int>>` frente a `priority_queue` estándar de C++?**  
   `std::priority_queue` no permite borrar elementos arbitrarios, por lo que acumula entradas obsoletas (requiriendo descartar duplicados al hacer `pop`). Con `std::set` borramos la distancia antigua en $O(\log V)$ antes de insertar la nueva, manteniendo la cola limpia (exactamente 1 entrada por nodo descubierto) y mucho más clara en la animación.
7. **¿Por qué las animaciones no ensucian ni ralentizan los algoritmos puros?**  
   La lógica pura vive desacoplada en `src/algorithms/` (sin dependencias de animación ni UI), mientras que la grabación de pasos para la interfaz vive aparte en `src/animation/AlgorithmTracer.cpp` y solo se invoca cuando la UI solicita animar.
