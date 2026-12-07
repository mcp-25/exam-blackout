/*
 * Power Grid Blackout Simulation
 *
 * CUDA driver
 *
 * PROTECTED FILE: do not modify.
 *
 * Reads the arguments, initialises device 0 (so that context creation is not
 * timed), calls student_blackout(), times the call and prints the output.
 */

#include <stdio.h>
#include <stdlib.h>
#include <cuda_runtime.h>

#include "student.h"
#include "driver.h"

static void check_cuda( cudaError_t status, const char *what )
{
	if ( status != cudaSuccess )
	{
		fprintf( stderr, "-- CUDA error in %s: %s\n", what, cudaGetErrorString( status ) );
		exit( EXIT_FAILURE );
	}
}

int main( int argc, char *argv[] )
{
	blackout_params_t params;
	blackout_result_t result = { 0 };

	if ( blackout_parse_args( argc, argv, &params ) != 0 )
	{
		blackout_usage( argv[0] );
		return EXIT_FAILURE;
	}

	/* Device initialisation, outside the timed region */
	check_cuda( cudaSetDevice( 0 ), "cudaSetDevice" );
	check_cuda( cudaFree( 0 ), "device initialisation" );
	check_cuda( cudaDeviceSynchronize( ), "cudaDeviceSynchronize" );

	/* Timed region: only the student function */
	double ttotal = blackout_wtime( );

	student_blackout( &params, &result );

	/* Make sure that all the device work is finished */
	check_cuda( cudaDeviceSynchronize( ), "cudaDeviceSynchronize after student_blackout" );
	ttotal = blackout_wtime( ) - ttotal;

	blackout_print_output( ttotal, &result );
	return EXIT_SUCCESS;
}
