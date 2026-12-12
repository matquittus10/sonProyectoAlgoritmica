# Sistema de Optimización Logística y Despacho Urbano

Proyecto Final de **Algorítmica II (UPB)** desarrollado en **C++17** con interfaz gráfica nativa en **Raylib 5.5 + Dear ImGui**.

## Módulos del Sistema

1. **Monitoreo de Demanda en Tiempo Real (`Segment Tree`):**
   - Consulta suma total y pico máximo de pedidos en cualquier intervalo $[L, R]$ y actualización puntual en $O(\log N)$.
2. **Balanceo de Carga entre Repartidores (`Búsqueda Binaria en la Respuesta`):**
   - Asigna bloques contiguos de $M$ pedidos a $K$ repartidores minimizando la carga máxima $C$ en $O(M \log(\sum w_i))$.
3. **Cálculo de Rutas Óptimas con Tráfico (`Grafos — Dijkstra`):**
   - Calcula la ruta mínima desde el almacén central hacia cada punto de entrega considerando $t = \text{distancia} \times \text{factor\_trafico}$ en $O((V + E) \log V)$.

## Estructura del Repositorio

```text
sonProyectoAlgoritmica/
├── src/
│   ├── core/          # Modelos de dominio y escenarios predefinidos
│   ├── algorithms/    # Implementación de Segment Tree, Búsqueda Binaria y Dijkstra
│   ├── animation/     # Grabador de pasos para animaciones fieles
│   ├── ui/            # Vistas interactivas Raylib + Dear ImGui
│   └── main.cpp       # Punto de entrada
├── third_party/       # Dear ImGui y rlImGui (incluidos en el repo)
├── tests/             # Pruebas unitarias en C++
├── docs/              # Material de apoyo y defensa
└── Makefile           # Compilación en Windows (MSYS2 UCRT64)
```

## Requisitos e Instalación (Windows — MSYS2 UCRT64)

1. Instalar [MSYS2](https://www.msys2.org/).
2. Abrir la terminal **MSYS2 UCRT64** y ejecutar:
   ```bash
   pacman -Syu
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-raylib mingw-w64-ucrt-x86_64-pkgconf
   ```
3. Agregar `C:\msys64\ucrt64\bin` al `PATH` de Windows.

## Compilación y Ejecución

```powershell
mingw32-make
mingw32-make run
```

Para limpiar archivos compilados:
```powershell
mingw32-make clean
```
