/*
 * Power Grid Blackout Simulation: code shared by all drivers
 * (command line, timing and output)
 *
 * PROTECTED FILE: do not modify.
 *
 * The output of every program (serial reference, OpenMP+MPI, CUDA) is:
 *
 *   BLACKOUT_TIME_SECONDS <seconds>
 *   BLACKOUT_RESULT minute_max_demand=<int> max_demand=<int>
 *       minute_max_demand_unsatisfied=<int> max_demand_unsatisfied=<int>
 *       total_out=<int> total_unsatisfied=<int> histogram_sigma=<double>
 *
 * (the RESULT line is a single line). Demand and power values are the raw
 * fixed-point integers (PRECISION units), so they can be compared exactly.
 */
#ifndef DRIVER_H
#define DRIVER_H

#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>

#include "student.h"

/*
 * Wall-clock time in seconds
 */
static inline double blackout_wtime( void )
{
	struct timeval tv;
	gettimeofday( &tv, NULL );
	return tv.tv_sec + 1.0e-6 * tv.tv_usec;
}

/*
 * Print program usage information
 */
static inline void blackout_usage( const char *prog_name )
{
	fprintf( stderr,
		"\nPower Grid Simulation (Blackout Model)\n"
		"---------------------------------------\n"
		"Usage:\n"
		"  %s <rows> <columns> <scenario>\n"
		"	 <start_minute>\n"
		"	 <num_minutes>\n"
		"	 <simulation_step>\n"
		"	 <k_cooldown>\n"
		"	 <spike_center_frac>\n"
		"	 <spike_time_width_frac>\n"
		"	 <spike_mean>\n"
		"	 <spike_sigma>\n"
		"	 <spike_ratio>\n"
		"	 <rng_seed>\n\n"

		"Grid parameters:\n"
		"  rows, columns		Grid dimensions (number of stations)\n"
		"  scenario		Spatial distribution of installed capacity:\n"
		"			C : Single city\n"
		"			R : Region with several cities\n\n"

		"Simulation parameters:\n"
		"  simulation_start_minute	Minute at which to start the simulation\n"
		"  num_minutes			Total simulation time in minutes\n"
		"  simulation_step		Number of minutes advanced on each\n"
		"				simulation step\n"
		"  k_cooldown			Mean simulation steps that a station remains offline\n"
		"				after shutting down due to overload\n\n"

		"Demand spike parameters:\n"
		"  spike_time_center_frac	Central time of the spike activity period\n"
		"				as fraction of the day\n"
		"				(0 = midnight, 0.5 = noon, 0.75 = evening peak)\n"
		"  spike_time_width_frac	Temporal width of the spike activity period\n"
		"				as fraction of the day\n"
		"  spike_size_mean		Mean magnitude of the demand spike\n"
		"				relative to base demand\n"
		"  spike_size_sigma		Standard deviation of spike magnitude\n"
		"  spike_ratio			Probability that a station generates\n"
		"				a spike at a given step, range [0.0,1.0]\n\n"

		"Randomness:\n"
		"  rng_seed			Random seed used to initialize all\n"
		"				station-level random generators\n\n"

		"Example:\n"
		"  %s 200 200 C 0 1440 5 3 0.75 0.1 1.0 0.2 0.3 12345\n\n",

		prog_name,
		prog_name
	);
}

/*
 * Read and validate the command line.
 * Returns 0 on success, -1 (after printing a message) on error.
 */
static inline int blackout_parse_args( int argc, char *argv[], blackout_params_t *p )
{
	if ( argc != 14 )
	{
		fprintf( stderr, "-- Error: Wrong number of arguments\n" );
		return -1;
	}

	p->rows = atoi( argv[1] );
	p->columns = atoi( argv[2] );
	p->scenario = argv[3][0];
	p->start_minute = atoi( argv[4] );
	p->num_minutes = atoi( argv[5] );
	p->step = atoi( argv[6] );
	p->k_cooldown = atoi( argv[7] );
	p->spike_time_center_frac = atof( argv[8] );
	p->spike_time_width_frac = atof( argv[9] );
	p->spike_size_mean = atof( argv[10] );
	p->spike_size_sigma = atof( argv[11] );
	p->spike_ratio = atof( argv[12] );
	p->rng_seed = (uint64_t) atol( argv[13] );

	if ( p->rows < 1 || p->columns < 1 )
	{
		fprintf( stderr, "-- Error: rows and columns must be positive\n" );
		return -1;
	}
	if ( p->scenario != 'C' && p->scenario != 'R' )
	{
		fprintf( stderr, "-- Error: Invalid scenario (C or R expected)\n" );
		return -1;
	}
	if ( p->start_minute < 0 )
	{
		fprintf( stderr, "-- Error: start_minute must not be negative\n" );
		return -1;
	}
	if ( p->num_minutes < 1 || p->step < 1 )
	{
		fprintf( stderr, "-- Error: num_minutes and simulation_step must be positive\n" );
		return -1;
	}
	if ( p->k_cooldown < 1 )
	{
		fprintf( stderr, "-- Error: k_cooldown must be positive\n" );
		return -1;
	}
	if ( p->spike_time_width_frac <= 0.0 )
	{
		fprintf( stderr, "-- Error: spike_time_width_frac must be positive\n" );
		return -1;
	}
	if ( p->spike_size_sigma < 0.0 )
	{
		fprintf( stderr, "-- Error: spike_size_sigma must not be negative\n" );
		return -1;
	}
	if ( p->spike_ratio < 0.0 || p->spike_ratio > 1.0 )
	{
		fprintf( stderr, "-- Error: spike_ratio must be in [0.0,1.0]\n" );
		return -1;
	}
	return 0;
}

/*
 * Print the elapsed time and the simulation results (see top of file)
 */
static inline void blackout_print_output( double seconds, const blackout_result_t *r )
{
	printf( "BLACKOUT_TIME_SECONDS %.6f\n", seconds );
	printf( "BLACKOUT_RESULT minute_max_demand=%d max_demand=%d "
		"minute_max_demand_unsatisfied=%d max_demand_unsatisfied=%d "
		"total_out=%lld total_unsatisfied=%lld histogram_sigma=%.17g\n",
		r->minute_max_demand,
		r->max_demand,
		r->minute_max_demand_unsatisfied,
		r->max_demand_unsatisfied,
		r->total_out,
		r->total_unsatisfied,
		r->total_histogram_sigma );
	fflush( stdout );
}

#endif
