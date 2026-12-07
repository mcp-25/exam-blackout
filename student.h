/*
 * Power Grid Blackout Simulation: student interface
 *
 * PROTECTED FILE: do not modify.
 *
 * Both exercises (OpenMP+MPI in student_ompmpi.c, CUDA in student_cuda.cu)
 * implement the single function declared here.
 */
#ifndef STUDENT_H
#define STUDENT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Simulation parameters, as read from the command line by the driver.
 * They are identical on every MPI rank.
 */
typedef struct {
	int rows;			/* Grid rows */
	int columns;			/* Grid columns */
	char scenario;			/* 'C': single city, 'R': region with several cities */
	int start_minute;		/* Minute at which the simulation starts */
	int num_minutes;		/* Total simulated minutes */
	int step;			/* Minutes advanced on each simulation step */
	int k_cooldown;			/* Mean simulation steps a station stays offline */
	double spike_time_center_frac;	/* Spike activity centre, fraction of the day */
	double spike_time_width_frac;	/* Spike activity width, fraction of the day */
	double spike_size_mean;		/* Mean relative spike size */
	double spike_size_sigma;	/* Standard deviation of the relative spike size */
	double spike_ratio;		/* Probability of a spike per station and step */
	uint64_t rng_seed;		/* Seed of all station-level random generators */
} blackout_params_t;

/*
 * Simulation results. Demand and power values are fixed-point integers
 * (PRECISION units, see model.h). All fields are compared by the tests.
 */
typedef struct {
	int minute_max_demand;			/* Minute of the highest station demand */
	int max_demand;				/* Highest station demand */
	int minute_max_demand_unsatisfied;	/* Minute of the largest unsatisfied demand */
	int max_demand_unsatisfied;		/* Largest unsatisfied demand */
	long long total_out;			/* Total power supplied, all stations and steps */
	long long total_unsatisfied;		/* Total unsatisfied demand */
	double total_histogram_sigma;		/* Accumulated sigma of the output histogram */
} blackout_result_t;

/*
 * Run the whole simulation and fill 'result'.
 *
 * OpenMP+MPI version: the driver has already called MPI_Init_thread with
 * MPI_THREAD_FUNNELED, and EVERY rank calls this function (collectively, with
 * the same parameters). Only the 'result' of rank 0 is used.
 *
 * CUDA version: called once, on a process whose device 0 is already
 * initialised. All device work must be finished when the function returns.
 *
 * Everything (memory allocation, initialisation, time loop, communication,
 * deallocation) happens inside this call, and the whole call is timed.
 */
void student_blackout( const blackout_params_t *params, blackout_result_t *result );

#ifdef __cplusplus
}
#endif

#endif
