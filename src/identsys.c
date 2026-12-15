#include "vmar_identsys/identsys.h"

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#include <vmar_numalg/numalg.h>
#include <vmar_opt/opt.h>

typedef struct { uintptr_t begin, end; int valid; } span;

typedef struct {
    const vmar_identsys_problem *problem;
    double *physical_parameters;
    double *predicted;
    double *sensitivity;
    size_t observations;
    size_t parameter_count;
    size_t output_dimension;
    vmar_identsys_status failure;
} objective_context;

static int add_size(size_t a, size_t b, size_t *out) {
    if (a > SIZE_MAX - b) return 0;
    *out = a + b;
    return 1;
}

static int mul_size(size_t a, size_t b, size_t *out) {
    if (a != 0 && b > SIZE_MAX / a) return 0;
    *out = a * b;
    return 1;
}

static int span_make(const void *ptr, size_t bytes, span *out) {
    uintptr_t begin;
    if (out == NULL) return 0;
    *out = (span){0, 0, 0};
    if (bytes == 0) return 1;
    if (ptr == NULL) return 0;
    begin = (uintptr_t)ptr;
    if (bytes > UINTPTR_MAX - begin) return 0;
    *out = (span){begin, begin + bytes, 1};
    return 1;
}

static int span_overlap(span a, span b) {
    return a.valid && b.valid && a.begin < b.end && b.begin < a.end;
}

static int array_span(const void *ptr, size_t count, size_t width, span *out) {
    size_t bytes;
    return mul_size(count, width, &bytes) && span_make(ptr, bytes, out);
}

static int finite_array(const double *values, size_t count) {
    if (count != 0 && values == NULL) return 0;
    for (size_t i = 0; i < count; ++i)
        if (!isfinite(values[i])) return 0;
    return 1;
}

static int positive_finite_array(const double *values, size_t count) {
    if (!finite_array(values, count)) return 0;
    for (size_t i = 0; i < count; ++i)
        if (!(values[i] > 0.0)) return 0;
    return 1;
}

static vmar_identsys_status map_opt_status(vmar_opt_status status) {
    if (status == VMAR_OPT_OK) return VMAR_IDENTSYS_OK;
    if (status == VMAR_OPT_ERR_DIMENSION || status == VMAR_OPT_ERR_CAPACITY)
        return VMAR_IDENTSYS_ERR_CAPACITY;
    if (status == VMAR_OPT_ERR_WORKSPACE) return VMAR_IDENTSYS_ERR_WORKSPACE;
    if (status == VMAR_OPT_ERR_NONFINITE) return VMAR_IDENTSYS_ERR_NONFINITE;
    if (status == VMAR_OPT_ERR_ALIAS) return VMAR_IDENTSYS_ERR_ALIAS;
    if (status == VMAR_OPT_ERR_ARGUMENT) return VMAR_IDENTSYS_ERR_ARGUMENT;
    return VMAR_IDENTSYS_ERR_OPTIMIZER;
}

static vmar_identsys_status map_numalg_status(vmar_na_status status) {
    if (status == VMAR_NA_OK) return VMAR_IDENTSYS_OK;
    if (status == VMAR_NA_ERR_CAPACITY || status == VMAR_NA_ERR_DIMENSION)
        return VMAR_IDENTSYS_ERR_CAPACITY;
    if (status == VMAR_NA_ERR_WORKSPACE) return VMAR_IDENTSYS_ERR_WORKSPACE;
    if (status == VMAR_NA_ERR_ALIAS) return VMAR_IDENTSYS_ERR_ALIAS;
    if (status == VMAR_NA_ERR_NONFINITE) return VMAR_IDENTSYS_ERR_NONFINITE;
    if (status == VMAR_NA_ERR_RANGE || status == VMAR_NA_ERR_NO_CONVERGENCE)
        return VMAR_IDENTSYS_ERR_NUMERICAL;
    return VMAR_IDENTSYS_ERR_NUMALG;
}

const char *vmar_identsys_status_string(vmar_identsys_status status) {
    switch (status) {
    case VMAR_IDENTSYS_OK: return "ok";
    case VMAR_IDENTSYS_ERR_ARGUMENT: return "invalid argument";
    case VMAR_IDENTSYS_ERR_DIMENSION: return "invalid dimension";
    case VMAR_IDENTSYS_ERR_CAPACITY: return "capacity or size overflow";
    case VMAR_IDENTSYS_ERR_ALIAS: return "forbidden buffer overlap";
    case VMAR_IDENTSYS_ERR_NONFINITE: return "non-finite value";
    case VMAR_IDENTSYS_ERR_WORKSPACE: return "insufficient workspace";
    case VMAR_IDENTSYS_ERR_MODEL: return "model callback failed";
    case VMAR_IDENTSYS_ERR_OPTIMIZER: return "optimizer failed";
    case VMAR_IDENTSYS_ERR_NUMALG: return "NumAlg operation failed";
    case VMAR_IDENTSYS_ERR_NUMERICAL: return "numerical range or convergence failure";
    default: return "unknown status";
    }
}

static vmar_identsys_status workspace_counts(size_t np, size_t nt, size_t nv,
                                              size_t ny, size_t *doubles,
                                              size_t *indices,
                                              size_t *qr_rows_out,
                                              size_t *qr_cols_out,
                                              size_t *qr_doubles_out,
                                              size_t *qr_indices_out) {
    size_t train_obs, valid_obs, jac_count, qr_matrix, k, opt_doubles;
    size_t qr_doubles, qr_indices, total = 0, part;
    vmar_na_status ns;
    vmar_opt_status os;
    if (np == 0 || nt == 0 || nv == 0 || ny == 0)
        return VMAR_IDENTSYS_ERR_DIMENSION;
    if (!mul_size(nt, ny, &train_obs) || !mul_size(nv, ny, &valid_obs) ||
        !mul_size(train_obs, np, &jac_count) ||
        !mul_size(train_obs, np, &qr_matrix))
        return VMAR_IDENTSYS_ERR_CAPACITY;
    ns = vmar_nab_workspace_required(train_obs, np, 1, &qr_doubles, &qr_indices);
    if (ns != VMAR_NA_OK) return map_numalg_status(ns);
    os = vmar_opt_workspace_required(np, &opt_doubles);
    if (os != VMAR_OPT_OK) return map_opt_status(os);
    k = train_obs < np ? train_obs : np;
    /* Six parameter vectors: initial/solution in scaled coordinates, scaled
     * bounds, physical callback parameters, and final transactional result. */
    if (!mul_size(np, 6, &part) || !add_size(total, part, &total) ||
        !add_size(total, opt_doubles, &total) ||
        !add_size(total, train_obs, &total) ||
        !add_size(total, jac_count, &total) ||
        !add_size(total, valid_obs, &total) ||
        !add_size(total, qr_matrix, &total) ||
        !add_size(total, qr_matrix, &total) ||
        !add_size(total, k, &total) ||
        !add_size(total, qr_doubles, &total) ||
        !mul_size(ny, 6, &part) || !add_size(total, part, &total))
        return VMAR_IDENTSYS_ERR_CAPACITY;
    size_t index_total;
    if (doubles == NULL || indices == NULL) return VMAR_IDENTSYS_ERR_ARGUMENT;
    if (!add_size(np, qr_indices, &index_total)) return VMAR_IDENTSYS_ERR_CAPACITY;
    *doubles = total;
    *indices = index_total;
    if (qr_rows_out != NULL) *qr_rows_out = train_obs;
    if (qr_cols_out != NULL) *qr_cols_out = np;
    if (qr_doubles_out != NULL) *qr_doubles_out = qr_doubles;
    if (qr_indices_out != NULL) *qr_indices_out = qr_indices;
    return VMAR_IDENTSYS_OK;
}

vmar_identsys_status vmar_identsys_workspace_required(
    size_t parameter_count, size_t training_samples, size_t validation_samples,
    size_t output_dimension, size_t *workspace_doubles,
    size_t *workspace_indices) {
    size_t doubles, indices;
    vmar_identsys_status status;
    span dspan, ispan;
    if (workspace_doubles == NULL || workspace_indices == NULL)
        return VMAR_IDENTSYS_ERR_ARGUMENT;
    if (!span_make(workspace_doubles, sizeof *workspace_doubles, &dspan) ||
        !span_make(workspace_indices, sizeof *workspace_indices, &ispan))
        return VMAR_IDENTSYS_ERR_ARGUMENT;
    if (span_overlap(dspan, ispan)) return VMAR_IDENTSYS_ERR_ALIAS;
    status = workspace_counts(parameter_count, training_samples,
                              validation_samples, output_dimension, &doubles,
                              &indices, NULL, NULL, NULL, NULL);
    if (status != VMAR_IDENTSYS_OK) return status;
    *workspace_doubles = doubles;
    *workspace_indices = indices;
    return VMAR_IDENTSYS_OK;
}

static int dataset_valid(const vmar_identsys_dataset *data, size_t ny) {
    size_t cells;
    if (data == NULL || data->sample_count == 0 ||
        data->output_dimension != ny || data->observed == NULL)
        return 0;
    if ((data->state_dimension == 0) != (data->state == NULL) ||
        (data->input_dimension == 0) != (data->input == NULL))
        return 0;
    if (!mul_size(data->sample_count, ny, &cells) ||
        !finite_array(data->observed, cells)) return 0;
    if (data->time != NULL && !finite_array(data->time, data->sample_count))
        return 0;
    if (data->state != NULL &&
        (!mul_size(data->sample_count, data->state_dimension, &cells) ||
         !finite_array(data->state, cells))) return 0;
    if (data->input != NULL &&
        (!mul_size(data->sample_count, data->input_dimension, &cells) ||
         !finite_array(data->input, cells))) return 0;
    return 1;
}

static int options_valid(const vmar_identsys_options *o) {
    return o != NULL && o->max_iterations > 0 &&
        o->max_line_search_steps > 0 &&
        isfinite(o->projected_gradient_tolerance) &&
        o->projected_gradient_tolerance > 0.0 &&
        isfinite(o->armijo_constant) && o->armijo_constant > 0.0 &&
        o->armijo_constant < 1.0 && isfinite(o->step_contraction) &&
        o->step_contraction > 0.0 && o->step_contraction < 1.0 &&
        isfinite(o->minimum_step) && o->minimum_step > 0.0 &&
        isfinite(o->rank_absolute_tolerance) &&
        o->rank_absolute_tolerance >= 0.0 &&
        isfinite(o->rank_relative_tolerance) &&
        o->rank_relative_tolerance >= 0.0;
}

static vmar_identsys_status eval_model(const vmar_identsys_problem *p,
                      const double *theta, const vmar_identsys_dataset *data,
                      double *predicted, double *sensitivity, size_t np,
                      size_t ny) {
    size_t predicted_count, jac_count;
    if (!mul_size(data->sample_count, ny, &predicted_count) ||
        (sensitivity != NULL &&
         !mul_size(predicted_count, np, &jac_count)))
        return VMAR_IDENTSYS_ERR_CAPACITY;
    for (size_t i = 0; i < predicted_count; ++i) predicted[i] = NAN;
    if (sensitivity != NULL)
        for (size_t i = 0; i < jac_count; ++i) sensitivity[i] = NAN;
    if (p->evaluate(np, theta, data, p->model_context, predicted,
                    sensitivity) != 0) return VMAR_IDENTSYS_ERR_MODEL;
    if (!finite_array(predicted, predicted_count) ||
        (sensitivity != NULL && !finite_array(sensitivity, jac_count)))
        return VMAR_IDENTSYS_ERR_NONFINITE;
    return VMAR_IDENTSYS_OK;
}

static int scaled_parameters(const vmar_identsys_problem *p, const double *z,
                             double *theta, size_t np) {
    for (size_t j = 0; j < np; ++j) {
        long double value = (long double)p->parameter_center[j] +
            (long double)p->parameter_scale[j] * (long double)z[j];
        if (!isfinite(value) || fabsl(value) > (long double)DBL_MAX) return 0;
        theta[j] = (double)value;
        if (!isfinite(theta[j])) return 0;
    }
    return 1;
}

static int objective_gradient(size_t n, const double *z, void *context,
                              double *objective, double *gradient) {
    objective_context *ctx = context;
    const vmar_identsys_problem *p = ctx->problem;
    const vmar_identsys_dataset *data = p->training;
    size_t nobs = ctx->observations, ny = ctx->output_dimension, np = n;
    long double loss = 0.0L;
    vmar_identsys_status model_status;
    if (!scaled_parameters(p, z, ctx->physical_parameters, np)) {
        ctx->failure = VMAR_IDENTSYS_ERR_NUMERICAL;
        return 1;
    }
    model_status = eval_model(p, ctx->physical_parameters, data, ctx->predicted,
                              ctx->sensitivity, np, ny);
    if (model_status != VMAR_IDENTSYS_OK) {
        ctx->failure = model_status;
        return 1;
    }
    memset(gradient, 0, np * sizeof *gradient);
    for (size_t sample = 0; sample < data->sample_count; ++sample) {
        for (size_t output = 0; output < ny; ++output) {
            size_t cell = sample * ny + output;
            long double residual =
                ((long double)ctx->predicted[cell] - data->observed[cell]) /
                p->output_scale[output];
            loss += 0.5L * residual * residual;
            for (size_t j = 0; j < np; ++j) {
                size_t ji = cell * np + j;
                long double derivative =
                    (long double)ctx->sensitivity[ji] * p->parameter_scale[j] /
                    p->output_scale[output];
                long double next = (long double)gradient[j] +
                                   residual * derivative;
                if (!isfinite(next) || fabsl(next) > (long double)DBL_MAX) {
                    ctx->failure = VMAR_IDENTSYS_ERR_NUMERICAL;
                    return 1;
                }
                gradient[j] = (double)next;
            }
        }
    }
    loss /= (long double)nobs;
    if (!isfinite(loss) || loss > (long double)DBL_MAX) {
        ctx->failure = VMAR_IDENTSYS_ERR_NUMERICAL;
        return 1;
    }
    *objective = (double)loss;
    for (size_t j = 0; j < np; ++j) {
        gradient[j] /= (double)nobs;
        if (!isfinite(gradient[j])) {
            ctx->failure = VMAR_IDENTSYS_ERR_NUMERICAL;
            return 1;
        }
    }
    return 0;
}

static int metrics_compute(const vmar_identsys_dataset *data,
                           const double *predicted, const double *scale,
                           double *normalized_rmse, double *normalized_mae,
                           double *rmse, double *mae, double *bias) {
    size_t ny = data->output_dimension, nobs;
    long double normalized_square = 0.0L, normalized_abs = 0.0L;
    if (!mul_size(data->sample_count, ny, &nobs)) return 0;
    for (size_t output = 0; output < ny; ++output) {
        long double square = 0.0L, absolute = 0.0L, residual_sum = 0.0L;
        for (size_t sample = 0; sample < data->sample_count; ++sample) {
            size_t cell = sample * ny + output;
            long double r = (long double)predicted[cell] - data->observed[cell];
            long double rn = r / scale[output];
            square += r * r;
            absolute += fabsl(r);
            residual_sum += r;
            normalized_square += rn * rn;
            normalized_abs += fabsl(rn);
        }
        square /= (long double)data->sample_count;
        absolute /= (long double)data->sample_count;
        residual_sum /= (long double)data->sample_count;
        if (!isfinite(square) || square > (long double)DBL_MAX ||
            !isfinite(absolute) || absolute > (long double)DBL_MAX ||
            !isfinite(residual_sum) || fabsl(residual_sum) > (long double)DBL_MAX)
            return 0;
        rmse[output] = sqrt((double)square);
        mae[output] = (double)absolute;
        bias[output] = (double)residual_sum;
        if (!isfinite(rmse[output]) || !isfinite(mae[output]) ||
            !isfinite(bias[output])) return 0;
    }
    normalized_square /= (long double)nobs;
    normalized_abs /= (long double)nobs;
    if (!isfinite(normalized_square) || normalized_square > (long double)DBL_MAX ||
        !isfinite(normalized_abs) || normalized_abs > (long double)DBL_MAX)
        return 0;
    *normalized_rmse = sqrt((double)normalized_square);
    *normalized_mae = (double)normalized_abs;
    return isfinite(*normalized_rmse) && isfinite(*normalized_mae);
}

static int add_input_span(span *list, size_t *count, const void *ptr,
                          size_t items, size_t width) {
    span s;
    if (!array_span(ptr, items, width, &s)) return 0;
    if (s.valid) list[(*count)++] = s;
    return 1;
}

static int datasets_do_not_overlap(const vmar_identsys_dataset *a,
                                   const vmar_identsys_dataset *b) {
    size_t a_state, a_input, a_output, b_state, b_input, b_output;
    span left[4], right[4];
    if (!mul_size(a->sample_count, a->state_dimension, &a_state) ||
        !mul_size(a->sample_count, a->input_dimension, &a_input) ||
        !mul_size(a->sample_count, a->output_dimension, &a_output) ||
        !mul_size(b->sample_count, b->state_dimension, &b_state) ||
        !mul_size(b->sample_count, b->input_dimension, &b_input) ||
        !mul_size(b->sample_count, b->output_dimension, &b_output)) return 0;
    size_t nl = 0, nr = 0;
    if (!add_input_span(left, &nl, a->time, a->time ? a->sample_count : 0, sizeof(double)) ||
        !add_input_span(left, &nl, a->state, a_state, sizeof(double)) ||
        !add_input_span(left, &nl, a->input, a_input, sizeof(double)) ||
        !add_input_span(left, &nl, a->observed, a_output, sizeof(double)) ||
        !add_input_span(right, &nr, b->time, b->time ? b->sample_count : 0, sizeof(double)) ||
        !add_input_span(right, &nr, b->state, b_state, sizeof(double)) ||
        !add_input_span(right, &nr, b->input, b_input, sizeof(double)) ||
        !add_input_span(right, &nr, b->observed, b_output, sizeof(double))) return 0;
    for (size_t i = 0; i < nl; ++i)
        for (size_t j = 0; j < nr; ++j)
            if (span_overlap(left[i], right[j])) return 0;
    return 1;
}

static double *take_double(double **cursor, size_t count) {
    double *out = *cursor;
    *cursor += count;
    return out;
}

static vmar_identsys_status check_problem(const vmar_identsys_problem *p,
                                         const vmar_identsys_options *o,
                                         const double *initial,
                                         double *fitted,
                                         vmar_identsys_result *result) {
    size_t np, ny, i;
    span outputs[9], inputs[32];
    size_t no = 0, ni = 0;
    span result_span, problem_span, options_span, initial_span, fitted_span;
    if (p == NULL || o == NULL || initial == NULL || fitted == NULL ||
        result == NULL || p->training == NULL || p->validation == NULL ||
        p->evaluate == NULL || p->parameter_count == 0) return VMAR_IDENTSYS_ERR_ARGUMENT;
    np = p->parameter_count;
    ny = p->training->output_dimension;
    if (ny == 0 || p->training->sample_count == 0 ||
        p->validation->sample_count == 0) return VMAR_IDENTSYS_ERR_DIMENSION;
    if (!dataset_valid(p->training, ny) || !dataset_valid(p->validation, ny) ||
        p->training->state_dimension != p->validation->state_dimension ||
        p->training->input_dimension != p->validation->input_dimension)
        return VMAR_IDENTSYS_ERR_DIMENSION;
    if (!options_valid(o) || p->parameter_center == NULL ||
        p->parameter_scale == NULL || p->output_scale == NULL ||
        ((p->lower_bounds == NULL) != (p->upper_bounds == NULL)))
        return VMAR_IDENTSYS_ERR_ARGUMENT;
    if (!finite_array(p->parameter_center, np) ||
        !finite_array(initial, np) ||
        !finite_array(p->parameter_scale, np) ||
        !finite_array(p->output_scale, ny))
        return VMAR_IDENTSYS_ERR_NONFINITE;
    if (!positive_finite_array(p->parameter_scale, np) ||
        !positive_finite_array(p->output_scale, ny))
        return VMAR_IDENTSYS_ERR_ARGUMENT;
    if (p->lower_bounds != NULL &&
        (!finite_array(p->lower_bounds, np) || !finite_array(p->upper_bounds, np)))
        return VMAR_IDENTSYS_ERR_NONFINITE;
    for (i = 0; i < np; ++i) {
        if (p->lower_bounds != NULL &&
            (p->lower_bounds[i] > p->upper_bounds[i] ||
             initial[i] < p->lower_bounds[i] || initial[i] > p->upper_bounds[i]))
            return VMAR_IDENTSYS_ERR_ARGUMENT;
    }
    if (!datasets_do_not_overlap(p->training, p->validation)) {
        return VMAR_IDENTSYS_ERR_ALIAS;
    }
    if (!array_span(result, 1, sizeof *result, &result_span) ||
        !array_span(p, 1, sizeof *p, &problem_span) ||
        !array_span(o, 1, sizeof *o, &options_span) ||
        !array_span(initial, np, sizeof *initial, &initial_span) ||
        !array_span(fitted, np, sizeof *fitted, &fitted_span))
        return VMAR_IDENTSYS_ERR_CAPACITY;
    outputs[no++] = result_span;
    outputs[no++] = fitted_span;
    if (span_overlap(result_span, fitted_span)) return VMAR_IDENTSYS_ERR_ALIAS;
    for (i = 0; i < 6; ++i) {
        double *ptr = i < 3 ? (i == 0 ? result->training.rmse_by_output :
            (i == 1 ? result->training.mae_by_output : result->training.mean_residual_by_output)) :
            (i == 3 ? result->validation.rmse_by_output :
            (i == 4 ? result->validation.mae_by_output : result->validation.mean_residual_by_output));
        span s;
        if (ptr == NULL || !array_span(ptr, ny, sizeof *ptr, &s))
            return VMAR_IDENTSYS_ERR_ARGUMENT;
        outputs[no++] = s;
        if (span_overlap(s, result_span) || span_overlap(s, fitted_span))
            return VMAR_IDENTSYS_ERR_ALIAS;
    }
    for (i = 0; i < no; ++i)
        for (size_t j = i + 1; j < no; ++j)
            if (span_overlap(outputs[i], outputs[j])) return VMAR_IDENTSYS_ERR_ALIAS;
    inputs[ni++] = problem_span;
    inputs[ni++] = options_span;
    inputs[ni++] = initial_span;
    if (!array_span(p->training, 1, sizeof *p->training, &inputs[ni++]) ||
        !array_span(p->validation, 1, sizeof *p->validation, &inputs[ni++]))
        return VMAR_IDENTSYS_ERR_CAPACITY;
    if (span_overlap(result_span, problem_span) || span_overlap(fitted_span, problem_span) ||
        span_overlap(result_span, options_span) || span_overlap(fitted_span, options_span) ||
        span_overlap(result_span, initial_span) || span_overlap(fitted_span, initial_span))
        return VMAR_IDENTSYS_ERR_ALIAS;
    if (!add_input_span(inputs, &ni, p->parameter_center, np, sizeof(double)) ||
        !add_input_span(inputs, &ni, p->parameter_scale, np, sizeof(double)) ||
        !add_input_span(inputs, &ni, p->output_scale, ny, sizeof(double)) ||
        !add_input_span(inputs, &ni, p->lower_bounds, p->lower_bounds ? np : 0, sizeof(double)) ||
        !add_input_span(inputs, &ni, p->upper_bounds, p->upper_bounds ? np : 0, sizeof(double)))
        return VMAR_IDENTSYS_ERR_CAPACITY;
    for (size_t j = 0; j < ni; ++j)
        for (size_t k = 0; k < no; ++k)
            if (span_overlap(inputs[j], outputs[k])) return VMAR_IDENTSYS_ERR_ALIAS;
    return VMAR_IDENTSYS_OK;
}

vmar_identsys_status vmar_identsys_fit(
    const vmar_identsys_problem *p, const vmar_identsys_options *o,
    const double *initial, double *fitted, vmar_identsys_result *result,
    double *workspace, size_t workspace_doubles,
    size_t *index_workspace, size_t workspace_indices) {
    size_t np, ny, ntrain, nvalid, nobs, required_d, required_i;
    size_t qr_doubles, qr_indices, qr_k, opt_doubles;
    size_t tmp, i;
    double *cursor, *z_initial, *z_solution, *z_lower, *z_upper;
    double *theta, *opt_work, *train_pred, *train_jac, *valid_pred;
    double *qr_input, *qr_factor, *tau, *numalg_work;
    double *train_rmse, *train_mae, *train_bias;
    double *valid_rmse, *valid_mae, *valid_bias;
    size_t *perm, *numalg_indices;
    vmar_opt_problem opt_problem;
    vmar_opt_options opt_options;
    vmar_opt_result opt_result;
    vmar_na_rank_info rank_info;
    objective_context ctx;
    vmar_identsys_result committed;
    vmar_identsys_status status;
    vmar_na_status ns;
    vmar_opt_status os;
    span work_span, index_span, output_span[9], input_span[40];
    size_t nout = 0, nin = 0;

    status = check_problem(p, o, initial, fitted, result);
    if (status != VMAR_IDENTSYS_OK) return status;
    np = p->parameter_count;
    ny = p->training->output_dimension;
    ntrain = p->training->sample_count;
    nvalid = p->validation->sample_count;
    status = workspace_counts(np, ntrain, nvalid, ny, &required_d,
                              &required_i, &nobs, NULL, &qr_doubles,
                              &qr_indices);
    if (status != VMAR_IDENTSYS_OK) return status;
    if (workspace == NULL || index_workspace == NULL ||
        workspace_doubles < required_d || workspace_indices < required_i)
        return VMAR_IDENTSYS_ERR_WORKSPACE;
    if (!array_span(workspace, workspace_doubles, sizeof *workspace, &work_span) ||
        !array_span(index_workspace, workspace_indices, sizeof *index_workspace,
                    &index_span)) return VMAR_IDENTSYS_ERR_CAPACITY;
    os = vmar_opt_workspace_required(np, &opt_doubles);
    if (os != VMAR_OPT_OK) return map_opt_status(os);
    qr_k = nobs < np ? nobs : np;

    /* Recheck workspace separation from every externally owned input/output. */
    output_span[nout++] = (span){(uintptr_t)fitted, (uintptr_t)fitted + np*sizeof(double), 1};
    output_span[nout++] = (span){(uintptr_t)result, (uintptr_t)result + sizeof *result, 1};
    double *metric_ptrs[6] = {result->training.rmse_by_output,
        result->training.mae_by_output, result->training.mean_residual_by_output,
        result->validation.rmse_by_output, result->validation.mae_by_output,
        result->validation.mean_residual_by_output};
    for (i = 0; i < 6; ++i)
        output_span[nout++] = (span){(uintptr_t)metric_ptrs[i],
            (uintptr_t)metric_ptrs[i] + ny*sizeof(double), 1};
    input_span[nin++] = (span){(uintptr_t)p, (uintptr_t)p + sizeof *p, 1};
    input_span[nin++] = (span){(uintptr_t)o, (uintptr_t)o + sizeof *o, 1};
    input_span[nin++] = (span){(uintptr_t)initial, (uintptr_t)initial + np*sizeof(double), 1};
    input_span[nin++] = (span){(uintptr_t)p->training,
        (uintptr_t)p->training + sizeof *p->training, 1};
    input_span[nin++] = (span){(uintptr_t)p->validation,
        (uintptr_t)p->validation + sizeof *p->validation, 1};
    double const *input_arrays[5] = {p->parameter_center, p->parameter_scale,
        p->output_scale, p->lower_bounds, p->upper_bounds};
    size_t input_counts[5] = {np, np, ny, p->lower_bounds ? np : 0,
                              p->upper_bounds ? np : 0};
    for (i = 0; i < 5; ++i) {
        span s;
        if (!array_span(input_arrays[i], input_counts[i], sizeof(double), &s))
            return VMAR_IDENTSYS_ERR_CAPACITY;
        if (s.valid) input_span[nin++] = s;
    }
    const vmar_identsys_dataset *ds[2] = {p->training, p->validation};
    for (i = 0; i < 2; ++i) {
        size_t state_n, input_n, output_n;
        if (!mul_size(ds[i]->sample_count, ds[i]->state_dimension, &state_n) ||
            !mul_size(ds[i]->sample_count, ds[i]->input_dimension, &input_n) ||
            !mul_size(ds[i]->sample_count, ds[i]->output_dimension, &output_n))
            return VMAR_IDENTSYS_ERR_CAPACITY;
        const void *ptrs[4] = {ds[i]->time, ds[i]->state, ds[i]->input, ds[i]->observed};
        size_t counts[4] = {ds[i]->time ? ds[i]->sample_count : 0, state_n,
                            input_n, output_n};
        for (size_t j = 0; j < 4; ++j) {
            span s;
            if (!array_span(ptrs[j], counts[j], sizeof(double), &s))
                return VMAR_IDENTSYS_ERR_CAPACITY;
            if (s.valid) input_span[nin++] = s;
        }
    }
    for (i = 0; i < nout; ++i)
        if (span_overlap(work_span, output_span[i]) ||
            span_overlap(index_span, output_span[i])) return VMAR_IDENTSYS_ERR_ALIAS;
    for (i = 0; i < nin; ++i)
        if (span_overlap(work_span, input_span[i]) ||
            span_overlap(index_span, input_span[i])) return VMAR_IDENTSYS_ERR_ALIAS;
    if (span_overlap(work_span, index_span)) return VMAR_IDENTSYS_ERR_ALIAS;

    cursor = workspace;
    z_initial = take_double(&cursor, np);
    z_solution = take_double(&cursor, np);
    z_lower = take_double(&cursor, np);
    z_upper = take_double(&cursor, np);
    theta = take_double(&cursor, np);
    double *final_parameters = take_double(&cursor, np);
    opt_work = take_double(&cursor, opt_doubles);
    train_pred = take_double(&cursor, nobs);
    size_t jac_count;
    if (!mul_size(nobs, np, &jac_count)) return VMAR_IDENTSYS_ERR_CAPACITY;
    train_jac = take_double(&cursor, jac_count);
    if (!mul_size(nvalid, ny, &tmp)) return VMAR_IDENTSYS_ERR_CAPACITY;
    valid_pred = take_double(&cursor, tmp);
    qr_input = take_double(&cursor, jac_count);
    qr_factor = take_double(&cursor, jac_count);
    tau = take_double(&cursor, qr_k);
    numalg_work = take_double(&cursor, qr_doubles);
    train_rmse = take_double(&cursor, ny);
    train_mae = take_double(&cursor, ny);
    train_bias = take_double(&cursor, ny);
    valid_rmse = take_double(&cursor, ny);
    valid_mae = take_double(&cursor, ny);
    valid_bias = take_double(&cursor, ny);
    if ((size_t)(cursor - workspace) != required_d) return VMAR_IDENTSYS_ERR_NUMERICAL;
    perm = index_workspace;
    numalg_indices = index_workspace + np;

    for (i = 0; i < np; ++i) {
        long double z = ((long double)initial[i] - p->parameter_center[i]) /
                        p->parameter_scale[i];
        if (!isfinite(z) || fabsl(z) > (long double)DBL_MAX)
            return VMAR_IDENTSYS_ERR_NUMERICAL;
        z_initial[i] = (double)z;
        z_lower[i] = -DBL_MAX;
        z_upper[i] = DBL_MAX;
        if (p->lower_bounds != NULL) {
            long double lo = ((long double)p->lower_bounds[i] - p->parameter_center[i]) /
                             p->parameter_scale[i];
            long double hi = ((long double)p->upper_bounds[i] - p->parameter_center[i]) /
                             p->parameter_scale[i];
            if (!isfinite(lo) || !isfinite(hi) || fabsl(lo) > (long double)DBL_MAX ||
                fabsl(hi) > (long double)DBL_MAX)
                return VMAR_IDENTSYS_ERR_NUMERICAL;
            z_lower[i] = (double)lo;
            z_upper[i] = (double)hi;
        }
    }
    opt_problem = (vmar_opt_problem){np, objective_gradient, NULL,
        p->lower_bounds == NULL ? NULL : z_lower,
        p->upper_bounds == NULL ? NULL : z_upper};
    ctx = (objective_context){p, theta, train_pred, train_jac, nobs, np, ny,
                              VMAR_IDENTSYS_OK};
    opt_problem.context = &ctx;
    opt_options = (vmar_opt_options){o->max_iterations,
        o->max_line_search_steps, o->projected_gradient_tolerance,
        o->armijo_constant, o->step_contraction, o->minimum_step};
    os = vmar_opt_solve(&opt_problem, &opt_options, z_initial, z_solution,
                        &opt_result, opt_work, opt_doubles);
    if (os != VMAR_OPT_OK)
        return ctx.failure != VMAR_IDENTSYS_OK ? ctx.failure : map_opt_status(os);
    if (ctx.failure != VMAR_IDENTSYS_OK) return ctx.failure;
    if (!scaled_parameters(p, z_solution, theta, np))
        return VMAR_IDENTSYS_ERR_NUMERICAL;
    memcpy(final_parameters, theta, np * sizeof(double));
    status = eval_model(p, theta, p->training, train_pred, train_jac, np, ny);
    if (status != VMAR_IDENTSYS_OK) return status;
    status = eval_model(p, theta, p->validation, valid_pred, NULL, np, ny);
    if (status != VMAR_IDENTSYS_OK) return status;
    double train_nrmse, train_nmae, valid_nrmse, valid_nmae;
    if (!metrics_compute(p->training, train_pred, p->output_scale,
                         &train_nrmse, &train_nmae,
                         train_rmse, train_mae, train_bias) ||
        !metrics_compute(p->validation, valid_pred, p->output_scale,
                         &valid_nrmse, &valid_nmae,
                         valid_rmse, valid_mae, valid_bias))
        return VMAR_IDENTSYS_ERR_NUMERICAL;
    if (!finite_array(train_jac, jac_count)) return VMAR_IDENTSYS_ERR_NONFINITE;
    for (size_t sample = 0; sample < nobs; ++sample) {
        size_t output = sample % ny;
        for (size_t j = 0; j < np; ++j) {
            size_t cell = sample * np + j;
            long double value = (long double)train_jac[cell] *
                p->parameter_scale[j] / p->output_scale[output];
            if (!isfinite(value) || fabsl(value) > (long double)DBL_MAX)
                return VMAR_IDENTSYS_ERR_NUMERICAL;
            qr_input[cell] = (double)value;
        }
    }
    ns = vmar_nab_qrcp((vmar_na_mat){qr_input, nobs, np, np, 1, jac_count},
        (vmar_na_mat_mut){qr_factor, nobs, np, np, 1, jac_count},
        (vmar_na_vec_mut){tau, qr_k, 1, qr_k},
        (vmar_na_perm_mut){perm, np, np},
        (vmar_na_work){{numalg_work, qr_doubles}, numalg_indices, qr_indices});
    if (ns != VMAR_NA_OK) return map_numalg_status(ns);
    ns = vmar_nab_qr_rank((vmar_na_mat){qr_factor, nobs, np, np, 1, jac_count},
        (vmar_na_rank_policy){o->rank_absolute_tolerance,
                              o->rank_relative_tolerance}, &rank_info);
    if (ns != VMAR_NA_OK) return map_numalg_status(ns);

    committed = *result;
    committed.termination = opt_result.termination == VMAR_OPT_TERM_PROJECTED_GRADIENT ?
        VMAR_IDENTSYS_TERM_GRADIENT :
        (opt_result.termination == VMAR_OPT_TERM_MAX_ITERATIONS ?
         VMAR_IDENTSYS_TERM_MAX_ITERATIONS :
         (opt_result.termination == VMAR_OPT_TERM_LINE_SEARCH_STALLED ?
          VMAR_IDENTSYS_TERM_LINE_SEARCH_STALLED : VMAR_IDENTSYS_TERM_NONE));
    committed.iterations = opt_result.iterations;
    committed.objective_evaluations = opt_result.evaluations;
    committed.sensitivity_rank = rank_info.rank;
    committed.objective = opt_result.objective;
    committed.projected_gradient_linf = opt_result.projected_gradient_linf;
    committed.sensitivity_rank_threshold = rank_info.threshold;
    committed.training.normalized_rmse = train_nrmse;
    committed.training.normalized_mae = train_nmae;
    committed.validation.normalized_rmse = valid_nrmse;
    committed.validation.normalized_mae = valid_nmae;
    memcpy(result->training.rmse_by_output, train_rmse, ny * sizeof(double));
    memcpy(result->training.mae_by_output, train_mae, ny * sizeof(double));
    memcpy(result->training.mean_residual_by_output, train_bias, ny * sizeof(double));
    memcpy(result->validation.rmse_by_output, valid_rmse, ny * sizeof(double));
    memcpy(result->validation.mae_by_output, valid_mae, ny * sizeof(double));
    memcpy(result->validation.mean_residual_by_output, valid_bias, ny * sizeof(double));
    *result = committed;
    memcpy(fitted, final_parameters, np * sizeof(double));
    return VMAR_IDENTSYS_OK;
}
