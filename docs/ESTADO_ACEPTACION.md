# Estado de aceptación — vMAR.IdentSys 0.1.0

**Alcance:** IDENTSYS-H01 / MP-F8, vMAR.IdentSys 0.1.0, API C23.

| Puerta | Estado en esta entrega | Evidencia |
|---|---|---|
| Revisión del alcance rector y pins | Revisada | Plan Maestro, DEH §11, fuentes ZIP y `dependencies.lock` |
| Compilación estricta en entorno de trabajo | PASS | GCC 14, C23, `-Wall -Wextra -Werror -Wpedantic`, salida de la sesión de implementación |
| Prueba contractual aislada | PASS | 19 verificaciones; dependencias de los snapshots exactos NumAlg/Opt |
| ASan/UBSan en entorno de trabajo | PASS con fuga desactivada | `ASAN_OPTIONS=detect_leaks=0`; el LeakSanitizer del contenedor termina con error fatal de entorno incluso antes de informar fuga |
| Configuración y compilación Release en macOS | PASS, comunicado por el usuario | AppleClang 17; log `build-release.log` |
| CTest Release | PASS, 1/1 | `ctest-release.log`; `identsys_contract` |
| Compilación y CTest con ASan/UBSan | PASS, 1/1 | `build-sanitize.log` y `ctest-sanitize.log` |
| Instalación macOS | PASS | Header, biblioteca compartida y configuración CMake instalados en `identsys-install` |
| Consumidor CMake instalado | PASS | `installed IdentSys consumer PASS`; parámetro `1.99999999999`, RMSE de validación `6.47e-11` |
| Símbolos públicos | PASS | `vmar_identsys_fit`, `vmar_identsys_status_string`, `vmar_identsys_workspace_required` |
| Oráculo independiente RStudio | PASS, comunicado por el usuario | Parámetros `[2, -0.5]`; entrenamiento RMSE `1.29e-15`; validación RMSE normalizada `0.141421356237` |
| Binding y pruebas Python | No aplican a H01 | La entrega ofrece API C y oráculo independiente R; no incluye binding Python |
| Revisión de dependencias fijadas | PASS | NumAlg HEAD coincide con el pin y está limpio; archivos fuente de Opt y header instalado coinciden con hashes del snapshot fijado |
| Publicación del repositorio | Pendiente del autor | No se creó ni publicó un repositorio desde este flujo |

Esta entrega identifica el código como **versión 0.1.0**. Las puertas H01 informadas en macOS y RStudio están aprobadas para esta revisión local. La biblioteca aún no tiene publicación remota; su publicación y versionado en GitHub quedan a cargo del autor.

La compilación macOS mostró el aviso no fatal `ignoring duplicate libraries: '-lm'`; CTest y el consumidor terminaron correctamente. El aviso se conserva como observación y no cambia el resultado de las puertas ejecutadas.

Detalle de salidas, métricas, dependencias y herramientas: [`RESULTADOS_H01_MACOS.md`](RESULTADOS_H01_MACOS.md). El resultado de la compilación auxiliar en Linux, incluido el límite del LeakSanitizer del contenedor, se conserva en [`RESULTADOS_PRELIMINARES.md`](RESULTADOS_PRELIMINARES.md).

