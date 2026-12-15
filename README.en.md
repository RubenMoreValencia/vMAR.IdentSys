# vMAR.IdentSys

**vMAR.IdentSys** identifies model parameters from training data and evaluates them on a separate validation set. H01 provides a C23 shared library and a public contract for version 0.1.0.

The library minimizes bounded nonlinear least squares through `vMAR.Opt`. The consumer supplies a model evaluation callback. IdentSys does not integrate equations, train a neural model, or modify the supplied model. It also computes per-output metrics and estimates the local rank of the sensitivity matrix using pivoted QR from `vMAR.NumAlg`.

## H01 scope

- Batch fitting of physical parameters with optional bounds.
- Independent state, input, output, and time dimensions; SISO and MIMO data.
- Analytic model sensitivities with respect to each parameter.
- Separate training and validation evaluation; validation data are not used for fitting.
- Per-output RMSE, MAE, and mean residual; pooled normalized RMSE and MAE.
- Local sensitivity-rank diagnostic with declared scales and tolerances.
- Caller-owned real and index workspaces; no allocation or global state in the fit routine.

Local rank is a Jacobian diagnostic at the fitted point. It does not establish global identifiability or model validity outside the evaluated data.

## Ecosystem relationship

```mermaid
flowchart TD
    Data["Training and validation data"] --> Ident["vMAR.IdentSys · fit and evaluate"]
    Model["Consumer model · predictions and sensitivities"] --> Ident
    Ident --> Opt["vMAR.Opt · bounded least squares"]
    Ident --> Num["vMAR.NumAlg · QRCP and local rank"]
    Upstream["EQUDIF · DMB · MLP"] -. "consumer adapters, when applicable" .-> Model
    Optional["EstObs · Signal"] -. "optional composition" .-> Data
```

IdentSys does not take over the responsibilities of `vMAR`, `EQUDIF`, `DinDifMBody`, `vMAR.MLP`, `EstObs`, or `Signal`. Opt and NumAlg are the two direct H01 link dependencies. Other ecosystem projects may be composed by the model callback without becoming mandatory dependencies.

## Build and install

Requires CMake 3.21 or later, a C23 compiler, `vMAR.NumAlg` 1.3.0 at the pinned commit, and `vMAR.Opt` 0.1.0 at the pinned commit. See [`docs/dependencies.lock`](docs/dependencies.lock) and [`docs/ACEPTACION_MACOS.md`](docs/ACEPTACION_MACOS.md) before building.

The package exports the `vmar::identsys` target and the `vMARIdentSys` CMake configuration. Consumers link the imported target and provide their own buffers as described in [`docs/API_ABI.md`](docs/API_ABI.md).

## R oracle

`reference/run_in_RStudio_IDENTSYS_H01.R` independently checks a linear MIMO case using base R `lm.fit`. It does not load the C library and does not replace native build, CTest, install, or external-consumer gates.

## Status

Implementation version: **0.1.0**. H01 is the first implemented scope. The user-reported native macOS gates and RStudio oracle are recorded as passed in [`docs/ESTADO_ACEPTACION.md`](docs/ESTADO_ACEPTACION.md) and [`docs/RESULTADOS_H01_MACOS.md`](docs/RESULTADOS_H01_MACOS.md). Repository publication remains with the author; no remote publication is claimed.

