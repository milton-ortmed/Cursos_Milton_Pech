---
name: embedded-cpp
description: >-
  Use this skill whenever planning, designing, implementing, refactoring, reviewing,
  or validating embedded C++ in include/, src/, or tests/, and before opening a Pull
  Request. Covers embedded design, TDD, feature flags, and architecture decisions,
  plus ADR-0001 static memory rules, strict compilation, cppcheck, and ctest.
---

# Embedded C++ Quality & PR Gate Skill

Aplica las pautas de diseño al planificar, implementar o revisar cambios de C++ embebido. Al implementar, ejecuta los controles técnicos antes de dar el cambio por terminado.

---

## 1. Revisión previa de Spec y ADR

1. Verifica que existe una Spec en `docs/specs/` para la funcionalidad solicitada.
2. Verifica el cumplimiento de [docs/adr/0001-memory-management.md](../../../docs/adr/0001-memory-management.md):
   - Cero asignaciones dinámicas (`new`, `delete`, `malloc`, `free`, contenedores STL con heap) en `include/` y `src/`.
   - Código compatible con `-fno-exceptions -fno-rtti`.
   - Uso apropiado de `const`, `constexpr`, `noexcept`, `static_assert` y `std::atomic` (para concurrencia/ISR) o `volatile` (solo MMIO).
3. Lee los demás ADR aplicables en `docs/adr/`. Si la tarea contradice una decisión aceptada o cumple una condición para reconsiderarla, pide aclaración antes de avanzar. Si hace falta una decisión de arquitectura difícil de revertir, propón un ADR con contexto, motivo, alternativas, consecuencias y cuándo reconsiderarla. Si cambia una decisión aceptada, documenta el reemplazo en un nuevo ADR y enlaza el anterior.

### Diseño del cambio

- **Cohesión y acoplamiento:** mantén juntas las operaciones que protegen la misma regla. Separa la lógica del componente de los detalles del periférico cuando permita probarla en host; deja el acceso a registros e interrupciones en el driver.
- **SOLID:** da a cada módulo una responsabilidad clara y define interfaces pequeñas según lo que necesita el consumidor. Si hay una implementación real y una simulada, ambas deben respetar el mismo contrato, incluidos los errores y cambios de estado.
- **KISS y YAGNI:** elige el diseño más sencillo que cumpla la spec, incluidas las restricciones de memoria y concurrencia. Antes de añadir una abstracción reutilizable, identifica el requisito que la necesita o un segundo uso real.
- **DRY:** comparte una regla cuando sus usos deban evolucionar juntos. Dos periféricos con el mismo valor de timeout no necesariamente deben compartir la misma constante.

### TDD y feature flags

- **TDD, cuando se acuerde para la tarea:** toma un escenario de la spec y escribe una prueba GoogleTest. Confirma que falla por el motivo esperado, implementa lo mínimo para que pase y refactoriza con la prueba en verde. Tras el último cambio, ejecuta la suite completa con CTest. Registra la evidencia de fallo y éxito; si la prueba ya pasaba, indícalo. No debilites pruebas existentes para obtener un resultado verde.
- **Feature flags:** introduce una solo si la spec requiere elegir entre comportamientos. Distingue una opción de compilación por placa de un cambio en tiempo de ejecución. Define en la spec ambos comportamientos, el valor por defecto, qué ocurre si falta la configuración y quién controla la activación. Verifica ambos estados y, si pueden cambiar en ejecución, las transiciones que afecten el estado o las operaciones en curso. Si la flag es temporal, indica cuándo retirarla.

### Diagnóstico y observabilidad

- **Errores:** identifica dónde se origina el fallo: requisitos, firma o contrato, lógica, driver, configuración o prueba. Corrige la causa; no cambies la firma, la spec ni las expectativas de un test solo para que pase. Si el contrato es ambiguo o contradice la prueba, pide aclaración. Usa los códigos de retorno del módulo para los errores esperados, según el ADR-0001.
- **Observabilidad:** añade logs, contadores, métricas o trazas solo cuando la spec los pida. Define qué evento se observa, cómo se recoge y cómo verificar la señal. Respeta los límites de RAM, tiempo y concurrencia: en una ISR, evita el formateo de texto y las operaciones bloqueantes; difiere la salida a un contexto apropiado. No registres secretos ni datos personales.

---

## 2. Verificación de Compilación Estricta

Desde `Ingenieria-Software-Agentes-IA/`, usa un directorio temporal fuera del árbol. Para SPEC-001, CMake ya aplica C++17, `-Wall -Wextra -Werror -Wpedantic -fno-exceptions -fno-rtti`:

```bash
b=$(mktemp -d)
cmake -S . -B "$b" && cmake --build "$b" -j
```

Comprueba que el target que ejercita el código de producción se compila con esas banderas; para otros proyectos o targets, ajusta la configuración sin omitir la comprobación de excepciones y RTTI.

---

## 3. Análisis Estático Obligatorio (`cppcheck`)

Para SPEC-001, ejecuta ambos análisis de `AGENTS.md` antes de preparar el commit final o Pull Request. Si una extracción limpia no contiene el directorio vacío `src/`, créalo con `mkdir -p src` antes de los comandos:

```bash
cppcheck \
  --enable=warning,style,performance,portability \
  --std=c++17 \
  --inline-suppr \
  --error-exitcode=1 \
  -I include \
  include/uart_ring_buffer.hpp include src
cppcheck --enable=all --library=googletest --std=c++17 --inline-suppr \
  --error-exitcode=1 -I include tests/test_ring_buffer.cpp src
```

Si `cppcheck` reporta algún error o advertencia con salida distinta de `0`, **corrige el código** (o documenta una supresión justificada en línea únicamente ante falsos positivos verificados) y vuelve a ejecutar hasta obtener código de salida `0`.

*(Opcional recomendado cuando exista `compile_commands.json`)*:

```bash
clang-tidy -p "$b" src/*.cpp
```

---

## 4. Pruebas Unitarias (`ctest`)

- Vincula cada criterio de aceptación a una prueba o a la evidencia adecuada. Para los comportamientos probados, usa nombres descriptivos y comprueba resultados observables, incluidos los casos de error pertinentes. Cada prueba nueva debe poder detectar una regresión del comportamiento que declara verificar.
- Si usas un *fake*, haz que respete el contrato de la dependencia real, incluidos los resultados, los errores y los cambios de estado. Comprueba detalles internos solo cuando formen parte del contrato.

Ejecuta la suite completa de pruebas tras la última edición:

```bash
ctest --test-dir "$b" --no-tests=error --output-on-failure
```

Confirma que CTest descubrió y ejecutó pruebas; para SPEC-001, `ring_buffer_tests` ejecuta la suite de GoogleTest.

En el informe o la PR, asocia los comandos y resultados al commit verificado. Separa la evidencia de host, la compilación cruzada y las pruebas o mediciones en placa; indica qué controles requeridos quedaron sin verificar. Una prueba en host no demuestra el comportamiento de una ISR real ni la temporización del dispositivo.

---

## 5. Gate antes de Abrir Pull Request

No ejecutes `gh pr create` ni reportes la tarea como lista hasta confirmar:
- [ ] Compilación exitosa con `-Wall -Wextra -Werror`.
- [ ] `cppcheck` aprobado con `--error-exitcode=1` (código de salida `0`).
- [ ] `ctest --no-tests=error --output-on-failure` ejecutó pruebas y pasó al 100%.
- [ ] Sin memoria dinámica ni excepciones/RTTI en `include/` y `src/`.
- [ ] Rama separada de `main` y commits limpios.
