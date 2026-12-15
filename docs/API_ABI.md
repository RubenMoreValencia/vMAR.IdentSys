# Contrato API/ABI — vMAR.IdentSys 0.1.0

## API pública

Header: `include/vmar_identsys/identsys.h`. Biblioteca: `vmar_identsys` / paquete CMake `vMARIdentSys`, objetivo importado `vmar::identsys`. ABI C, estándar C23; el header contiene `extern "C"` para inclusión desde C++.

La función `vmar_identsys_fit` recibe un problema inmutable, opciones completas, el vector inicial y todos los buffers de salida y trabajo. Las dimensiones son explícitas e independientes. Cada dataset contiene arreglos contiguos en orden muestra-salida, muestra-estado y muestra-entrada. `time` es opcional; estado y entrada pueden tener dimensión cero, en cuyo caso su puntero es nulo.

El callback debe escribir todas las predicciones y, cuando recibe `sensitivity != NULL`, todas las derivadas `d(predicción)/d(parámetro físico)` en orden `[muestra, salida, parámetro]`. Debe ser determinista durante una llamada de ajuste y no modificar los datos. El callback recibe los datos ya observados; no se invoca un integrador.

## Unidades y escalado

El consumidor mantiene unidades físicas coherentes para parámetros, entradas, estados y salidas. `parameter_center` y `parameter_scale` trasladan el ajuste a `z=(θ−centro)/escala`; cada escala de parámetro debe ser finita y estrictamente positiva. Cotas e inicialización están en unidades físicas. `output_scale` debe ser finita y estrictamente positiva y normaliza errores y sensibilidades.

No hay unidades universales impuestas por IdentSys: cada integración debe documentar las unidades de su modelo y datos. Los arreglos de tiempo no habilitan por sí solos un método de integración ni garantizan un muestreo uniforme.

## Resultados, tolerancias y errores

`termination` distingue gradiente proyectado, máximo de iteraciones y estancamiento de búsqueda lineal. Estos son resultados del algoritmo: `fit` puede retornar `VMAR_IDENTSYS_OK` y reportarlos en `result`. No equivalen a un criterio científico de aceptación. El consumidor debe decidir si el residuo de validación y el rango local son adecuados para su aplicación.

La tolerancia de gradiente proyectado y los parámetros Armijo/contracción/paso mínimo se transmiten explícitamente a Opt. Las tolerancias absoluta y relativa del rango se transmiten a NumAlg. La condición local de rango depende de esas tolerancias y del escalado; el resultado incluye el umbral aplicado. Se recomienda informar ambos valores con los resultados.

Estados de error: argumento o dimensión inválidos, desbordamiento/capacidad, alias de buffers, valor no finito, workspace insuficiente, callback del modelo fallido, error del optimizador, error NumAlg y fallo de rango/convergencia numérica. Si se devuelve error, el vector ajustado y el resultado no se comprometen. Todos los buffers deben ser válidos y no solaparse conforme al contrato; el workspace lo consulta `vmar_identsys_workspace_required`.

## Compatibilidad

Los tamaños y disposición de estructuras son parte de la ABI 0.1.0. No se promete compatibilidad binaria entre versiones mayores; consumidores deben compilar contra el header y paquete instalados juntos. La compatibilidad CMake se limita al mismo minor mediante `SameMinorVersion`. La biblioteca exporta símbolos `vmar_identsys_*`.

## Uso de memoria y concurrencia

La rutina no asigna memoria ni conserva estado global. Cada llamada requiere workspaces independientes; por tanto, llamadas concurrentes son posibles si callbacks, datos y todos los buffers del llamador son independientes o seguros para concurrencia. El callback puede tener estado externo y su seguridad es responsabilidad del consumidor.

