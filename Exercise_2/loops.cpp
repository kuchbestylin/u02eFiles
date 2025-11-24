/***************************************************************************
 *  Loop Parallelization
 *
 *  Examine the loops below and check, if they can be parallelized.
 *  If so, parallelize these loops. Then run the program with 4 threads.
 *  It checks whether the result is the same as in the sequential version.
 ***************************************************************************/

/* Do not change the following declarations! */

constexpr int N = 1000;
constexpr int M = 100;

double a[N], b[N], c[N];
double m[M][M];
int map[N];


/* Start here ... */

void loop1()
{
	#pragma omp parallel for
	for (int i=0; i<N; i++) {
		a[i] = b[i] + c[0];
		b[i] = a[i] - c[i];
	}
}

// No parallelization is possible.
// No reorganization can eliminate the dependence without changing the loop’s semantics
void loop2()
{
	for (int i=1; i<N; i++) {
		a[i] = a[i-1];
		b[i] = a[i] + c[i];
	}
}

// Iteration i depends on the result of iteration i+2 writing to a[i+2], 
// making parallel execution incorrect without synchronization.
// We can eliminate the Read After Write (RAW) dependency by introducing a temporary array.
void loop3()
{
	double tempArray[N];
	#pragma omp parallel
	{
		#pragma omp for
		for (int i=1; i<N-2; i++) 
		{
			tempArray[i] = b[i] + a[i+2];
			c[i] = b[i-1];
		}

		#pragma omp for
		for (int i=1; i<N-2; i++) 
		{
			a[i] = tempArray[i];
		}
	}
}

// No parallelization is possible because all iterations read a[N/2], and iteration i=N/2 writes to a[N/2], creating a loop-carried dependence.
// After storing a[N/2] in a temporary variable, we can safely parallelize the loop since a[i] is distinct for each i
void loop4()
{
	for (int i=0; i<N; i++) {
		a[i] = a[i] - 0.9 * a[N/2];
	}
}

// No parallelization is possible due Read After Write (RAW) dependency.
void loop5()
{
	for (int i=0; i<N/2; i++) {
		a[i+N/3] = (c[i] - a[i])/2;
	}
}

// The loop can be parallelized because the read and write ranges are disjoint, and each iteration operates independently.
void loop6()
{
	#pragma omp parallel for
	for (int i=0; i<N/3; i++) {
		a[i+N/3] = (c[i] - a[i])/2;
	}
}

// The loop cannot be parallelized safely without synchronization due to 
// potential write after write and read after write dependencies via map[i].
void loop7()
{
	for (int i=0; i<N; i++) {
		a[map[i]] = a[i] + b[i];
	}
}

void loop8()
{
	// This outer loop cannot be parallelized due to the dependence where iteration i+1 reads m[i][*] written by iteration i
	for (int i=1; i<M-1; i++) {
		// This inner loop over j is parallelizable because there are no dependencies across j iterations within the same i
		#pragma omp parallel for
		for (int j=1; j<M-1; j++) {
			m[i][j] = (m[i-1][j-1] + m[i-1][j+1] + m[i+1][j-1] + m[i+1][j+1]) / 4;
		}
	}
}

