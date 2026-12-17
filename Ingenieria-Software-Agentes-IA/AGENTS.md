# Prácticas de C++ embebido

- Ejecuta CMake desde `Ingenieria-Software-Agentes-IA/`; la raíz de Git está un nivel arriba.
- Antes de tocar C++, lee la Spec aplicable en [`docs/specs/`](docs/specs/) y el [ADR-0001](docs/adr/0001-memory-management.md), y carga la skill [`embedded-cpp`](.agents/skills/embedded-cpp/SKILL.md).
- `include/` y `src/` son producción: memoria fija, sin heap, excepciones ni RTTI. El arnés de `tests/` sí puede usar utilidades del host. Para sincronizar hilos/ISR usa `std::atomic` con orden explícito, no `volatile` (reservado para MMIO o señales de hardware).

## Cómo verificar

- [SPEC-001](docs/specs/001-uart-ring-buffer.md): `embedded::RingBuffer` es una plantilla en `include/uart_ring_buffer.hpp`. CMake solo compila `test_ring_buffer` en host, requiere GoogleTest instalado y ya aplica C++17 sin extensiones y `-Wall -Wextra -Werror -Wpedantic -fno-exceptions -fno-rtti`.
- Tras la última edición, ejecuta los tres controles con un build fuera del árbol:

  ```sh
  b=$(mktemp -d)
  cmake -S . -B "$b" && cmake --build "$b" -j
  cppcheck --enable=warning,style,performance,portability --std=c++17 --inline-suppr \
    --error-exitcode=1 -I include include/uart_ring_buffer.hpp include src
  ctest --test-dir "$b" --no-tests=error --output-on-failure
  ```

- El análisis por directorios omite cabeceras sin un `.cpp` que las incluya. Para SPEC-001, comprueba además `cppcheck --enable=all --library=googletest --std=c++17 --inline-suppr --error-exitcode=1 -I include tests/test_ring_buffer.cpp src`: así se analiza la plantilla desde una unidad que usa su API.
- CTest ejecuta GoogleTest bajo un único nombre, `ring_buffer_tests`. Para aislar un caso: `"$b/test_ring_buffer" --gtest_filter=RingBufferTest.WrapAround`; no sustituye a CTest.

## Publicación

- Trabaja en una rama separada de `main`; preserva cambios ajenos y no incluyas artefactos de build ni datos externos confidenciales.
- Muestra el resumen y los resultados antes de publicar. Solo con los tres controles aprobados y autorización explícita, sube la rama de trabajo y abre un PR borrador contra `main` con la Spec, el ADR, los comandos y resultados. El merge lo hace la persona revisora.
