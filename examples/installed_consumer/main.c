#include <vmar_identsys/identsys.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int model(size_t np, const double *theta,
                 const vmar_identsys_dataset *data, void *context,
                 double *predicted, double *sensitivity) {
    (void)context;
    if (np != 1 || data->state_dimension != 1 || data->input_dimension != 0 ||
        data->output_dimension != 1) return 1;
    for (size_t i = 0; i < data->sample_count; ++i) {
        predicted[i] = theta[0] * data->state[i];
        if (sensitivity != NULL) sensitivity[i] = data->state[i];
    }
    return 0;
}

int main(void) {
    const double train_x[] = {1, 2, 3, 4};
    const double train_y[] = {2, 4, 6, 8};
    const double valid_x[] = {5, 6};
    const double valid_y[] = {10, 12};
    const vmar_identsys_dataset train = {4, 1, 0, 1, NULL, train_x, NULL, train_y};
    const vmar_identsys_dataset valid = {2, 1, 0, 1, NULL, valid_x, NULL, valid_y};
    const double center[] = {0}, scale[] = {1}, output_scale[] = {1};
    const double lower[] = {0}, upper[] = {5}, initial[] = {0.5};
    double fitted[] = {-1}, rmse_train[1], mae_train[1], bias_train[1];
    double rmse_valid[1], mae_valid[1], bias_valid[1];
    vmar_identsys_problem problem = {1, &train, &valid, model, NULL,
        center, scale, output_scale, lower, upper};
    vmar_identsys_options options = {500, 40, 1e-10, 1e-4, 0.5,
        1e-12, 1e-12, 1e-10};
    vmar_identsys_result result = {0};
    result.training.rmse_by_output = rmse_train;
    result.training.mae_by_output = mae_train;
    result.training.mean_residual_by_output = bias_train;
    result.validation.rmse_by_output = rmse_valid;
    result.validation.mae_by_output = mae_valid;
    result.validation.mean_residual_by_output = bias_valid;
    size_t doubles = 0, indices = 0;
    if (vmar_identsys_workspace_required(1, 4, 2, 1, &doubles, &indices) !=
        VMAR_IDENTSYS_OK) return 1;
    double *workspace = malloc(doubles * sizeof *workspace);
    size_t *index_workspace = malloc(indices * sizeof *index_workspace);
    if (workspace == NULL || index_workspace == NULL) {
        free(workspace); free(index_workspace); return 2;
    }
    vmar_identsys_status status = vmar_identsys_fit(&problem, &options, initial,
        fitted, &result, workspace, doubles, index_workspace, indices);
    free(index_workspace);
    free(workspace);
    if (status != VMAR_IDENTSYS_OK || fabs(fitted[0] - 2.0) > 1e-8 ||
        rmse_valid[0] > 1e-8) {
        fprintf(stderr, "IdentSys consumer failed: %s\n",
                vmar_identsys_status_string(status));
        return 3;
    }
    printf("installed IdentSys consumer PASS; parameter=%.12g, validation_RMSE=%.3g\n",
           fitted[0], rmse_valid[0]);
    return 0;
}
