# Mini DB — Red-Black Tree Aumentado

Aplicación de escritorio en C++/Qt6 que implementa una mini base de datos de películas con dos estructuras de datos propias: una **Tabla Hash** para acceso O(1) por ID y un **Red-Black Tree aumentado** como índice secundario sobre el rating promedio.

---

## Descripción

El proyecto carga el dataset **MovieLens 100K** (`u.item` y `u.data`) y permite realizar consultas eficientes sobre ratings. El árbol rojo-negro está aumentado con `subtreeSize` en cada nodo, lo que habilita operaciones de orden estadístico (mediana, percentil, rank, Top-K) en tiempo O(log n).

---

## Estructuras de datos implementadas

| Clase | Archivo | Descripción |
|---|---|---|
| `HashTable<K,V>` | `src/HashTable.h` | Hash table con chaining. Capacidad prima (20011). O(1) promedio para insert/get/remove. |
| `HashSet<T>` | `src/HashSet.h` | Conjunto hash con chaining. Usado internamente por el RBTree para manejar duplicados de rating. |
| `RBTree` | `src/RBTree.h` | Árbol rojo-negro aumentado. Cada nodo almacena una clave (rating), un `HashSet` de IDs con ese rating y `subTreeSize`. |
| `MiniDB` | `src/MiniDB.h` | Fachada que combina `HashTable<int,Record>` + `RBTree` para ofrecer las operaciones de la base de datos. |

---

## Operaciones disponibles

### Acceso por ID — O(1)
- `findById(id)` — búsqueda por llave en la HashTable.

### Índice de rating — O(log n)
| Operación | Complejidad |
|---|---|
| `insert` / `delete` / `updateRating` | O(log n) |
| `findEqual(rating)` | O(log n) |
| `findBetween(l, r)` | O(log n + k) |
| `countBetween(l, r)` | O(log n) |
| `topK(k)` | O(log n + k) |
| `median()` | O(log n) |
| `percentile(p)` | O(log n) |
| `rank(rating)` | O(log n) |

### Escaneo lineal — O(n)
- `linearScan(l, r)` — implementado para comparación experimental.

---

## Interfaz gráfica (Qt6)

La ventana principal tiene cuatro pestañas:

- **Datos** — tabla con las películas cargadas. Permite insertar y eliminar registros manualmente.
- **Consultas** — buscar por ID, consulta por rango de rating, Top-K, mediana y percentil. Muestra el tiempo de ejecución en microsegundos y compara RBT vs escaneo lineal.
- **Árbol RBT** — visualización gráfica del árbol. Los nodos rojos/negros respetan las propiedades del RBT. Al hacer una consulta de rango, los nodos visitados se resaltan en amarillo. Cada nodo muestra su clave (rating) y `subTreeSize`.
- **Experimentos** — ejecuta 3 experimentos de rango (pequeño, mediano, grande) con 5 repeticiones cada uno y reporta el speedup del RBT sobre el escaneo lineal.

---

## Requisitos

- C++17
- CMake ≥ 3.16
- Qt6 (módulo Widgets)

---

## Compilación

```bash
mkdir build && cd build
cmake ..
make
./proyecto2
```

---

## Datos de entrada

La aplicación espera dos archivos del dataset MovieLens 100K:

| Archivo | Formato |
|---|---|
| `u.item` | Pipe-separated: `movieId|título|fecha|...|género0|género1|...` (24 columnas) |
| `u.data` | Tab-separated: `userId\tmovieId\trating\ttimestamp` |

Al presionar **"Cargar MovieLens"**, la aplicación abre dos diálogos para seleccionar cada archivo. El parser (`MovieParser`) calcula el rating promedio de cada película a partir de todos sus votos en `u.data`.

---

## Estructura del proyecto

```
Proyecto2/
├── src/
│   ├── main.cpp          # Punto de entrada Qt
│   ├── Record.h          # Struct película (movieId, title, genres, avgRating, ratingCount)
│   ├── HashTable.h       # Hash table genérica
│   ├── HashSet.h         # Hash set genérico
│   ├── RBTree.h          # Red-Black Tree aumentado
│   ├── MiniDB.h          # Fachada de la base de datos
│   ├── MovieParser.h
│   └── MovieParser.cpp   # Parser de u.item y u.data
├── ui/
│   ├── MainWindow.h/.cpp # Ventana principal (Qt)
│   └── RBTreeWidget.h    # Widget de visualización del árbol
└── CMakeLists.txt
```
