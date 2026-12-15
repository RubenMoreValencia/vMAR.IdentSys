# vMAR.IdentSys

**vMAR.IdentSys** implementa identificación paramétrica de modelos a partir de datos de entrenamiento y una evaluación separada con datos de validación. La implementación H01 expone una biblioteca compartida en C23 y un contrato público estable para la versión 0.1.0.

La biblioteca minimiza una función de mínimos cuadrados no lineales acotada mediante `vMAR.Opt`. El modelo se suministra mediante una función de evaluación del consumidor: IdentSys no integra ecuaciones, no aprende un modelo neuronal y no modifica el modelo aportado. Además calcula métricas por salida y estima el rango local de la matriz de sensibilidades mediante QR con pivoteo de `vMAR.NumAlg`.

## Alcance H01

- Ajuste batch de parámetros físicos con cotas opcionales.
- Datos de estado, entrada, salida y tiempo con dimensiones independientes; SISO y MIMO.
- Sensibilidades analíticas del modelo respecto de cada parámetro.
- Evaluación diferenciada de entrenamiento y validación, sin usar esta última para ajustar.
- RMSE, MAE y residuo medio por salida; RMSE y MAE normalizados agregados.
- Rango local de sensibilidades, condicionado por escalas y tolerancias declaradas.
- Memoria de trabajo e índices provistos por el llamador; sin asignaciones ni estado global en la rutina de ajuste.

El rango local es un diagnóstico del jacobiano en la solución; por sí solo no demuestra identificabilidad global ni validez del modelo fuera de los datos evaluados.

## Relación con el ecosistema

```mermaid
flowchart TD
    Data["Datos de entrenamiento y validación"] --> Ident["vMAR.IdentSys · ajuste y evaluación"]
    Model["Modelo del consumidor · predicción y sensibilidades"] --> Ident
    Ident --> Opt["vMAR.Opt · mínimos cuadrados acotados"]
    Ident --> Num["vMAR.NumAlg · QRCP y rango local"]
    Upstream["EQUDIF · DMB · MLP"] -. "adaptadores del consumidor, si aplica" .-> Model
    Optional["EstObs · Signal"] -. "composición opcional" .-> Data
```

IdentSys no incorpora las responsabilidades de `vMAR`, `EQUDIF`, `DinDifMBody`, `vMAR.MLP`, `EstObs` o `Signal`. Los dos proveedores de enlace directo en H01 son Opt y NumAlg. Los otros proyectos se pueden conectar fuera del núcleo mediante el callback del modelo y sin añadirlos como dependencias obligatorias.

## Compilación e instalación

Requiere CMake 3.21 o posterior, un compilador C23, `vMAR.NumAlg` 1.3.0 en el commit fijado y `vMAR.Opt` 0.1.0 en el commit fijado. Consulta [`docs/dependencies.lock`](docs/dependencies.lock) y [`docs/ACEPTACION_MACOS.md`](docs/ACEPTACION_MACOS.md) antes de compilar.

El paquete exporta el objetivo `vmar::identsys` y la configuración CMake `vMARIdentSys`. El consumidor enlaza el objetivo importado y provee sus propios buffers conforme a [`docs/API_ABI.md`](docs/API_ABI.md).

## Oráculo R

`reference/run_in_RStudio_IDENTSYS_H01.R` contrasta un caso MIMO lineal mediante `lm.fit` de R base. Es una referencia independiente: no carga la biblioteca C ni sustituye las puertas nativas de compilación, CTest, instalación y consumidor externo.

## Estado

Versión de implementación: **0.1.0**. H01 es el primer alcance implementado. Las puertas nativas macOS y el oráculo RStudio comunicados por el usuario constan como aprobados en [`docs/ESTADO_ACEPTACION.md`](docs/ESTADO_ACEPTACION.md) y [`docs/RESULTADOS_H01_MACOS.md`](docs/RESULTADOS_H01_MACOS.md). La publicación del repositorio corresponde al autor; no se afirma una publicación remota.

## Documentación

- [Especificación H01 y trazabilidad](docs/SPEC_MP_F8_IDENTSYS.md)
- [Arquitectura y proveedores](docs/ARQUITECTURA_ECOSISTEMA.md)
- [Contrato API/ABI](docs/API_ABI.md)
- [Oráculos y pruebas](docs/ORACLES.md)
- [Aceptación macOS](docs/ACEPTACION_MACOS.md)
- [Estado de aceptación](docs/ESTADO_ACEPTACION.md)

