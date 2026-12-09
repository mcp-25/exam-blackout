/*
 * Power Grid Blackout Simulation: model constants and macros
 *
 * PROTECTED FILE: do not modify.
 *
 * Computacion Paralela
 * Grado en Ingenieria Informatica
 * Universidad de Valladolid
 * Academic year 2025/2026
 *
 * ( c ) 2026 Diego García Álvarez, Arturo Gonzalez-Escribano
 *
 * This work is licensed under a Creative Commons
 * Attribution-ShareAlike 4.0 International License.
 * https://creativecommons.org/licenses/by-sa/4.0/
 */
#ifndef MODEL_H
#define MODEL_H

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <math.h>
#include <limits.h>
#include <stdint.h>

/* Random number generator */
#include "rng.h"

/* Custom implementation of expf mathematical function */
#include "expf.h"

/*
 * Constants and macros
 */

/* Demand extreme levels */
#define NIGHT_LEVEL 0.20f
#define DAY_LEVEL   0.95f

/* Divertion capacity when a station is OFF */
#define	DIVERTION_CAPACITY	8

/* Minutes per day */
#define MINUTES_PER_DAY 1440
#define MINUTES_PER_DAY_FLOAT ( (float) MINUTES_PER_DAY )

/* Station neighbors */
#define NUM_NEIGHBORS 4

/* Histogram levels */
#define HISTOGRAM_LEVELS 100

/* Random seeds */
#define	RANDOM_SEEDS_MIN	100000
#define	RANDOM_SEEDS_MAX	100000000

/* Fixed-point conversions */
#define PRECISION 1000000
#define PRECISION_TO_FIXED( a )   ( (int)( ( a ) * PRECISION ) )
#define PRECISION_TO_FLOAT( a )   ( (float)( a ) / PRECISION )
#define PRECISION_TO_DOUBLE( a )  ( (double)( a ) / PRECISION )
#define PRECISION_FIXED_MULT( a, b ) \
	( (int)( ( (long long)( a ) * (long long)( b ) ) / PRECISION ) )
#define PRECISION_FIXED_DIV( a, b ) \
        ( (int)( ( (long long)( a ) * PRECISION ) / (long long)( b ) ) )


/* Access macro for flattened grids */
#define ACCESS_GRID( arr, r, c ) ( arr[ ( r ) * columns + ( c ) ] )

/* Enumerated types */
typedef enum {
	ST_OFF = 0,	/* Station disconnected due to overload */
	ST_ON		/* Station operational */
} station_status_t;


/*
 * Model functions (usable from host and device code)
 */

/*
 * Compute the maximum production capacity of a station
 *
 * Parameters:
 *   scenario	Spatial distribution of generation capacity
 *		'C' : Single large city (one capacity peak)
 *		'R' : Region with multiple cities (several peaks)
 *
 *   row, col	Grid coordinates of the station
 *
 *   rows,
 *   columns	Grid dimensions. The grid is mapped to a
 *		continuous spatial domain in order to generate
 *		smooth spatial variations of capacity.
 *
 * Returns:
 *   Maximum station capacity expressed in fixed-point units
 */
HD static inline int get_max_capacity( char scenario, int row, int col, int rows, int columns )
{
	int rrow = PRECISION_TO_FIXED( (float)row / rows );
	int rcol = PRECISION_TO_FIXED( (float)col / columns );

	/* Continuous spatial domain */
	int x_min = PRECISION_TO_FIXED( -5.0f );
	int x_max = PRECISION_TO_FIXED(  5.0f );
	int y_min = PRECISION_TO_FIXED( -5.0f );
	int y_max = PRECISION_TO_FIXED( 5.0f );

	/* Map grid indices to continuous coordinates */
	int x = x_min + PRECISION_FIXED_MULT( ( x_max - x_min ) , rcol );
	int y = y_min + PRECISION_FIXED_MULT( ( y_max - y_min ) , rrow );

	float capacity_field = 0.0f;

	/*
	 * ============================================================
	 * Scenario C: Single city
	 * ============================================================
	 */

	if ( scenario == 'C' )
	{
		int xc = PRECISION_TO_FIXED( 1.0f );
		int yc = PRECISION_TO_FIXED( -0.5f );
		int sigma = PRECISION_TO_FIXED( 2.0f );
		int sigma2 = PRECISION_FIXED_MULT( sigma, sigma );

		int dx = x - xc;
		int dy = y - yc;
		int dx2 = PRECISION_FIXED_MULT( dx, dx );
		int dy2 = PRECISION_FIXED_MULT( dy, dy );

		int factor = PRECISION_FIXED_DIV(
					-( dx2 + dy2 ),
					2 * sigma2 );
		capacity_field = math_expf( PRECISION_TO_FLOAT( factor ) );
	}

	/*
	 * ============================================================
	 * Scenario R: Region with several cities
	 * ============================================================
	 */

	else if ( scenario == 'R' )
	{
		const int num_cities = 6;

		int city_x[6] = { 
			PRECISION_TO_FIXED( -3.5f ),
			PRECISION_TO_FIXED( -2.0f ), 
			PRECISION_TO_FIXED( 1.5f ),
			PRECISION_TO_FIXED( 3.0f ),
			PRECISION_TO_FIXED( -1.0f ),
			PRECISION_TO_FIXED( 2.5f )
		       	};
		int city_y[6] = { 
			PRECISION_TO_FIXED( -2.5f ),  
			PRECISION_TO_FIXED( 3.0f ), 
			PRECISION_TO_FIXED( -1.5f ), 
			PRECISION_TO_FIXED( 2.5f ),
			PRECISION_TO_FIXED( 0.5f ),
			PRECISION_TO_FIXED( -3.0f )
		       	};

		int sigma = PRECISION_TO_FIXED( 1.0f );
		int sigma2 = PRECISION_FIXED_MULT( sigma, sigma );

		for ( int i = 0; i < num_cities; i++ )
		{
			int dx = x - city_x[i];
			int dy = y - city_y[i];
			int dx2 = PRECISION_FIXED_MULT( dx, dx );
			int dy2 = PRECISION_FIXED_MULT( dy, dy );

			int factor = PRECISION_FIXED_DIV(
						-( dx2 + dy2 ),
						2 * sigma2 );
			capacity_field += math_expf( PRECISION_TO_FLOAT( factor ) );
		}
	}

	/*
	 * Convert to physical units (MW)
	 */
	int capacity_mw = PRECISION_TO_FIXED( 40.0f ) + 
		PRECISION_FIXED_MULT( PRECISION_TO_FIXED( 80.0f ) , 
				PRECISION_TO_FIXED( capacity_field ) );

	/* Safety lower bound */
	if ( capacity_mw < PRECISION_TO_FIXED( 10.0f ) )
	{
		capacity_mw = PRECISION_TO_FIXED( 10.0f );
	}
	return capacity_mw;
}


/*
 * Compute the daily demand factor
 *
 * Parameters:
 *   minute	Simulation time in minutes
 *
 * Returns:
 *   Fixed-point demand multiplier in the range
 *   [ NIGHT_LEVEL , DAY_LEVEL ]
 *
 * Description:
 *   Models the typical daily electricity demand cycle using
 *   two sigmoidal transitions:
 *
 *   - morning demand rise (~06:00)
 *   - evening demand drop (~19:30)
 *
 *   producing a smooth daily load curve.
 */
HD static inline int daily_demand_factor( int minute )
{
	/* Demand levels */
	const float low_level  = NIGHT_LEVEL;
	const float high_level = DAY_LEVEL;

	/* Transition centers */
	const float morning_center = 6.0f * 60.0f;
	const float evening_center = 19.5f * 60.0f;

	/* Controls steepness of transitions */
	const float sharpness = 0.025f;

	/* Reduce simulation time to daily cycle */
	float t = (float) ( minute % MINUTES_PER_DAY );

	/* Sigmoid rise */
	float rise = 1.0f / ( 1.0f + math_expf( -sharpness * ( t - morning_center ) ) );

	/* Sigmoid fall */
	float fall = 1.0f / ( 1.0f + math_expf( -sharpness * ( t - evening_center ) ) );

	/* Combined demand level */
	float factor = low_level + ( high_level - low_level ) * rise * ( 1.0f - fall );

	return PRECISION_TO_FIXED( factor );
}


/*
 * Histogram bin of a station output
 *
 * Parameters:
 *   P_max_global	Maximum capacity of the grid
 *   value		Station output (fixed-point). 0 means a disconnected station
 *
 * Returns:
 *   Bin in the range [ 0, HISTOGRAM_LEVELS - 1 ]: bin 0 for no output,
 *   the last bin for outputs above P_max_global, and bins 1 .. HISTOGRAM_LEVELS - 2
 *   for the rest, proportionally to the output.
 */
HD static inline int histogram_bin( int P_max_global, int value )
{
	if ( value == 0 )
	{
		return 0;
	}
	if ( value > P_max_global )
	{
		return HISTOGRAM_LEVELS - 1;
	}
	return (int)( (long long) value * ( HISTOGRAM_LEVELS - 2 ) / P_max_global ) + 1;
}


/*
 * Overload test of a connected station
 *
 * The station is overloaded when its demand exceeds its capacity. The
 * comparison is done in single-precision floating point, as in the original
 * model (large fixed-point values are rounded), so it must not be replaced by
 * an integer comparison.
 */
HD static inline int station_overloaded( int demand, int capacity )
{
	return (float) demand > (float) capacity;
}

#endif
