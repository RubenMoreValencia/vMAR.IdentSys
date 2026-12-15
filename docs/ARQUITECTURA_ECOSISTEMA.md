# Arquitectura y responsabilidades

## Frontera funcional

IdentSys recibe los datasets de ajuste y validación, los parámetros físicos y escalas, y una función que evalúa el modelo y sus sensibilidades. Dirige la selección del subconjunto de parámetros estimados, el ajuste y la comparación fuera de ajuste. No crea ni integra la dinámica.

```mermaid
flowchart LR
    Consumer["Consumidor y modelo"] -->|predicción y sensibilidad| Ident["vMAR.IdentSys"]
    Data["Datos separados: ajuste / validación"] --> Ident
    Ident -->|ajuste acotado| Opt["vMAR.Opt"]
    Ident -->|QRCP / rango local| Num["vMAR.NumAlg"]
```

## Matriz de uso y pins

| Componente | Papel frente a IdentSys | Versión / commit de la fuente revisada | Estado comprobable |
|---|---|---|---|
| `vMAR.Opt` | Solver de mínimos cuadrados no lineales acotados; callback objetivo/gradiente | 0.1.0 / `54ebbf9abd595889d16fd2b2c8ea7742b92748c6` | H01 y oráculo R comunicados como PASS en la sesión anterior; fuente local de snapshot limpia, sin etiqueta apuntada a HEAD |
| `vMAR.NumAlg` | QR con pivoteo y política de rango local | 1.3.0 / `3f358526315363b17569ae3a00ba37a810f92695` | Commit exacto revisado; sin etiqueta apuntada a HEAD en el snapshot. No sustituir el pin por una revisión posterior |
| `vMAR.EstObs` | Estimación de estado y observabilidad finita; composición opcional del consumidor | 0.1.0 / `42706a61686fb8bfff65acb04a60cccb148fb039` | El usuario comunicó puertas nativas y oráculo R H01 PASS en conversación previa; no se enlaza directamente |
| `vMAR.Signal` | Operaciones de señal para el preprocesamiento que requiera una aplicación | 0.1.0 / `56ef7861e08de9d286171af26dd3fa0ea9099e18` | El usuario indicó su publicación y compartió el repositorio; integración no necesaria para H01 |
| `vMAR.EQUDIF` | Contratos de sistemas de estado y entradas; potencial adaptador del modelo | 0.5.0 / `acdbf7191c42880f90183db5ae110d966e2f75df` | Fuente revisada como desarrollo EQ-F5; no es dependencia directa |
| `vMAR.DinDifMBody` | Modelos dinámicos/mecánicos potenciales para el callback | 1.1.0 / `4dbb4ee3deb527c42aaaa7531df1def4d53693d3` | Snapshot de trabajo revisado; no es dependencia directa |
| `vMAR.MLP` | Posible fuente predictiva si el estudio la requiere | 0.1.2 / `2636e71df9573c61cf59a1dbd0abc5b014b04c3d` | Solo callback opcional; no se requiere entrenamiento neuronal |

Los datos de versión y commit se contrastaron con los `CMakeLists.txt`, `README` y metadatos Git incluidos en las fuentes adjuntas del proyecto. Un commit sin etiqueta no se describe como versión publicada. Los resultados de aceptación comunicados por el usuario se conservan como evidencia de conversación; no se presentan como pruebas ejecutadas aquí.

## Dependencias de construcción

H01 enlaza directamente solo `vMAR.Opt` y `vMAR.NumAlg`, con pins inmutables registrados en [`dependencies.lock`](dependencies.lock). Opt ya depende de NumAlg; IdentSys usa NumAlg directamente para QRCP y rango. EstObs, Signal y los motores de modelos quedan fuera del grafo de dependencias requerido.

