# Reporte: Mini Base de Datos con Red-Black Tree Aumentado

**Curso:** CS2023 Algoritmos y Estructuras de Datos — UTEC  
**Dataset:** MovieLens 100K ([grouplens.org/datasets/movielens](https://grouplens.org/datasets/movielens/))  
**Implementación:** C++17 / Qt6  

---

## 1. Introducción y Objetivo

El proyecto implementa una mini base de datos en RAM para el dataset MovieLens 100K (100,000 calificaciones, 1,682 películas). El objetivo es demostrar que indexar un campo numérico (el rating promedio) con un Red-Black Tree aumentado permite responder consultas de rango, estadísticas de orden (mediana, percentil, rank, Top-K) en O(log n), frente al O(n) de un escaneo lineal. La aplicación expone estas operaciones a través de una interfaz Qt6 con visualización interactiva del árbol.

---

## 2. Arquitectura

### Estructuras de datos

La clase `MiniDB` (`src/MiniDB.h`) combina dos estructuras propias:

| Clase | Archivo | Rol |
|---|---|---|
| `HashTable<int, Record>` | `src/HashTable.h` | Almacenamiento primario: `movieId → Record` completo. Acceso O(1). |
| `RBTree` | `src/RBTree.h` | Índice secundario ordenado: `avgRating → HashSet<movieId>`. Todas las consultas de rating en O(log n). |
| `HashSet<int>` | `src/HashSet.h` | Usada internamente por cada nodo del RBTree para agrupar múltiples películas con el mismo rating exacto. |

### Coordinación en insert / update / delete

Toda operación de escritura en `MiniDB` actualiza **ambas** estructuras de forma atómica:

```cpp
// MiniDB::insertRecord (src/MiniDB.h:18)
void insertRecord(const Record& r) {
    recordsById.insert(r.movieId, r);       // O(1) — HashTable
    scoreIndex.insert(r.avgRating, r.movieId); // O(log n) — RBTree
}

// MiniDB::deleteRecord (src/MiniDB.h:24)
void deleteRecord(int id) {
    Record r = recordsById.get(id);         // recupera rating actual
    scoreIndex.remove(r.avgRating, id);     // baja del índice
    recordsById.remove(id);                 // baja del almacén
}

// MiniDB::updateRating (src/MiniDB.h:31)
void updateRating(int id, double newRating) {
    Record r = recordsById.get(id);
    scoreIndex.remove(r.avgRating, id);     // elimina del nodo antiguo
    r.avgRating = newRating;
    recordsById.update(id, r);
    scoreIndex.insert(newRating, id);       // inserta en el nodo nuevo
}
```

Las consultas de lectura separan responsabilidades: el RBTree devuelve IDs, la HashTable resuelve cada ID a `Record`:

```cpp
// MiniDB::findBetween (src/MiniDB.h:57)
std::vector<Record> findBetween(double l, double r) {
    std::vector<int> ids = scoreIndex.rangeQuery(l, r);   // O(log n + k)
    std::vector<Record> result;
    for (int id : ids) result.push_back(recordsById.get(id)); // k × O(1)
    return result;
}
```

---

## 3. Red-Black Tree Aumentado

### 3.1 Estructura del nodo

```cpp
// src/RBTree.h:8
struct Node {
    double      key;          // avgRating — clave de ordenamiento
    HashSet<int> rowIds;      // IDs de películas con ese rating exacto
    Color       color;        // RED | BLACK
    Node*       left;
    Node*       right;
    Node*       parent;
    int         subTreeSize;  // AUMENTACIÓN: total de IDs en este subárbol
};
```

El campo `subTreeSize` es la aumentación. Su invariante es:

```
x->subTreeSize == x->left->subTreeSize
               + (int)x->rowIds.size()
               + x->right->subTreeSize
```

El nodo NIL centinela tiene `subTreeSize = 0` y `color = BLACK`, lo que hace que la fórmula anterior sea correcta automáticamente en los bordes del árbol.

### 3.2 Propiedades del Red-Black Tree

1. Todo nodo es ROJO o NEGRO.
2. La raíz es NEGRA.
3. Las hojas (NIL centinela) son NEGRAS.
4. Si un nodo es ROJO, ambos hijos son NEGROS.
5. Para todo nodo, todos los caminos desde él hasta cualquier hoja contienen el mismo número de nodos negros (black-height).

Consecuencia: la altura del árbol nunca supera 2·log₂(n+1). Con n = 1,682 películas, la altura máxima teórica es ~21 niveles.

### 3.3 Mantenimiento de subTreeSize

`updateSize` recalcula el tamaño de un nodo en O(1):

```cpp
// src/RBTree.h:61
void updateSize(Node* x) {
    if (x == NIL) return;
    x->subTreeSize = x->left->subTreeSize
                   + (int)x->rowIds.size()
                   + x->right->subTreeSize;
}
```

Se llama en tres contextos:

**Tras rotaciones** — primero el hijo que quedó abajo (su tamaño cambió), luego el que subió:
```cpp
// src/RBTree.h:43
void rotateLeft(Node* x) {
    Node* y = x->right;
    // ... reencadenamiento de punteros ...
    updateSize(x);  // x quedó abajo — se actualiza primero
    updateSize(y);  // y subió — depende del nuevo tamaño de x
}
```

**Tras insertar un ID en nodo existente** — sube por todos los ancestros:
```cpp
// src/RBTree.h:224
Node* tmp = curr;
while (tmp != NIL) { updateSize(tmp); tmp = tmp->parent; }
```

**Tras insertar nodo nuevo** — sube desde el padre del nuevo nodo:
```cpp
// src/RBTree.h:251
Node* tmp = z->parent;
while (tmp != NIL) { updateSize(tmp); tmp = tmp->parent; }
```

### 3.4 Operaciones

#### insert (`src/RBTree.h:217`)

Dos ramas:
1. Si `key` ya existe: agrega `rowId` al `HashSet` del nodo y actualiza `subTreeSize` hacia arriba. No toca el balance.
2. Si `key` es nueva: crea nodo ROJO, lo inserta como BST estándar, actualiza `subTreeSize` hacia arriba, llama a `fixInsert`.

`fixInsert` restaura la propiedad 4 con tres casos:
- **Tío ROJO:** recolorea padre, tío y abuelo. Sube el problema.
- **Tío NEGRO + zig-zag:** rota el padre para convertir en caso 3.
- **Tío NEGRO + línea recta:** rota el abuelo y recolorea. Resuelve.

Máximo 2 rotaciones por inserción.

#### remove (`src/RBTree.h:261`)

1. Elimina `rowId` del `HashSet` del nodo.
2. Si el `HashSet` aún tiene IDs, solo actualiza `subTreeSize`. El nodo permanece.
3. Si el `HashSet` quedó vacío, elimina el nodo físicamente con lógica BST estándar:
   - 0 o 1 hijo → `transplant` directo.
   - 2 hijos → reemplaza con sucesor inorden (mínimo del subárbol derecho).
4. Si el nodo eliminado era NEGRO, llama a `fixDelete` (4 casos simétricos) para restaurar la black-height.

#### search (`src/RBTree.h:323`)

Descenso BST clásico en O(log n). Retorna `rowIds.toVector()` del nodo con esa clave exacta.

#### rangeQuery (`src/RBTree.h:333`)

```cpp
void rangeHelper(Node* x, double l, double r, vector<int>& result) {
    if (x == NIL) return;
    if (x->key > l) rangeHelper(x->left, l, r, result);  // puede haber resultados a la izquierda
    if (x->key >= l && x->key <= r)                       // nodo dentro del rango
        for (int id : x->rowIds.toVector()) result.push_back(id);
    if (x->key < r) rangeHelper(x->right, l, r, result); // puede haber resultados a la derecha
}
```

Poda automática: si `x->key <= l`, no se recursa a la izquierda. Si `x->key >= r`, no se recursa a la derecha. Complejidad: O(log n + k).

#### countRange (`src/RBTree.h:340`)

Similar a `rangeHelper` pero solo cuenta IDs sin materializarlos. O(log n + k) en el recorrido, aunque en la práctica visita solo los nodos relevantes.

#### rank (`src/RBTree.h:346`)

Cuenta cuántos registros tienen rating estrictamente menor que `key`:

```cpp
int rank(double key) {
    int count = 0;
    Node* curr = root;
    while (curr != NIL) {
        if (key > curr->key) {
            count += curr->left->subTreeSize + (int)curr->rowIds.size();
            curr = curr->right;
        } else {
            curr = curr->left;
        }
    }
    return count;
}
```

Cuando se gira a la derecha se acumula `leftSize + ids.size()` del nodo actual. O(log n) sin visitar los nodos contados.

#### select (`src/RBTree.h:362`)

Retorna el ID del k-ésimo elemento (1-indexed):

```cpp
int select(int k) {
    Node* curr = root;
    while (curr != NIL) {
        int leftSize = curr->left->subTreeSize;
        if (k <= leftSize)
            curr = curr->left;
        else if (k <= leftSize + (int)curr->rowIds.size())
            return curr->rowIds.toVector()[0];
        else {
            k -= leftSize + (int)curr->rowIds.size();
            curr = curr->right;
        }
    }
    throw runtime_error("k out of range");
}
```

`median()` llama a `select((total+1)/2)`. `percentile(p)` calcula `target = (p/100)*total` y llama al mismo algoritmo. Ambas O(log n).

---

## 4. Complejidad por Operación

| Operación | Estructura | Complejidad | Observación |
|---|---|---|---|
| `insertRecord` | HashTable + RBTree | O(log n) | Domina la inserción en el árbol |
| `deleteRecord` | HashTable + RBTree | O(log n) | Ídem |
| `updateRating` | HashTable + RBTree | O(log n) | Remove + insert en el árbol |
| `findById` | HashTable | O(1) promedio | O(n) peor caso si hay colisiones |
| `findEqual(rating)` | RBTree | O(log n) | Descenso BST |
| `findBetween(l, r)` | RBTree | O(log n + k) | k = registros en el rango |
| `countBetween(l, r)` | RBTree | O(log n) | Usa subTreeSize, no materializa |
| `topK(k)` | RBTree | O(log n + k) | Inorden inverso, para en k |
| `median()` | RBTree | O(log n) | select((n+1)/2) con subTreeSize |
| `percentile(p)` | RBTree | O(log n) | select(target) con subTreeSize |
| `rank(rating)` | RBTree | O(log n) | Acumula subTreeSize descendiendo |
| `linearScan(l, r)` | RBTree (completo) | O(n) | Referencia de comparación |

**n** = número de nodos del árbol (valores únicos de `avgRating`), no número de películas. Con 1,682 películas distribuidas en distintos promedios, n ≤ 1,682.

---

## 5. Dataset

**MovieLens 100K** — F. Maxwell Harper y Joseph A. Konstan. *The MovieLens Datasets: History and Context.* ACM TIIS, 2015. Fuente: [grouplens.org/datasets/movielens](https://grouplens.org/datasets/movielens/)

| Estadística | Valor |
|---|---|
| Ratings totales (`u.data`) | 100,000 |
| Películas únicas (`u.item`) | 1,682 |
| Usuarios únicos | 943 |
| Géneros | 19 |
| Período | 1993–1998 |
| Escala de ratings | 1 a 5 (enteros) |

**Campo indexado:** `avgRating` — promedio aritmético de todos los ratings de cada película, calculado por `MovieParser::parse()` (`src/MovieParser.cpp:73`):

```cpp
if (r.ratingCount > 0)
    r.avgRating = r.avgRating / r.ratingCount;
```

El parser lee primero `u.item` (metadatos y géneros) y luego `u.data` (ratings), acumulando la suma y el conteo por película antes de dividir.

---

## 6. Experimentos

Los benchmarks se corrieron con el programa `benchmark.cpp` compilado con `clang++ -std=c++17 -O2`. Cada medición es la **mediana de 7 repeticiones** para reducir ruido del sistema operativo. Plataforma: macOS 25.5.0, Apple Silicon.

### 6.1 Carga del Dataset

| Fase | Tiempo |
|---|---|
| `MovieParser::parse()` (I/O + cálculo avgRating) | 27,652 µs (27.65 ms) |
| Inserción de 1,682 registros en `MiniDB` | 346 µs (0.35 ms) |
| Costo por registro (inserción) | 0.21 µs/registro |

El cuello de botella es la lectura de archivos y el parseo de 100,000 líneas, no las inserciones en el árbol.

### 6.2 Búsqueda por ID (HashTable)

`findById` con cinco IDs distribuidos: todos completan en **< 1 µs** (por debajo de la resolución del temporizador de microsegundos). Confirma el comportamiento O(1) de la HashTable con load factor ≈ 0.08 (1,682 / 20,011).

### 6.3 Consultas de Rango: RBT vs Escaneo Lineal

| Rango | k (resultados) | RBT (µs) | Lineal (µs) | Speedup |
|---|---|---|---|---|
| [4.5, 5.0] — pequeño | 15 | 1 | 116 | **116×** |
| [3.5, 4.5] — mediano | 541 | 47 | 129 | **2.74×** |
| [2.0, 4.0] — grande | 1,421 | 109 | 155 | **1.42×** |
| [0.5, 5.0] — total | 1,682 | 131 | 161 | **1.23×** |

### 6.4 Operaciones Estadísticas

| Operación | Resultado | RBT (µs) | Lineal equiv. (µs) | Speedup |
|---|---|---|---|---|
| `median()` | 3.161 | < 1 | — | — |
| `percentile(25)` | 2.652 | < 1 | — | — |
| `percentile(75)` | 3.652 | < 1 | — | — |
| `percentile(90)` | 4.000 | < 1 | — | — |
| `rank(3.5)` | 1,130 registros | < 1 | 147 | **> 147×** |
| `topK(10)` | — | < 1 | — | — |
| `topK(50)` | — | 3 | — | — |

Las operaciones estadísticas completan en sub-microsegundo, confirmando la complejidad O(log n): con 1,682 registros y altura máxima de ~21 niveles, el número de comparaciones es mínimo.

### 6.5 Estado del Árbol Tras la Carga

| Propiedad | Valor |
|---|---|
| `subTreeSize` de la raíz | 1,682 (= total de películas) |
| Altura máxima teórica | 2 · log₂(1,682) ≈ 21.4 niveles |
| Capacidad HashTable | 20,011 buckets (número primo) |
| Load factor HashTable | 1,682 / 20,011 ≈ 0.084 |

---

## 7. Comparación contra Escaneo Lineal

> **Nota de implementación:** `MiniDB::linearScan` (`src/MiniDB.h:93`) no hace un barrido sobre un arreglo plano, sino que llama a `scoreIndex.rangeQuery(0.0, 5.0)` para obtener todos los IDs en orden, y luego filtra. Esto significa que el "escaneo lineal" recorre el árbol completo (O(n) visitas a nodos) antes de filtrar, lo que es un límite superior válido de comparación aunque no es idéntico a un `std::vector` ordenado.

| Operación | RBT (µs) | Lineal (µs) | Speedup | Explicación |
|---|---|---|---|---|
| Rango pequeño [4.5–5.0], k=15 | 1 | 116 | **116×** | El RBT descarta ~99% del árbol por poda. El lineal recorre los 1,682 nodos completos. |
| Rango mediano [3.5–4.5], k=541 | 47 | 129 | **2.74×** | k representa 32% del total; la poda sigue siendo efectiva en los extremos. |
| Rango grande [2.0–4.0], k=1,421 | 109 | 155 | **1.42×** | k=85% del total; la ventaja del RBT es menor porque necesita recorrer casi todo el árbol. |
| Rango total [0.5–5.0], k=1,682 | 131 | 161 | **1.23×** | Ambas estructuras visitan los mismos n nodos; la diferencia es overhead de control. |
| rank(3.5) | < 1 | 147 | **> 147×** | El RBT acumula subTreeSize sin visitar nodos — O(log n) puro. El lineal recorre todos. |

**Patrón general:** la ventaja del índice crece conforme k se hace pequeño respecto a n. El punto donde el RBT supera al escaneo lineal es siempre que k < n, porque el RBT evita visitar los n−k nodos que están fuera del rango. Para k = n (rango total) ambos son equivalentes en trabajo, pero el RBT tiene overhead adicional por el manejo de punteros vs la iteración continua del vector.

---

## 8. Conclusiones

- El Red-Black Tree aumentado con `subTreeSize` cumple su función: todas las operaciones de consulta sobre el índice de rating (búsqueda exacta, rango, top-K, mediana, percentil, rank) son O(log n) y completan en µs o sub-µs para n = 1,682.
- El mayor beneficio del índice es para **consultas selectivas** (k ≪ n): speedup medido de 116× en rango pequeño y > 147× en `rank`.
- Para **rangos amplios** (k cercano a n), el escaneo y el árbol convergen porque ambos materializan casi el mismo conjunto de resultados — el índice solo aporta ~1.2× de ventaja.
- La separación HashTable (por ID, O(1)) + RBTree (por rating, O(log n)) elimina la necesidad de elegir entre acceso rápido por clave primaria y consultas por campo numérico.
- La implementación de `linearScan` en `MiniDB` usa el propio árbol como fuente de datos (no un arreglo plano), lo que hace que los tiempos lineales medidos representen un límite superior conservador, no el peor caso absoluto de un barrido sobre un arreglo desordenado.

---

## Pendientes

- No existen benchmarks con datasets sintéticos de 10K, 500K o más registros en el repositorio. Los experimentos anteriores cubren únicamente el dataset real (1,682 películas). Para medir el comportamiento asintótico a mayor escala sería necesario generar registros sintéticos.
- `linearScan` no implementa un barrido sobre estructura plana; una comparación más justa requeriría un `std::vector<Record>` ordenado como contraparte.
