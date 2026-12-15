# Oráculos y pruebas de contrato

## Suite C

`tests/test_identsys.c` cubre el ajuste MIMO de dos parámetros, recuperación de parámetros, rank local completo, entrenamiento casi exacto, validación deliberadamente distinta del entrenamiento, métricas por salida, callback fallido con salidas intactas, workspace corto, alias, cotas e escala inválida. La suite imprime el número de aserciones al pasar.

## Oráculo R independiente

`reference/run_in_RStudio_IDENTSYS_H01.R` construye las mismas matrices lineales y obtiene los parámetros mediante `lm.fit` de R base. Calcula independientemente métricas de holdout y rango QR; no abre la biblioteca C ni llama a IdentSys, Opt o NumAlg.

## Consumidor instalado

`examples/installed_consumer` configura desde el paquete instalado, enlaza `vmar::identsys` y ejecuta el ajuste por la API pública. Esta puerta verifica el header instalado, el target CMake y el enlace/ejecución fuera del árbol de compilación.

## Límites de las pruebas

El caso lineal exacto prueba el contrato numérico del H01, no cubre todas las clases de modelos no lineales ni demuestra estabilidad estadística, identificabilidad global, consistencia del modelo físico o rendimiento en producción. El oráculo en R comprueba fórmulas independientes, no ABI C. El estado de cada puerta debe actualizarse solo a partir de su log observado.

