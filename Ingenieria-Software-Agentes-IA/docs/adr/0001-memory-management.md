# ADR-0001: Política de Asignación de Memoria en Sistemas Embebidos (C++)

- **Estado:** Aceptado
- **Fecha:** 2026-12-14
- **Autores:** Milton Pech / Agentes IA del Curso
- **Ámbito:** Todos los módulos C++ bajo `include/`, `src/` y `tests/` (código de producción embebida)

---

## 1. Contexto

En sistemas embebidos (microcontroladores *bare-metal* o con RTOS como FreeRTOS/Zephyr), la memoria RAM suele ser limitada (decenas de KB a pocos MB) y los sistemas deben operar de forma continua y determinista durante largos periodos.

El uso indiscriminado de memoria dinámica del *heap* (`new`, `delete`, `malloc`, `free`, `std::vector`, `std::string`) introduce riesgos críticos:
1. **Fragmentación externa del heap**, provocando fallos de asignación impredecibles tras horas o días de ejecución.
2. **Latencia no determinista (WCET)** en asignadores generales, incompatible con interrupciones (ISR) o tareas de tiempo real estricto.
3. **Agotamiento silencioso de memoria**, difícil de detectar en tiempo de compilación.
4. **Sobrecarga de código y RAM** si se habilitan excepciones C++ (`-fexceptions`) o RTTI (`-frtti`).

---

## 2. Decisión

Se establece la siguiente política obligatoria para todo el código de producción embebida en este proyecto:

1. **Asignación estática por defecto:**
   - Todos los buffers, colas, drivers y estructuras de datos deben dimensionarse en **tiempo de compilación** mediante plantillas, `constexpr`, `std::array` y vistas no propietarias (`std::span` en C++20 o puntero + tamaño en C++17).
2. **Prohibición de heap en runtime e ISRs:**
   - Queda prohibido usar `new`, `delete`, `malloc`, `calloc`, `realloc`, `free` y contenedores STL con asignador por defecto (`std::vector`, `std::string`, `std::map`, `std::shared_ptr`, `std::function` con heap) dentro de rutas críticas, drivers o manejadores de interrupción (ISR).
   - Si en casos excepcionales un módulo requiere *placement new* sobre un buffer estático o un *memory pool* fijo preasignado en inicialización, debe justificarse explícitamente en la Spec correspondiente y documentarse en código.
3. **Sin excepciones ni RTTI en firmware:**
   - El código embebido debe compilar limpiamente con `-fno-exceptions -fno-rtti`.
   - El manejo de errores se realiza mediante códigos de retorno explícitos (`enum class`, `bool`, o estructuras tipo `Result`/`expected`) y contratos verificados con `static_assert` siempre que sea posible.
4. **Aislamiento de pruebas unitarias:**
   - Los archivos en `tests/` (ejecutados en host con GoogleTest/Catch2 o CTest) sí pueden usar utilidades estándar del host para el *harness* de pruebas, siempre que el código bajo prueba (`include/` y `src/`) cumpla estrictamente los puntos 1 a 3.

---

## 3. Consecuencias

### Positivas
- Uso máximo de RAM verificable en tiempo de compilación (`.bss` / `.data`).
- Cero riesgo de fragmentación de heap o fugas de memoria en producción.
- Ejecución segura desde contextos ISR y tareas de tiempo real.

### Negativas / Compromisos
- Mayor disciplina al diseñar interfaces (uso de tamaños fijos como parámetros de plantilla o buffers inyectados por el llamador).
- Posible subutilización puntual de RAM cuando varios buffers se dimensionan para el peor caso.

---

## 4. Criterios de Verificación

Todo Pull Request que introduzca código en `include/` o `src/` debe demostrar cumplimiento mediante:
1. Compilación estricta sin advertencias (`-Wall -Wextra -Werror -Wpedantic`).
2. Análisis estático con `cppcheck` y/o `clang-tidy` sin errores ni fugas detectadas.
3. Revisión automática/humana verificando ausencia de asignaciones dinámicas en código de producción.

---

## Plantilla para Futuros ADRs

```markdown
# ADR-XXXX: <Título corto de la decisión>

- **Estado:** Propuesto | Aceptado | Deprecado | Reemplazado por ADR-YYYY
- **Fecha:** YYYY-MM-DD
- **Autores:** <Nombre / Agente>

## 1. Contexto
<Problema técnico, restricciones de hardware/tiempo real y fuerzas en juego.>

## 2. Decisión
<Decisión concreta y reglas accionables.>

## 3. Motivo
<Por qué se eligió esta opción con los datos disponibles; si se desconoce, indicar pendiente de confirmación.>

## 4. Alternativas consideradas
<Opciones evaluadas y razones para descartarlas.>

## 5. Consecuencias
<Ventajas, desventajas y riesgos asumidos.>

## 6. Criterios de Verificación
<Cómo se valida automáticamente en compilación, tests o CI.>

## 7. Reconsiderar cuando
<Condiciones observables que justificarían revisar la decisión.>
```
