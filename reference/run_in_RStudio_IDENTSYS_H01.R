# Independent IDENTSYS-H01 numerical oracle. Uses base R only; it does not load
# the C library, vMAR.Opt, or vMAR.NumAlg.
cat("IDENTSYS-H01 independent R oracle\n")

train_state <- matrix(c(1, 0, 0, 1, 1, 1, 2, -1, -1, 2, 3, 1),
                      ncol = 2, byrow = TRUE)
train_input <- c(0, 1, -1, 2, 1, -2)
valid_state <- matrix(c(2, 0, -1, 1, 1, -2), ncol = 2, byrow = TRUE)
valid_input <- c(-1, 2, 0.5)
truth <- c(a = 2, b = -0.5)

train_design <- matrix(0, nrow = 2 * nrow(train_state), ncol = 2)
train_y <- numeric(nrow(train_design))
valid_design <- matrix(0, nrow = 2 * nrow(valid_state), ncol = 2)
valid_y <- numeric(nrow(valid_design))
for (i in seq_len(nrow(train_state))) {
  row <- 2L * i - 1L
  train_design[row, ] <- c(train_state[i, 1], train_input[i])
  train_design[row + 1L, ] <- c(train_state[i, 2], -train_input[i])
  train_y[row] <- sum(train_design[row, ] * truth)
  train_y[row + 1L] <- sum(train_design[row + 1L, ] * truth)
}
for (i in seq_len(nrow(valid_state))) {
  row <- 2L * i - 1L
  valid_design[row, ] <- c(valid_state[i, 1], valid_input[i])
  valid_design[row + 1L, ] <- c(valid_state[i, 2], -valid_input[i])
  valid_y[row] <- sum(valid_design[row, ] * truth) + 0.2
  valid_y[row + 1L] <- sum(valid_design[row + 1L, ] * truth)
}

fit <- lm.fit(x = train_design, y = train_y)
stopifnot(fit$rank == 2L, max(abs(fit$coefficients - truth)) < 1e-12)
train_residual <- drop(train_design %*% fit$coefficients - train_y)
valid_residual <- drop(valid_design %*% fit$coefficients - valid_y)
valid_rmse_by_output <- c(
  sqrt(mean(valid_residual[seq(1, length(valid_residual), by = 2)]^2)),
  sqrt(mean(valid_residual[seq(2, length(valid_residual), by = 2)]^2))
)
valid_bias_by_output <- c(
  mean(valid_residual[seq(1, length(valid_residual), by = 2)]),
  mean(valid_residual[seq(2, length(valid_residual), by = 2)])
)
valid_normalized_rmse <- sqrt(mean(valid_residual^2))

stopifnot(max(abs(train_residual)) < 1e-12)
stopifnot(max(abs(valid_rmse_by_output - c(0.2, 0))) < 1e-12)
stopifnot(max(abs(valid_bias_by_output - c(-0.2, 0))) < 1e-12)
stopifnot(abs(valid_normalized_rmse - sqrt(0.02)) < 1e-12)

cat(sprintf("parameters=[%.12g, %.12g], training_RMSE=%.3g\n",
            fit$coefficients[1], fit$coefficients[2],
            sqrt(mean(train_residual^2))))
cat(sprintf("validation_RMSE_by_output=[%.12g, %.12g], normalized_RMSE=%.12g\n",
            valid_rmse_by_output[1], valid_rmse_by_output[2],
            valid_normalized_rmse))
cat("IDENTSYS-H01 independent R oracle PASS\n")
