# Aceptación nativa en macOS

## Primera comprobación: rutas, pins y herramientas

Antes de compilar, desde Terminal ejecuta el bloque de verificación inicial que se entrega en el chat. Debe confirmar el commit exacto de NumAlg y Opt, los paquetes CMake instalados, CMake, compilador y la carpeta IdentSys. Si cualquier ruta o hash difiere, detente y comparte la salida: no cambies pins ni enlaces a HEAD.

## Puertas nativas agrupadas

Tras revisar la salida inicial, define `NUMALG_PREFIX` y `OPT_PREFIX` con los prefijos realmente existentes y ejecuta una sola vez:

```sh
"$ROOT/vMAR.IdentSys/scripts/validate_macos.sh" \
  "$NUMALG_PREFIX" "$OPT_PREFIX" "$VALIDACION"
```

El script corre en orden: configuración Release, compilación, CTest; configuración y CTest con AddressSanitizer/UndefinedBehaviorSanitizer; instalación; configuración/compilación/ejecución de consumidor instalado; inventario de símbolos. Guarda logs dentro de `VALIDACION` y se detiene si ese directorio ya existe. El éxito global se imprime solo si todas las puertas terminan correctamente.

## Oráculo RStudio

Ejecutar solo después de aprobar las puertas nativas. En RStudio:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.IdentSys")
source("reference/run_in_RStudio_IDENTSYS_H01.R", encoding = "UTF-8")
```

Debe imprimir `IDENTSYS-H01 independent R oracle PASS`. El script no llama a la biblioteca nativa. Registra la salida junto con la revisión de los fuentes probados.

## Cierre de aceptación

Después de ejecutar las puertas, se incorporarán a `docs/ESTADO_ACEPTACION.md` los logs, revisión fuente y hashes observados. Actualiza `SHA256SUMS` únicamente después de la revisión documental final. Un hash correcto acredita integridad de archivos, no aprobación de una prueba.

