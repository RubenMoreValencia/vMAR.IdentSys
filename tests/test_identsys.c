#include "vmar_identsys/identsys.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(expr) do { ++checks; if (!(expr)) { \
    fprintf(stderr, "FAIL at line %d: %s\n", __LINE__, #expr); return 1; \
} } while (0)

static size_t checks;

static int linear_model(size_t np, const double *p,
                        const vmar_identsys_dataset *data, void *context,
                        double *predicted, double *sensitivity) {
    int fail = *(int *)context;
    if (fail) return 1;
    if (np != 2 || data->state_dimension != 2 || data->input_dimension != 1 ||
        data->output_dimension != 2) return 1;
    for (size_t i = 0; i < data->sample_count; ++i) {
        double x0 = data->state[2*i];
        double x1 = data->state[2*i+1];
        double u = data->input[i];
        predicted[2*i] = p[0]*x0 + p[1]*u;
        predicted[2*i+1] = p[0]*x1 - p[1]*u;
        if (sensitivity != NULL) {
            sensitivity[(2*i)*np] = x0;
            sensitivity[(2*i)*np+1] = u;
            sensitivity[(2*i+1)*np] = x1;
            sensitivity[(2*i+1)*np+1] = -u;
        }
    }
    return 0;
}

static int near(double a, double b, double tol) {
    return isfinite(a) && fabs(a-b) <= tol * fmax(1.0, fabs(b));
}

int main(void) {
    const double train_state[] = {1,0, 0,1, 1,1, 2,-1, -1,2, 3,1};
    const double train_input[] = {0,1,-1,2,1,-2};
    double train_observed[12];
    const double valid_state[] = {2,0, -1,1, 1,-2};
    const double valid_input[] = {-1,2,0.5};
    double valid_observed[6];
    const double train_time[] = {0,1,2,3,4,5};
    const double valid_time[] = {6,7,8};
    const double truth[] = {2.0,-0.5};
    double center[] = {0.0,0.0}, scale[] = {2.0,1.0};
    double output_scale[] = {1.0,1.0};
    double lower[] = {-10.0,-10.0}, upper[] = {10.0,10.0};
    double initial[] = {0.1,2.0}, fitted[] = {-99.0,-99.0};
    double tr_rmse[2] = {-1,-1}, tr_mae[2] = {-1,-1}, tr_bias[2] = {-1,-1};
    double va_rmse[2] = {-1,-1}, va_mae[2] = {-1,-1}, va_bias[2] = {-1,-1};
    vmar_identsys_dataset train = {6,2,1,2,train_time,train_state,train_input,train_observed};
    vmar_identsys_dataset valid = {3,2,1,2,valid_time,valid_state,valid_input,valid_observed};
    int fail = 0;
    vmar_identsys_problem problem = {2,&train,&valid,linear_model,&fail,
        center,scale,output_scale,lower,upper};
    vmar_identsys_options options = {1000,40,1e-10,1e-4,0.5,1e-12,1e-12,1e-10};
    vmar_identsys_result result = {0,0,0,0,-9,-9,-9,
        {0,0,tr_rmse,tr_mae,tr_bias},{0,0,va_rmse,va_mae,va_bias}};
    size_t wd = 0, wi = 0;
    for (size_t i = 0; i < 6; ++i) {
        train_observed[2*i] = truth[0]*train_state[2*i] + truth[1]*train_input[i];
        train_observed[2*i+1] = truth[0]*train_state[2*i+1] - truth[1]*train_input[i];
    }
    for (size_t i = 0; i < 3; ++i) {
        valid_observed[2*i] = truth[0]*valid_state[2*i] + truth[1]*valid_input[i] + 0.2;
        valid_observed[2*i+1] = truth[0]*valid_state[2*i+1] - truth[1]*valid_input[i];
    }

    CHECK(vmar_identsys_workspace_required(2,6,3,2,&wd,&wi)==VMAR_IDENTSYS_OK);
    CHECK(wd > 0 && wi > 0);
    double *workspace = malloc(wd*sizeof *workspace);
    size_t *index_workspace = malloc(wi*sizeof *index_workspace);
    CHECK(workspace != NULL && index_workspace != NULL);
    CHECK(vmar_identsys_workspace_required(0,6,3,2,&wd,&wi)==VMAR_IDENTSYS_ERR_DIMENSION);
    vmar_identsys_status fit_status = vmar_identsys_fit(&problem,&options,initial,
        fitted,&result,workspace,wd,index_workspace,wi);
    if (fit_status != VMAR_IDENTSYS_OK)
        fprintf(stderr, "fit returned %d (%s)\n", (int)fit_status,
                vmar_identsys_status_string(fit_status));
    CHECK(fit_status==VMAR_IDENTSYS_OK);
    CHECK(near(fitted[0],truth[0],1e-8) && near(fitted[1],truth[1],1e-8));
    CHECK(result.sensitivity_rank==2);
    CHECK(result.termination==VMAR_IDENTSYS_TERM_GRADIENT ||
          result.termination==VMAR_IDENTSYS_TERM_LINE_SEARCH_STALLED);
    CHECK(result.objective<1e-16 && result.training.normalized_rmse<1e-8);
    CHECK(result.validation.normalized_rmse>0.14 && result.validation.normalized_rmse<0.15);
    CHECK(near(va_rmse[0],0.2,1e-8) && near(va_bias[0],-0.2,1e-8));
    CHECK(va_rmse[1]<1e-8 && tr_rmse[0]<1e-8 && tr_mae[1]<1e-8);

    double saved_fit[] = {fitted[0],fitted[1]};
    double saved_obj = result.objective;
    fail = 1;
    CHECK(vmar_identsys_fit(&problem,&options,initial,fitted,&result,
        workspace,wd,index_workspace,wi)==VMAR_IDENTSYS_ERR_MODEL);
    CHECK(fitted[0]==saved_fit[0] && fitted[1]==saved_fit[1] && result.objective==saved_obj);
    fail = 0;
    CHECK(vmar_identsys_fit(&problem,&options,initial,fitted,&result,
        workspace,wd-1,index_workspace,wi)==VMAR_IDENTSYS_ERR_WORKSPACE);
    CHECK(fitted[0]==saved_fit[0] && fitted[1]==saved_fit[1]);
    CHECK(vmar_identsys_fit(&problem,&options,initial,initial,&result,
        workspace,wd,index_workspace,wi)==VMAR_IDENTSYS_ERR_ALIAS);
    double bad_lower[] = {2.0, -10.0};
    problem.lower_bounds = bad_lower;
    CHECK(vmar_identsys_fit(&problem,&options,initial,fitted,&result,
        workspace,wd,index_workspace,wi)==VMAR_IDENTSYS_ERR_ARGUMENT);
    problem.lower_bounds = lower;
    double bad_scale[] = {1.0, 0.0};
    problem.parameter_scale = bad_scale;
    CHECK(vmar_identsys_fit(&problem,&options,initial,fitted,&result,
        workspace,wd,index_workspace,wi)==VMAR_IDENTSYS_ERR_ARGUMENT);
    problem.parameter_scale = scale;

    free(index_workspace);
    free(workspace);
    printf("IDENTSYS-H01 contract PASS: %zu checks\n", checks);
    return 0;
}
