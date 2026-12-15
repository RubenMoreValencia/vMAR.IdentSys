#ifndef VMAR_IDENTSYS_IDENTSYS_H
#define VMAR_IDENTSYS_IDENTSYS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VMAR_IDENTSYS_API_VERSION_MAJOR UINT32_C(0)
#define VMAR_IDENTSYS_API_VERSION_MINOR UINT32_C(1)
#define VMAR_IDENTSYS_API_VERSION_PATCH UINT32_C(0)

typedef enum vmar_identsys_status {
    VMAR_IDENTSYS_OK = 0,
    VMAR_IDENTSYS_ERR_ARGUMENT = 1,
    VMAR_IDENTSYS_ERR_DIMENSION = 2,
    VMAR_IDENTSYS_ERR_CAPACITY = 3,
    VMAR_IDENTSYS_ERR_ALIAS = 4,
    VMAR_IDENTSYS_ERR_NONFINITE = 5,
    VMAR_IDENTSYS_ERR_WORKSPACE = 6,
    VMAR_IDENTSYS_ERR_MODEL = 7,
    VMAR_IDENTSYS_ERR_OPTIMIZER = 8,
    VMAR_IDENTSYS_ERR_NUMALG = 9,
    VMAR_IDENTSYS_ERR_NUMERICAL = 10
} vmar_identsys_status;

typedef enum vmar_identsys_termination {
    VMAR_IDENTSYS_TERM_NONE = 0,
    VMAR_IDENTSYS_TERM_GRADIENT = 1,
    VMAR_IDENTSYS_TERM_MAX_ITERATIONS = 2,
    VMAR_IDENTSYS_TERM_LINE_SEARCH_STALLED = 3
} vmar_identsys_termination;

/* Each dataset has one row per sample and sample-major contiguous arrays.
 * state/input may be NULL exactly when their dimensions are zero. time is
 * optional. observed is required and has samples*output_dimension values. */
typedef struct vmar_identsys_dataset {
    size_t sample_count;
    size_t state_dimension;
    size_t input_dimension;
    size_t output_dimension;
    const double *time;
    const double *state;
    const double *input;
    const double *observed;
} vmar_identsys_dataset;

/* The model supplies predictions and, when sensitivity is non-NULL, the
 * row-major Jacobian d(predicted output)/d(physical parameter). Predictions
 * are sample-major: [sample, output]. Sensitivities are [sample, output,
 * parameter]. A nonzero callback return maps to VMAR_IDENTSYS_ERR_MODEL.
 * IdentSys does not integrate the model or alter its state. */
typedef int (*vmar_identsys_model_evaluate_fn)(
    size_t parameter_count,
    const double *physical_parameters,
    const vmar_identsys_dataset *dataset,
    void *context,
    double *predicted,
    double *sensitivity);

typedef struct vmar_identsys_problem {
    size_t parameter_count;
    const vmar_identsys_dataset *training;
    const vmar_identsys_dataset *validation;
    vmar_identsys_model_evaluate_fn evaluate;
    void *model_context;
    const double *parameter_center;
    const double *parameter_scale;
    const double *output_scale;
    /* Supply both bounds or neither. Bounds and initial values use physical
     * parameter units. The optimizer works in scaled coordinates. */
    const double *lower_bounds;
    const double *upper_bounds;
} vmar_identsys_problem;

typedef struct vmar_identsys_options {
    size_t max_iterations;
    size_t max_line_search_steps;
    double projected_gradient_tolerance;
    double armijo_constant;
    double step_contraction;
    double minimum_step;
    double rank_absolute_tolerance;
    double rank_relative_tolerance;
} vmar_identsys_options;

typedef struct vmar_identsys_metrics {
    double normalized_rmse;
    double normalized_mae;
    double *rmse_by_output;
    double *mae_by_output;
    double *mean_residual_by_output;
} vmar_identsys_metrics;

typedef struct vmar_identsys_result {
    vmar_identsys_termination termination;
    size_t iterations;
    size_t objective_evaluations;
    size_t sensitivity_rank;
    double objective;
    double projected_gradient_linf;
    double sensitivity_rank_threshold;
    vmar_identsys_metrics training;
    vmar_identsys_metrics validation;
} vmar_identsys_result;

const char *vmar_identsys_status_string(vmar_identsys_status status);

/* Returns caller-owned workspace requirements for the supplied dimensions.
 * All outputs are committed only on success. */
vmar_identsys_status vmar_identsys_workspace_required(
    size_t parameter_count,
    size_t training_samples,
    size_t validation_samples,
    size_t output_dimension,
    size_t *workspace_doubles,
    size_t *workspace_indices);

/* Minimize normalized training least squares with the pinned Opt solver,
 * evaluate the independent holdout set, and estimate local parameter rank
 * from the scaled training sensitivity matrix using NumAlg pivoted QR.
 * `initial_parameters` and `fitted_parameters` use physical parameter units.
 * Options are explicit; the routine allocates no memory and retains no state.
 * fitted_parameters and result are unchanged on any API or numerical error.
 * Algorithmic termination (including max iterations) returns OK and is
 * reported in result->termination. */
vmar_identsys_status vmar_identsys_fit(
    const vmar_identsys_problem *problem,
    const vmar_identsys_options *options,
    const double *initial_parameters,
    double *fitted_parameters,
    vmar_identsys_result *result,
    double *workspace,
    size_t workspace_doubles,
    size_t *index_workspace,
    size_t workspace_indices);

#ifdef __cplusplus
}
#endif
#endif
