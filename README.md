# Sistema de Optimización Logística y Despacho Urbano

Proyecto Final de **Algorítmica II (UPB)** desarrollado en **C++17** con interfaz gráfica desktop nativa en **Raylib 5.5 + Dear ImGui**.

La plataforma gestiona el ciclo completo de un turno de reparto urbano integrando tres algoritmos clásicos con **ingreso interactivo de datos** y **animaciones paso a paso fieles a la ejecución real**.

---

## Módulos y Complejidad Algorítmica

| Módulo | Situación Práctica | Algoritmo / Estructura | Complejidad |
| :--- | :--- | :--- | :---: |
| **1. Monitoreo de Demanda** | Consultar pedidos acumulados y pico máximo en cualquier rango horario $[L, R]$ + ingresos/cancelaciones en tiempo real. | **Segment Tree** (`suma` + `maximo`, 1-indexado `4*N`) | `query`: $O(\log N)$<br>`update`: $O(\log N)$ |
| **2. Balanceo de Carga** | Asignar bloques contiguos de $M$ pedidos con pesos $w_i$ entre $K$ repartidores minimizando la carga máxima $C$. | **Búsqueda Binaria en la Respuesta** + validación greedy `factibilidad(C)` | $O(M \log(\sum w_i))$ |
| **3. Rutas Óptimas con Tráfico** | Calcular el camino más rápido desde el almacén central hacia cada punto de entrega con peso $t = \text{distancia} \times \text{factor\_trafico}$. | **Grafos Dirigidos — Dijkstra** (`set<pair<double,int>> pq` + `p[]`) | $O((V + E) \log V)$ |

### Flujo Integrado del Sistema
1. **Demanda (`Segment Tree`):** El operador registra/cancela pedidos, consulta franjas críticas $[L, R]$ y obtiene el $K$ sugerido de repartidores.
2. **Asignación (`Búsqueda Binaria`):** Con el valor de $K$ y los pesos $w_i$ de los pedidos pendientes, calcula la capacidad óptima $C^*$ y divide los lotes contiguos entre los $K$ repartidores.
3. **Despacho (`Dijkstra`):** Para cada repartidor, calcula y dibuja la ruta óptima en el mapa urbano desde el Almacén Central considerando el tráfico en vivo.

---

## Funcionalidades Interactivas y Animaciones

Todos los módulos incluyen un reproductor unificado (**`|<` Reiniciar**, **`<` Anterior**, **`Play/Pausa`**, **`>` Siguiente**, **`>|` Final**, barra de progreso y control de velocidad) que muestra el funcionamiento interno real:

- **Módulo 1 (Segment Tree):** Gráfico de barras interactivo (clic para seleccionar franja) + árbol binario completo con `S:<suma>` y `M:<maximo>`, resaltando nodos incluidos (verde), solape parcial (amarillo), descartados (gris) y propagación hoja → raíz en `update`.
- **Módulo 2 (Búsqueda Binaria):** Recta del espacio de búsqueda `[izq, mid, der]` reduciéndose en cada iteración + secuencia contigua de pedidos + $K$ carriles con línea límite `C = mid` animando `factibilidad(mid)` pedido por pedido. Permite agregar o editar pedidos en vivo (sincronizado con el Segment Tree).
- **Módulo 3 (Dijkstra con Tráfico):** Mapa urbano dirigido con flechas y pesos efectivos $t = d \times f$, edición de tráfico en vivo por calle y presets (*Fluido*, *Moderado*, *Pico*, *Tráfico Centro*), paneles en vivo de `set pq` y tabla `dist[]` / `p[]`, y ruta óptima reconstruida con partícula animada.
- **Resumen / Flujo Integrado:** Tarjetas con métricas reales de los 3 módulos y mapa de despacho filtrable por repartidor.

---

## Estructura del Repositorio

```text
sonProyectoAlgoritmica/
├── src/
│   ├── core/
│   │   ├── Models.hpp              # Estructuras de dominio (Franja, Pedido, Nodo, Arista)
│   │   ├── Escenarios.hpp / .cpp   # Escenarios predefinidos (Hora Pico N=16, Normal N=8)
│   │   └── SistemaLogistico.hpp/.cpp # Coordinador del flujo integrado (1 -> 2 -> 3)
│   ├── algorithms/                 # Algoritmos puros (sin código de UI ni animación)
│   │   ├── SegmentTree.hpp / .cpp  # Módulo 1: Segment Tree (suma + max)
│   │   ├── LoadBalancer.hpp / .cpp # Módulo 2: Búsqueda Binaria en la Respuesta
│   │   └── DijkstraRouter.hpp/.cpp # Módulo 3: Dijkstra con set pq y parent[]
│   ├── animation/
│   │   ├── AnimationTrace.hpp      # Snapshots paso a paso de los 3 algoritmos
│   │   ├── AlgorithmTracer.hpp/.cpp# Grabador paso a paso desacoplado de src/algorithms/
│   │   └── Reproductor.hpp         # Controlador unificado Play/Pausa/Paso/Velocidad
│   ├── ui/
│   │   ├── UiCommon.hpp / .cpp     # Paleta de colores y reproductor ImGui
│   │   ├── VistaSegmentTree.hpp/.cpp
│   │   ├── VistaBusquedaBinaria.hpp/.cpp
│   │   └── VistaDijkstra.hpp/.cpp
│   └── main.cpp                    # Ventana principal Raylib + Dear ImGui
├── third_party/                    # Dear ImGui y rlImGui incluidos en el repo
├── tests/
│   └── test_algoritmos.cpp         # Pruebas unitarias de algoritmos, trazas y flujo
├── docs/
│   ├── defensa.md                  # Guion de exposición, complejidades y preguntas de defensa
│   └── caso_ejemplo_exposicion.md  # Caso de ejemplo paso a paso con datos reales del sistema
└── Makefile                        # Compilación en Windows (MSYS2 UCRT64)
```

---

## Requisitos e Instalación (Windows — MSYS2 UCRT64)

1. Instalar [MSYS2](https://www.msys2.org/).
2. Abrir la terminal **MSYS2 UCRT64** y ejecutar:
   ```bash
   pacman -Syu
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-raylib mingw-w64-ucrt-x86_64-pkgconf
   ```
3. Agregar `C:\msys64\ucrt64\bin` al `PATH` de Windows.

*(Dear ImGui y rlImGui ya están incluidos en `third_party/`, y el ejecutable final se enlaza estáticamente para evitar errores de DLLs faltantes).*

---

## Compilación, Ejecución y Pruebas

```powershell
# Compilar la aplicación de escritorio (genera build/despacho_urbano.exe)
mingw32-make

# Compilar y ejecutar la aplicación
mingw32-make run

# Compilar y ejecutar las pruebas unitarias de los 3 algoritmos y trazas
mingw32-make test

# Limpiar archivos generados
mingw32-make clean
```

## Material para Defensa en Clase

- [`docs/defensa.md`](docs/defensa.md): guion de exposición, demostración detallada del porqué de cada complejidad algorítmica y banco de preguntas frecuentes de defensa.
- [`docs/caso_ejemplo_exposicion.md`](docs/caso_ejemplo_exposicion.md): recorrido paso a paso con un caso real completo (números exactos de cada módulo y demostración de desvío por tráfico).
