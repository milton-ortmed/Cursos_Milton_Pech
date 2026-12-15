---
name: embedded-cpp
description: >-
  Use this skill whenever designing, implementing, refactoring, or validating C++
  embedded code in include/, src/, or tests/, and always before opening a Pull
  Request. Enforces ADR-0001 static memory rules, strict compilation with
  -Wall -Wextra -Werror, cppcheck static analysis, and ctest verification.
---

# Embedded C++ Quality & PR Gate Skill

Sigue este procedimiento obligatorio cada vez que implementes o modifiques código C++ en este proyecto.

---

## 1. Revisión previa de Spec y ADR

1. Verifica que existe una Spec en `docs/specs/` para la funcionalidad solicitada.
2. Verifica el cumplimiento de [docs/adr/0001-memory-management.md](../../../docs/adr/0001-memory-management.md):
   - Cero asignaciones dinámicas (`new`, `delete`, `malloc`, `free`, contenedores STL con heap) en `include/` y `src/`.
   - Código compatible con `-fno-exceptions -fno-rtti`.
   - Uso apropiado de `const`, `constexpr`, `noexcept`, `static_assert` y `std::atomic` (para concurrencia/ISR) o `volatile` (solo MMIO).

---

## 2. Verificación de Compilación Estricta

Compila el proyecto con CMake asegurando banderas estrictas (`-Wall -Wextra -Werror`):

```bash
cmake -S . -B build \
  -DCMAKE_CXX_STANDARD=17 \
  -DCMAKE_CXX_EXTENSIONS=OFF \
  -DCMAKE_CXX_FLAGS="-Wall -Wextra -Werror -Wpedantic"
cmake --build build -j
```

Además, si `include/` o `src/` contienen código de firmware/headers embebidos, valida explícitamente compatibilidad sin excepciones ni RTTI sobre una unidad de compilación o target:

```bash
g++ -std=c++17 -Wall -Wextra -Werror -Wpedantic -fno-exceptions -fno-rtti -I include -fsyntax-only include/*.hpp
```

*(Ajusta la ruta si no hay `.cpp` en `src/` o si el proyecto tiene targets configurados en `CMakeLists.txt`).*

---

## 3. Análisis Estático Obligatorio (`cppcheck`)

Ejecuta `cppcheck` antes de preparar cualquier commit final o Pull Request:

```bash
cppcheck \
  --enable=warning,style,performance,portability \
  --std=c++17 \
  --inline-suppr \
  --error-exitcode=1 \
  -I include \
  include src
```

Si `cppcheck` reporta algún error o advertencia con salida distinta de `0`, **corrige el código** (o documenta una supresión justificada en línea únicamente ante falsos positivos verificados) y vuelve a ejecutar hasta obtener código de salida `0`.

*(Opcional recomendado cuando exista `compile_commands.json`)*:

```bash
clang-tidy -p build src/*.cpp
```

---

## 4. Pruebas Unitarias (`ctest`)

Ejecuta la suite completa de pruebas tras la última edición:

```bash
ctest --test-dir build --output-on-failure
```

---

## 5. Gate antes de Abrir Pull Request

No ejecutes `gh pr create` ni reportes la tarea como lista hasta confirmar:
- [ ] Compilación exitosa con `-Wall -Wextra -Werror`.
- [ ] `cppcheck` aprobado con `--error-exitcode=1` (código de salida `0`).
- [ ] `ctest --output-on-failure` aprobado al 100%.
- [ ] Sin memoria dinámica ni excepciones/RTTI en `include/` y `src/`.
- [ ] Rama separada de `main` y commits limpios.
