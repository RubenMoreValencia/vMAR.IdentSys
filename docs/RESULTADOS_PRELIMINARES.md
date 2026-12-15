# Resultados preliminares del entorno de implementación

Entorno de implementación: Linux x86_64 del entorno de trabajo, GCC 14.2, sin CMake ni Rscript disponibles.

| Comprobación | Resultado observado | Alcance |
|---|---|---|
| Compilación estricta C23 de NumAlg, Opt e IdentSys | PASS | Enlace directo contra los snapshots fijados; flags `-Wall -Wextra -Werror -Wpedantic -fno-fast-math -ffp-contract=off` |
| `tests/test_identsys.c` | PASS, 19 verificaciones | Contrato de ajuste MIMO, holdout, errores, alias, cotas y escalas |
| Consumidor C de ejemplo | PASS; parámetro `1.99999999999`, RMSE de validación `6.47e-11` | Enlace/ejecución directa contra objetos compilados; no es prueba CMake instalada |
| ASan/UBSan | PASS con `ASAN_OPTIONS=detect_leaks=0` | LeakSanitizer del entorno finalizó con error fatal propio al activarse; no se interpreta como hallazgo del producto |
| CMake/CTest e instalación de paquete | No ejecutados aquí | Requieren CMake y prefijos instalados en macOS; ejecutar `scripts/validate_macos.sh` |
| Oráculo R independiente | No ejecutado aquí | Rscript no está instalado en este entorno; ejecutar después en RStudio |

Estos resultados describen únicamente la comprobación auxiliar en Linux. Las puertas definitivas H01 ejecutadas en el Mac del usuario y el oráculo R se registran en [`RESULTADOS_H01_MACOS.md`](RESULTADOS_H01_MACOS.md).
