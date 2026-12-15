# Resultados de aceptación IDENTSYS-H01

Resultados comunicados por el usuario desde la máquina de aceptación:

| Entorno/puerta | Resultado |
|---|---|
| macOS | 15.7.9 |
| Compilador | Apple clang 17 (Xcode 17 toolchain) |
| CMake | 3.21.2 |
| Release | Configuración y compilación correctas; `identsys_contract` pasó, CTest 1/1 |
| ASan/UBSan | Configuración y compilación correctas; `identsys_contract` pasó, CTest 1/1 |
| Instalación | Se instalaron `libvmar_identsys.0.1.0.dylib`, header `vmar_identsys/identsys.h` y paquete CMake `vMARIdentSys` |
| Consumidor externo | `installed IdentSys consumer PASS`; parámetro ajustado `1.99999999999`; RMSE validación `6.47e-11` |
| ABI observado | `vmar_identsys_fit`, `vmar_identsys_status_string`, `vmar_identsys_workspace_required` |
| Oráculo independiente R | PASS; parámetros `[2, -0.5]`, RMSE entrenamiento `1.29e-15`, RMSE por salida en validación `[0.2, 1.14842362651e-15]`, RMSE normalizada `0.141421356237` |

Durante el enlace, Apple ld mostró `warning: ignoring duplicate libraries: '-lm'` en la biblioteca, el test y el consumidor. La advertencia no detuvo ninguna puerta: CTest aprobó y el consumidor instalado se ejecutó correctamente.

## Dependencias verificadas para esta revisión

- NumAlg fuente: HEAD `3f358526315363b17569ae3a00ba37a810f92695`, `main...origin/main`, sin cambios comunicados.
- Opt fuente: carpeta sin metadatos Git. Los SHA-256 de `CMakeLists.txt`, `src/opt.c`, `include/vmar_opt/opt.h` y `cmake/vmar_optConfig.cmake.in` coincidieron con el snapshot del commit `54ebbf9abd595889d16fd2b2c8ea7742b92748c6`; el header instalado también coincidió. La biblioteca instalada expuso los símbolos esperados.
- Los commits y sus roles están fijados en [`dependencies.lock`](dependencies.lock). No se reemplazaron por HEAD ni se actualizaron durante la aceptación.

Este informe registra resultados terminal/RStudio proporcionados por el usuario el 14-12-2026. IdentSys 0.1.0 queda con las puertas H01 locales aprobadas. No acredita publicación remota, etiqueta Git ni revisión de una futura copia con contenido distinto.
