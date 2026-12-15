# Registro de cambios

## 0.1.0 — IDENTSYS-H01

- Primera implementación de vMAR.IdentSys para identificación paramétrica batch con validación separada.
- Ajuste no lineal acotado a través de vMAR.Opt y diagnóstico del rango local con QRCP de vMAR.NumAlg.
- API C23 con callback de modelo/sensibilidades, métricas por salida y workspaces del llamador.
- Incorporados pruebas C, consumidor CMake instalado, oráculo de referencia independiente en R y documentación bilingüe.
- NumAlg y Opt quedan fijados a commits concretos; véase `docs/dependencies.lock`.
- Aceptación H01 macOS (Release, ASan/UBSan, instalación y consumidor externo) y oráculo RStudio aprobados localmente; resultados en `docs/RESULTADOS_H01_MACOS.md`.
- Versión de implementación 0.1.0. La publicación del repositorio permanece a cargo del autor.
