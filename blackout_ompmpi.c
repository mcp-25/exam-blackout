/*
 * Power Grid Blackout Simulation
 *
 * OpenMP+MPI driver
 *
 * PROTECTED FILE: do not modify.
 *
 * Initialises MPI (MPI_THREAD_FUNNELED), reads the arguments on every rank,
 * calls student_blackout() on EVERY rank, times the call (barrier before and
 * after) and prints the output from rank 0.
 */

#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

#include "student.h"
#include "driver.h"

int main( int argc, char *argv[] )
{
	int provided = 0;
	MPI_Init_thread( &argc, &argv, MPI_THREAD_FUNNELED, &provided );

	int rank;
	MPI_Comm_rank( MPI_COMM_WORLD, &rank );

	if ( provided < MPI_THREAD_FUNNELED )
	{
		if ( rank == 0 )
			fprintf( stderr, "-- Error: MPI_THREAD_FUNNELED is not supported by this MPI library\n" );
		MPI_Abort( MPI_COMM_WORLD, EXIT_FAILURE );
	}

	blackout_params_t params;
	blackout_result_t result = { 0 };

	if ( blackout_parse_args( argc, argv, &params ) != 0 )
	{
		if ( rank == 0 )
			blackout_usage( argv[0] );
		MPI_Abort( MPI_COMM_WORLD, EXIT_FAILURE );
	}

	/* Timed region: only the student function */
	MPI_Barrier( MPI_COMM_WORLD );
	double ttotal = MPI_Wtime( );

	student_blackout( &params, &result );

	MPI_Barrier( MPI_COMM_WORLD );
	ttotal = MPI_Wtime( ) - ttotal;

	if ( rank == 0 )
		blackout_print_output( ttotal, &result );

	MPI_Finalize( );
	return EXIT_SUCCESS;
}
