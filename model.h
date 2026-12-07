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

#endif
