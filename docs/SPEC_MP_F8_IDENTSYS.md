# vMAR.IdentSys — alcance H01 de MP-F8

## Base rectora

El Plan Maestro sitúa la identificación y el análisis en la capa de observación y decisión (D05). La Directiva de escalabilidad funcional y coordinación horizontal (DEH 1.0, §11) registra `IdentSys` como MP-F8 / SPEC-12, con proveedores previstos `Opt`, `EstObs` y `Signal`, y fuentes de modelos posibles en `EQUDIF`, `DinDifMBody` y `MLP`. Atribuye a IdentSys la identificación de parámetros y la validación fuera de ajuste. Los documentos rectores no definen una API matemática completa; H01 fija una primera unidad operativa verificable dentro de esa responsabilidad.

## Requisitos implementados

| ID | Requisito verificable | Evidencia |
|---|---|---|
| IS-H01-01 | Ajustar parámetros físicos con mínimos cuadrados no lineales y cotas opcionales | `vmar_identsys_fit`; usa `vmar::opt` |
| IS-H01-02 | Recibir predicción y sensibilidades del modelo por callback | `vmar_identsys_model_evaluate_fn` |
| IS-H01-03 | Mantener dimensiones independientes para parámetros, estado, entrada, salida y muestras | `vmar_identsys_problem` y `vmar_identsys_dataset` |
| IS-H01-04 | Evaluar validación por separado después del ajuste | `training` y `validation` son datasets distintos; validación sin sensibilidades |
| IS-H01-05 | Reportar RMSE, MAE y residuo medio por salida, además de errores normalizados agregados | `vmar_identsys_metrics` |
| IS-H01-06 | Estimar rango local de la sensibilidad escalada y exponer su umbral | `vmar_nab_qrcp`, `vmar_nab_qr_rank` |
| IS-H01-07 | No asignar memoria ni mantener estado global durante el ajuste | consulta de workspace y buffers del llamador |
| IS-H01-08 | Preservar resultados de salida si ocurre un error | commit transaccional de parámetros y resultado |

El contrato admite modelos SISO y MIMO, sistemas lineales o no lineales y datos muestreados en instantes suministrados. El callback representa el modelo en los puntos observados; no implica un integrador ni una API de simulación continua.

## Definición numérica

Para cada muestra `i` y salida `j`, el residuo normalizado es

\[
r_{ij}(\theta)=\frac{\hat y_{ij}(\theta)-y_{ij}}{s_j},\qquad
J(\theta)=\frac{1}{2N}\sum_{i=1}^{N}\sum_{j=1}^{n_y}r_{ij}(\theta)^2,
\]

donde `s_j > 0` es la escala de salida declarada y `N` es el número de escalares observados (`muestras × salidas`). El gradiente se forma con la sensibilidad analítica `dŷ/dθ` suministrada por el callback y con las escalas de parámetros `θ = centro + escala × z`. Las cotas físicas se transforman a coordenadas `z` antes de invocar Opt.

Los errores agregados normalizados son la raíz del promedio de `r²` y el promedio de `|r|`. Las métricas individuales se expresan en las unidades originales de cada salida. El residuo medio tiene signo `predicción − observación`.

La sensibilidad para el diagnóstico de rango tiene elementos `(dŷ/dz)/s_j`. QR con pivoteo produce una estimación de rango dependiente de las tolerancias absoluta y relativa elegidas. El rango reportado es local, condicionado por el punto ajustado, las escalas y el jacobiano callback.

## Exclusiones H01

- Integración temporal, construcción o identificación automática de la estructura del modelo.
- Estimación recursiva/online, elección de experimentos, búsqueda multinicio o identificabilidad global.
- Derivación automática; H01 exige sensitividades del callback.
- Solución de DAE, optimización general, control, contacto, aprendizaje de políticas o ajuste de pesos neuronales.
- Dependencias obligatorias de `vMAR`, `EQUDIF`, `DinDifMBody`, `MLP`, `EstObs` o `Signal`.

Los adaptadores a proveedores de modelos o preprocesamiento solo se añadirán con una tarea concreta aprobada y sin duplicar su función.

## Condiciones y límites de interpretación

El consumidor declara unidades, centros, escalas, cotas y tolerancias. Las filas de entrenamiento y validación deben ser disjuntas en memoria y representar una partición definida antes del ajuste. Un estado/entrada opcional se representa con dimensión cero y puntero nulo. Los datos suministrados deben estar en unidades coherentes con el callback. Las tolerancias no corrigen mal condicionamiento del modelo ni prueban estabilidad de parámetros; deben informarse junto con el resultado.

