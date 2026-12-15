# Spec-001: Buffer Circular UART Lock-Free (SPSC Ring Buffer)

- **ID:** `SPEC-001`
- **Estado:** Borrador listo para implementación
- **ADR relacionado:** [ADR-0001: Política de Asignación de Memoria](../adr/0001-memory-management.md)
- **Estándar objetivo:** C++17 (compatible con `-fno-exceptions -fno-rtti`)

---

## 1. Objetivo

Implementar una plantilla de buffer circular (*ring buffer*) **lock-free** para comunicación **Single-Producer, Single-Consumer (SPSC)** orientada a drivers UART en sistemas embebidos:
- **Productor único:** Rutina de interrupción RX de UART (ISR) o tarea emisora TX.
- **Consumidor único:** Bucle principal / tarea de procesamiento de protocolo o ISR TX.

El componente debe operar **sin memoria dinámica**, **sin mutexes/bloqueos** y con **tiempo de ejecución constante $O(1)$**.

---

## 2. Requisitos Funcionales

1. **Almacenamiento estático parametrizado:**
   - Clase plantilla `template <typename T, std::size_t Capacity> class RingBuffer` en `include/uart_ring_buffer.hpp` (bajo namespace `embedded`).
   - `Capacity` debe validarse en tiempo de compilación con `static_assert`:
     - `Capacity >= 2`
     - `Capacity` debe ser **potencia de 2** (`(Capacity & (Capacity - 1)) == 0`) para usar máscara de bits en lugar de operador módulo (`%`).
   - `T` debe ser trivialmente copiable (`std::is_trivially_copyable_v<T>`) o al menos no requerir asignación dinámica ni excepciones.
2. **Operaciones mínimas requeridas:**
   - `bool push(const T& item) noexcept`: Inserta un elemento al final. Retorna `false` si el buffer está lleno (sin sobrescribir datos no leídos).
   - `bool pop(T& out) noexcept`: Extrae el elemento más antiguo en `out`. Retorna `false` si el buffer está vacío.
   - `bool peek(T& out) const noexcept`: Lee el siguiente elemento sin extraerlo. Retorna `false` si está vacío.
   - `std::size_t size() const noexcept`: Número aproximado/instantáneo de elementos disponibles.
   - `constexpr std::size_t capacity() const noexcept`: Retorna `Capacity`.
   - `bool empty() const noexcept` y `bool full() const noexcept`.
   - `void clear() noexcept`: Reinicia índices (documentando que solo debe invocarse sin concurrencia activa).
3. **Operaciones en bloque (opcional recomendado para UART DMA/FIFO):**
   - `std::size_t write(const T* data, std::size_t count) noexcept`
   - `std::size_t read(T* out, std::size_t max_count) noexcept`

---

## 3. Requisitos No Funcionales y Restricciones Embebidas

1. **Concurrencia Lock-Free (SPSC):**
   - Índices `head_` (escritura, modificado solo por el productor) y `tail_` (lectura, modificado solo por el consumidor) declarados como `std::atomic<std::size_t>`.
   - Sin uso de `std::memory_order_seq_cst` innecesario en rutas críticas:
     - El productor lee `head_` con `relaxed`, lee `tail_` con `acquire`, escribe el slot y publica `head_` con `release`.
     - El consumidor lee `tail_` con `relaxed`, lee `head_` con `acquire`, lee el slot y publica `tail_` con `release`.
   - Verificar en compilación con `static_assert(std::atomic<std::size_t>::is_always_lock_free, ...)` o documentar comportamiento en arquitecturas de 8/32 bits (ej. Cortex-M usar `uint32_t` / `std::size_t`).
2. **Sin overflow de índices:**
   - Usar índices monotónicos sin enmascarar al incrementar (`head + 1`) y aplicar `& (Capacity - 1)` únicamente al indexar el arreglo interno `std::array<T, Capacity>`.
   - Aprovechar aritmética sin signo (`std::size_t`) para calcular `size() = head - tail`, permitiendo usar las **`Capacity` posiciones completas** sin desperdiciar 1 slot.
3. **Cumplimiento de calidad y memoria:**
   - Cero asignaciones dinámicas (`ADR-0001`).
   - Compilación limpia bajo `-std=c++17 -Wall -Wextra -Werror -Wpedantic -fno-exceptions -fno-rtti`.
   - Cero hallazgos en `cppcheck --enable=all`.

---

## 4. Casos de Prueba Mínimos (`tests/`)

El agente que implemente esta Spec debe incluir pruebas unitarias ejecutables con `ctest`:
1. **Estado inicial:** `empty() == true`, `full() == false`, `size() == 0`, `capacity() == Capacity`.
2. **FIFO básico:** `push` y `pop` de secuencia `0x01, 0x02, 0x03` preservando orden exacto.
3. **Buffer lleno:** Al insertar `Capacity` elementos, `full() == true`; el intento `Capacity + 1` retorna `false` y no corrompe elementos existentes.
4. **Buffer vacío:** `pop` y `peek` sobre buffer vacío retornan `false` y no modifican `out`.
5. **Wrap-around (vuelta completa):** Múltiples ciclos de llenar/vaciar superando `Capacity * 4` iteraciones para validar aritmética de índices y máscara binaria.
6. **Concurrencia SPSC (en host):** Un hilo productor (`std::thread`) enviando $N = 100\,000$ bytes y un hilo consumidor verificando recepción íntegra y en orden sin pérdida ni corrupción.

---

## 5. Criterios de Aceptación (Definition of Done)

- [ ] Archivo de cabecera en `include/uart_ring_buffer.hpp` (y `.cpp` en `src/` si aplica instanciación explícita o utilidades).
- [ ] Pruebas unitarias en `tests/` pasando al 100% vía `cmake` + `ctest`.
- [ ] Compilación verificada con `-Wall -Wextra -Werror -Wpedantic`.
- [ ] Análisis estático aprobado con `cppcheck` sin errores ni advertencias críticas.
- [ ] Pull Request enlazado al ticket correspondiente y revisado por humano antes de *merge*.
