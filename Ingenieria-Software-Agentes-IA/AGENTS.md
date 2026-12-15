# AGENTS.md — Reglas del Repositorio (C++ Embebido)

Este archivo define las reglas obligatorias para cualquier agente de IA que colabore en `Ingenieria-Software-Agentes-IA`.

---

## 1. Flujo Obligatorio de Trabajo

Antes de escribir o modificar código:
1. Lee la **Spec** correspondiente en `docs/specs/` y verifica los criterios de aceptación.
2. Revisa los **ADRs** vigentes en `docs/adr/` (en particular [ADR-0001](docs/adr/0001-memory-management.md)).
3. Carga y sigue la skill `.agents/skills/embedded-cpp/SKILL.md` para implementar, compilar, analizar y validar cualquier cambio en C++.

---

## 2. Reglas de Código C++ Embebido

- **Estándar:** C++17 o C++20 (preferir C++17 salvo que la Spec indique lo contrario).
- **Memoria estática obligatoria (`ADR-0001`):** Prohibido usar `new`, `delete`, `malloc`, `free`, `std::vector` o `std::string` en código de producción (`include/`, `src/`).
- **Sin excepciones ni RTTI:** El código en `include/` y `src/` debe compilar con `-fno-exceptions -fno-rtti`.
- **Calificadores y seguridad:**
  - Usa `constexpr`, `const` y `noexcept` siempre que corresponda.
  - Usa `volatile` únicamente para registros mapeados en memoria (MMIO) o señales de hardware; para sincronización entre hilos/ISRs usa `std::atomic` con ordenamiento explícito.
  - Evita conversiones implícitas peligrosas y aritmética de punteros sin verificar límites.

---

## 3. Puerta de Calidad Obligatoria (Pre-Pull Request)

**Ningún agente puede abrir un Pull Request ni dar una tarea por terminada** sin haber ejecutado y aprobado localmente estos tres controles tras su último cambio:

1. **Compilación estricta sin advertencias:**
   Todo código en `include/`, `src/` y `tests/` debe compilar con `-Wall -Wextra -Werror` (recomendado también `-Wpedantic`).
2. **Análisis estático con `cppcheck`:**
   Debe pasar `cppcheck` con código de salida `0` (`--error-exitcode=1`) sobre `include/` y `src/`.
3. **Pruebas unitarias (`ctest`):**
   Todas las pruebas unitarias deben pasar al 100%.

---

## 4. Control de Versiones y Pull Requests

- Trabaja siempre en una rama de feature/fix (ej. `feat/spec-001-uart-ring-buffer`), **nunca hagas push ni merge directo a `main`**.
- Mantén todo el código de práctica aislado de datos o repositorios confidenciales externos.
- Incluye en la descripción del Pull Request: Spec/ADR de referencia, comandos de compilación/análisis ejecutados y sus resultados observados.
