/*
 * Power Grid Blackout Simulation
 *
 * Reference sequential version
 *
 * PROTECTED FILE: do not modify. It defines the expected results.
 *
 * This program simulates cascading failures in a power grid
 * caused by local overdemand and demand redistribution between
 * neighboring power stations.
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

#include "student.h"
#include "model.h"
#include "driver.h"

/* Animation variables (optional, make animation) */
#ifdef ANIMATION
#define ANIMATION_FILE "blackout_animation.txt"
FILE *anim_file = NULL;
#endif

#ifdef DEBUG
/* 
 * Print fixed-point matrix (debug utility)
 */
void print_fixed_matrix( int rows, int columns, int *matrix, const char *title )
{
	printf( "\n%s\n", title );
	for ( int r = rows - 1; r >= 0; r-- )
	{
		for ( int c = 0; c < columns; c++ )
		{
			printf( "%8.2f ", PRECISION_TO_FLOAT( ACCESS_GRID( matrix, r, c ) ) );
		}
		printf( "\n" );
	}
	printf( "\n" );
}
#endif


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
int get_max_capacity( char scenario, int row, int col, int rows, int columns )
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
int daily_demand_factor( int minute )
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
 * Check whether a station must be shut down due to overload
 *
 * Parameters:
 *   Station_status	Grid with the operational state of stations
 *   Cooldown_remaining	Grid with remaining cooldown time
 *
 *   r, c		Station coordinates in the grid
 *
 *   columns		Grid width (used by ACCESS_GRID macro)
 *
 *   k_cooldown		Number of minutes a station stays offline
 *			after an overload shutdown
 *
 *   demand		Current power demand assigned to the station
 *   capacity		Maximum production capacity of the station
 */
void check_and_shutdown_station( station_status_t *Station_status, int *Cooldown_remaining, rng_t *rng_states, int r, int c, int columns, int k_cooldown, float demand, float capacity )
{
	if ( ACCESS_GRID( Station_status, r, c ) == ST_ON )
	{
		if ( demand > capacity )
		{
			int cooldown_steps = (int)rng_next_between( &ACCESS_GRID( rng_states, r, c ), 1, k_cooldown*2 );
			ACCESS_GRID( Station_status, r, c ) = ST_OFF;
			ACCESS_GRID( Cooldown_remaining, r, c ) = cooldown_steps;
		}
	}
}


/*
 * Histogram: Clean
 */
void histogram_clean( long *histogram ) {
	for (int i=0; i<HISTOGRAM_LEVELS; i++)
		histogram[i] = 0;
}

/*
 * Histogram: Put
 */
void histogram_put( long *histogram, int P_max_global, int value ) {
	if ( value == 0 )
	{
		histogram[0]++;
	}
	else if ( value > P_max_global )
	{
		histogram[ HISTOGRAM_LEVELS - 1 ]++;
	}
	else {
		int hclass = (int)( (long)value * ( HISTOGRAM_LEVELS-2 ) / P_max_global );
		histogram[ hclass + 1 ] ++;
	}
}

/*
 * Histogram: Sigma
 */
double histogram_sigma( long *histogram ) {
	int n = 0;
	double media = 0;
	double M2 = 0;

	for ( int i=0; i<HISTOGRAM_LEVELS; i++ )
	{
		double height = (double)histogram[i] * ( i + 1 );
		n++;
		double delta = height - media;
		media += delta / n;
		double delta2 = height - media;
		M2 += delta * delta2;
	}
	return sqrt( M2 / ( n - 1 ) );
}


/*
 * Reference simulation (same body as the starting point of the student files)
 */
static void blackout_reference( const blackout_params_t *params, blackout_result_t *result )
{
	/* Simulation parameters */
	int rows = params->rows;
	int columns = params->columns;
	char scenario = params->scenario;
	int simulation_start_minute = params->start_minute;
	int num_minutes = params->num_minutes;
	int simulation_step = params->step;
	int k_cooldown = params->k_cooldown;
	double spike_time_center_frac = params->spike_time_center_frac;
	double spike_time_width_frac = params->spike_time_width_frac;
	double spike_size_mean = params->spike_size_mean;
	double spike_size_sigma = params->spike_size_sigma;
	double spike_ratio = params->spike_ratio;
	uint64_t rng_seed = params->rng_seed;

	/* Maximum production capacity of each station */
	int *P_max = NULL;
	/* Current operational status of each station ( ST_ON / ST_OFF ) */
	station_status_t *Station_status = NULL;
	/* Cooldown timer for disconnected stations
	( steps remaining before reconnection ) */
	int *Cooldown_remaining = NULL;
	/* Power demand assigned to each station in current iteration */
	int *P_demand = NULL;
	/* Extra demand received from overloaded neighbors */
	int *P_extra_demand = NULL;
	/* Effective power produced by each station */
	int *P_out = NULL;
	/* Random number generator state for each station */
	rng_t *rng_states = NULL;
	/* Histogram */
	long *histogram = NULL;

	/* Total number of stations */
	size_t grid_size = (size_t) rows * (size_t) columns;

	/* 1. Memory allocation */
	P_max = (int *) malloc( sizeof( int ) * grid_size );
	Station_status = (station_status_t *) malloc( sizeof( station_status_t ) * grid_size );
	Cooldown_remaining = (int *) malloc( sizeof( int ) * grid_size );
	P_demand = (int *) malloc( sizeof( int ) * grid_size );
	P_extra_demand = (int *) malloc( sizeof( int ) * grid_size );
	P_out = (int *) malloc( sizeof( int ) * grid_size );
	rng_states = (rng_t *) malloc( sizeof( rng_t ) * grid_size );
	histogram = (long *) malloc( sizeof( long ) * HISTOGRAM_LEVELS );

	/* Check allocation success */
	if ( P_max == NULL ||
		Station_status == NULL ||
		Cooldown_remaining == NULL ||
		P_demand == NULL ||
		P_extra_demand == NULL ||
		P_out == NULL ||
		rng_states == NULL ||
		histogram == NULL )
	{
		fprintf( stderr, "-- Error allocating memory for grid size %d x %d\n", rows, columns );
		exit( EXIT_FAILURE );
	}

	/* 2. Structures initialization */
	int r, c, minute;
	
	/* 2.1. Initialize maximum production capacity */
	for ( r = 0; r < rows; r++ )
	{
		for ( c = 0; c < columns; c++ )
		{
			ACCESS_GRID( P_max, r, c ) = get_max_capacity( scenario, r, c, rows, columns );
		}
	}

	/* 2.2. Initialize station status and cooldown timers */
	rng_t global_rng = rng_new( rng_seed );
	for ( r = 0; r < rows; r++ )
	{
		for ( c = 0; c < columns; c++ )
		{
			ACCESS_GRID( Station_status, r, c ) = ST_ON;
			ACCESS_GRID( Cooldown_remaining, r, c ) = 0;
			ACCESS_GRID( rng_states, r, c ) = rng_new( (uint64_t) rng_next_between( &global_rng, RANDOM_SEEDS_MIN, RANDOM_SEEDS_MAX ) );
		}
	}

	/* 2.3. Initialize dynamic per-iteration structures */
	for ( r = 0; r < rows; r++ )
	{
		for ( c = 0; c < columns; c++ )
		{
			ACCESS_GRID( P_demand, r, c ) = 0;
			ACCESS_GRID( P_extra_demand, r, c ) = 0;
			ACCESS_GRID( P_out, r, c ) = 0;
		}
	}


#ifdef DEBUG
	print_fixed_matrix( rows, columns, P_max, "Maximum Production Capacity (MW):" );
#endif


#ifdef ANIMATION
	/* ------------------------------------------------------------ */
	/* Animation setup (optional)								   */
	/* ------------------------------------------------------------ */
	anim_file = fopen( ANIMATION_FILE, "w" );
	if ( anim_file == NULL )
	{
		fprintf( stderr, "Error opening animation file\n" );
		exit( EXIT_FAILURE );
	}
	fprintf( anim_file, "%d\n", simulation_start_minute );
	fprintf( anim_file, "%d %d\n", rows, columns );

	for ( int r = 0; r < rows; r++ )
	{
		for ( int c = 0; c < columns; c++ )
		{
			fprintf( anim_file, "%d ", ACCESS_GRID( P_max, r, c ) );
		}
		fprintf( anim_file, "\n" );
	}
	fflush( anim_file );

#endif


	int spike_size_mean_fixed = PRECISION_TO_FIXED( spike_size_mean );
	int spike_size_sigma_fixed = PRECISION_TO_FIXED( spike_size_sigma );
	int pmax;
	int status, cooldown, max_capacity;
	int base_demand, demand, demand_plus_extra, surplus, demand_to_share;
	short valid_neighbors;
	float distance_to_peak, distance_to_peak_weight;
	float spike_size_weight, spike_height;
	float zone_weight;

	/* Precompute spike center and temporal width in minutes */
	float spike_center_minutes = spike_time_center_frac * MINUTES_PER_DAY_FLOAT;
	float spike_time_sigma_minutes = spike_time_width_frac * MINUTES_PER_DAY_FLOAT;

	/* Global statistics */
	double total_histogram_sigma = 0;
	long long total_out = 0;
	long long total_unsatisfied = 0;
	int max_demand_this_minute = 0;
	int max_demand = 0;
	int minute_max_demand = 0;

	int max_demand_unsatisfied_this_minute = 0;
	int max_demand_unsatisfied = 0;
	int minute_max_demand_unsatisfied = 0;

	/* Compute maximum installed capacity in the grid */
	int P_max_global = 0;
	for ( r = 0; r < rows; r++ )
	{
		for ( c = 0; c < columns; c++ )
		{
			int val = ACCESS_GRID( P_max, r, c );
			if ( val > P_max_global )
			{
				P_max_global = val;
			}
		}
	}

	/* 3. Main simulation loop*/
	for ( minute = simulation_start_minute;
		minute < simulation_start_minute + num_minutes;
		minute += simulation_step )
	{
		/* 3.1 Compute demand */
		int daily_factor = daily_demand_factor( minute );

		// Minute within the day
		float t_day = (float) ( minute % MINUTES_PER_DAY );

		for ( r = 0; r < rows; r++ )
		{
			for ( c = 0; c < columns; c++ )
			{
				// Base demand = P_max * daily_factor
				pmax = ACCESS_GRID( P_max, r, c );
				base_demand = PRECISION_FIXED_MULT( pmax, daily_factor );

				distance_to_peak_weight = 0;
				spike_size_weight = 0;
				zone_weight = 0;
				spike_height = 0;

				// A spike occurs with probability spike_ratio
				float spike_probability = rng_next_between( &ACCESS_GRID( rng_states, r, c ), 0.0, 1.0 );
				if ( spike_probability < spike_ratio )
				{
					// The spike magnitude is computed as the product of three factors
					// First factor: temporal distance (in minutes) between the current time and the spike center
					distance_to_peak = fabsf( t_day - spike_center_minutes );

					// Adjust distance assuming a circular 24-hour day
					if ( distance_to_peak > MINUTES_PER_DAY_FLOAT / 2.0f )
					{
						distance_to_peak = MINUTES_PER_DAY_FLOAT - distance_to_peak;
					}

					// Convert the temporal distance into a Gaussian weight
					distance_to_peak_weight = math_expf( -( distance_to_peak * distance_to_peak ) / ( 2.0f * spike_time_sigma_minutes * spike_time_sigma_minutes ) );

					// Second factor: random spike magnitude drawn from a normal distribution
					spike_size_weight = (float) rng_next_normal( &ACCESS_GRID( rng_states, r, c ), PRECISION_TO_DOUBLE( spike_size_mean_fixed ), PRECISION_TO_DOUBLE( spike_size_sigma_fixed ) );
					// Negative values are clipped to zero since spikes cannot reduce demand
					if ( spike_size_weight < 0.0 )
					{
						spike_size_weight = 0.0;
					}

					// Third factor: geographic weight based on the station capacity
					zone_weight = (float) ACCESS_GRID( P_max, r, c ) / (float) P_max_global;

					// Final demand magnitude
					// Convert spike magnitude to the fixed-point representation used in simulation
					spike_height = PRECISION_TO_FIXED(distance_to_peak_weight * spike_size_weight * zone_weight);
				}

				demand = PRECISION_FIXED_MULT( base_demand, ( spike_height + PRECISION_TO_FIXED(1.0) ) );

				// Save demand for current station
				ACCESS_GRID( P_demand, r, c ) = demand;
				
			}
		}

		/* 3.2. Check reactivation */
		for ( r = 0; r < rows; r++ )
		{
			for ( c = 0; c < columns; c++ )
			{
				// Station is OFF: Check reactivation
				if ( ACCESS_GRID( Station_status, r, c ) == ST_OFF )
				{
					cooldown = ACCESS_GRID( Cooldown_remaining, r, c );
					if ( cooldown > 0 )
					{
						cooldown--;
						ACCESS_GRID( Cooldown_remaining, r, c ) = cooldown;
						// Try to reactivate when cooldown finishes
						
						if ( cooldown == 0 )
						{
							ACCESS_GRID( Station_status, r, c ) = ST_ON;
						}
					}
				}
			}
		}

		/* 3.3 Redistribute demand */
		/* 3.3.1 Reset redistributed demand */
		for ( r = 0; r < rows; r++ )
		{
			for ( c = 0; c < columns; c++ )
			{
				ACCESS_GRID( P_extra_demand, r, c ) = 0;
			}
		}

		/* 3.3.2 Compute surplus and redistribute to neighbors */
		for ( r = 0; r < rows; r++ )
		{
			for ( c = 0; c < columns; c++ )
			{
				status = ACCESS_GRID( Station_status, r, c );
				max_capacity = ACCESS_GRID( P_max, r, c );
				surplus = 0;

				if ( status == ST_ON )
				{
					demand = ACCESS_GRID( P_demand, r, c );
					if ( demand > max_capacity ) {
						surplus = demand - max_capacity;
						ACCESS_GRID( P_demand, r, c ) = max_capacity;
					}
				}
				else
				{
					surplus = ACCESS_GRID( P_demand, r, c ) / DIVERTION_CAPACITY;
				}

				if ( surplus > 0 )
				{
					valid_neighbors = 0;
					// Count only ON neighbors
					if ( r > 0 && ACCESS_GRID( Station_status, r - 1, c ) == ST_ON ) valid_neighbors++;
					if ( r < rows - 1 && ACCESS_GRID( Station_status, r + 1, c ) == ST_ON ) valid_neighbors++;
					if ( c > 0 && ACCESS_GRID( Station_status, r, c - 1 ) == ST_ON ) valid_neighbors++;
					if ( c < columns - 1 && ACCESS_GRID( Station_status, r, c + 1 ) == ST_ON ) valid_neighbors++;

					if ( valid_neighbors > 0 )
					{
						demand_to_share = surplus / valid_neighbors;
						// Up
						if ( r > 0 && ACCESS_GRID( Station_status, r - 1, c ) == ST_ON )
						{
							ACCESS_GRID( P_extra_demand, r - 1, c ) += demand_to_share;
						}
						// Down
						if ( r < rows - 1 && ACCESS_GRID( Station_status, r + 1, c ) == ST_ON )
						{
							ACCESS_GRID( P_extra_demand, r + 1, c ) += demand_to_share;
						}
						// Left
						if ( c > 0 && ACCESS_GRID( Station_status, r, c - 1 ) == ST_ON )
						{
							ACCESS_GRID( P_extra_demand, r, c - 1 ) += demand_to_share;
						}
						// Right
						if ( c < columns - 1 && ACCESS_GRID( Station_status, r, c + 1 ) == ST_ON )
						{
							ACCESS_GRID( P_extra_demand, r, c + 1 ) += demand_to_share;
						}
					}
				}
			}
		}

		/* 3.3 Detect overdemand */
		histogram_clean( histogram );
		for ( r = 0; r < rows; r++ )
		{
			for ( c = 0; c < columns; c++ )
			{
				demand_plus_extra = ACCESS_GRID( P_demand, r, c ) + ACCESS_GRID( P_extra_demand, r, c );
				ACCESS_GRID( P_demand, r, c ) = demand_plus_extra;
				max_capacity = ACCESS_GRID( P_max, r, c );

				check_and_shutdown_station( Station_status, Cooldown_remaining, rng_states, r, c, columns, k_cooldown, demand_plus_extra, max_capacity );

				// Final station state
				int unsatisfied = 0;
				status = ACCESS_GRID( Station_status, r, c );
				if ( status == ST_ON )
				{
					ACCESS_GRID( P_out, r, c ) = ACCESS_GRID( P_demand, r, c );
					histogram_put( histogram, P_max_global, ACCESS_GRID( P_out, r, c ) );
				}
				else
				{
					unsatisfied = ACCESS_GRID( P_demand, r, c );
					ACCESS_GRID( P_demand, r, c ) = 0;
					ACCESS_GRID( P_out, r, c ) = 0;
					histogram_put( histogram, P_max_global, 0 );
				}

				total_unsatisfied += unsatisfied;
				if (unsatisfied > max_demand_unsatisfied_this_minute )
				{
					max_demand_unsatisfied_this_minute = unsatisfied;
				}   
			}
		}

		/* 3.4 Update energy statistics */
		total_histogram_sigma += histogram_sigma( histogram );

		max_demand_this_minute = 0;
		for ( r = 0; r < rows; r++ )
		{
			for ( c = 0; c < columns; c++ )
			{
				total_out += ACCESS_GRID( P_out, r, c );

				if ( ACCESS_GRID( P_demand, r, c ) > max_demand_this_minute )
				{
					max_demand_this_minute = ACCESS_GRID( P_demand, r, c );
				}
			}
		}

		if ( max_demand_this_minute > max_demand )
		{
			max_demand = max_demand_this_minute;
			minute_max_demand = minute;
		}
		
		if ( max_demand_unsatisfied_this_minute > max_demand_unsatisfied )
		{
			max_demand_unsatisfied = max_demand_unsatisfied_this_minute;
			minute_max_demand_unsatisfied = minute;
		}
		max_demand_unsatisfied_this_minute = 0;



#ifdef ANIMATION
		// Write generated power
		for (int r = 0; r < rows; r++) {
			for (int c = 0; c < columns; c++) {
				fprintf(anim_file, "%lld ", (long long)ACCESS_GRID(P_out, r, c));
			}
			fprintf(anim_file, "\n");
		}
		// Write station status
		for (int r = 0; r < rows; r++) {
			for (int c = 0; c < columns; c++) {
				fprintf(anim_file, "%d ", ACCESS_GRID(Station_status, r, c));
			}
			fprintf(anim_file, "\n");
		}
		fflush(anim_file);
#endif
	}

	/* 4. Memory deallocation */
	free( P_max );
	free( Station_status );
	free( Cooldown_remaining );
	free( P_demand );
	free( P_extra_demand );
	free( P_out );
	free( rng_states );
	free( histogram );

	/* Store the results */
	result->minute_max_demand = minute_max_demand;
	result->max_demand = max_demand;
	result->minute_max_demand_unsatisfied = minute_max_demand_unsatisfied;
	result->max_demand_unsatisfied = max_demand_unsatisfied;
	result->total_out = total_out;
	result->total_unsatisfied = total_unsatisfied;
	result->total_histogram_sigma = total_histogram_sigma;
}


int main( int argc, char *argv[] )
{
	blackout_params_t params;
	blackout_result_t result;

	if ( blackout_parse_args( argc, argv, &params ) != 0 )
	{
		blackout_usage( argv[0] );
		return EXIT_FAILURE;
	}

	double ttotal = blackout_wtime( );
	blackout_reference( &params, &result );
	ttotal = blackout_wtime( ) - ttotal;

	blackout_print_output( ttotal, &result );

#ifdef ANIMATION
	fclose( anim_file );
#endif
	return EXIT_SUCCESS;
}
