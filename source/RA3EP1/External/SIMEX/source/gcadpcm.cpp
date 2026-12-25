#include <math.h>
#include <string.h>

#include "allocator.h"

#define GCADPCM_TINY 1.0e-10

int durbin( double *r, int order, double *k, double *a, double *pError )
{
	int i, j;
	double sum;
	int count = 0;
	double error = r[0];
	a[0] = 1.0;
	for ( i = 1; i <= order; ++i )
	{
		sum = 0.0;
		for ( j = 1; j < i; ++j )
		{
			sum += a[j] * r[i - j];
		}
		if ( error > 0.0 )
		{
			a[i] = -( r[i] + sum ) / error;
		}
		else
		{
			a[i] = 0.0;
		}
		k[i] = a[i];
		if ( fabs( k[i] ) > 1.0 )
		{
			++count;
		}
		for ( j = 1; j < i; ++j )
		{
			double product = a[i] * a[i - j];
			a[j] += product;
		}
		error *= 1.0 - a[i] * a[i];
	}
	*pError = error;
	return count;
}

void afromk( double *k, double *a, int order )
{
	a[0] = 1.0;
	for ( int i = 1; i <= order; ++i )
	{
		a[i] = k[i];
		for ( int j = 1; j < i; ++j )
		{
			a[j] += a[i] * a[i - j];
		}
	}
}

int kfroma( double *a, double *k, int order )
{
	int i, j;
	int count = 0;
	double denom;
	double *work = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	k[order] = a[order];
	for ( i = order - 1; i > 0; --i )
	{
		for ( j = 0; j <= i; ++j )
		{
			denom = 1.0 - k[i + 1] * k[i + 1];
			if ( denom == 0.0 )
			{
				Simex::Allocator::Free( work );
				return 1;
			}
			work[j] = ( a[j] - k[i + 1] * a[i + 1 - j] ) / denom;
		}
		for ( j = 0; j <= i; ++j )
		{
			a[j] = work[j];
		}
		k[i] = work[i];
		if ( fabs( k[i] ) > 1.0 )
		{
			++count;
		}
	}
	Simex::Allocator::Free( work );
	return count;
}

void rfroma( double *a, int order, double *r )
{
	int i, j;
	double divisor;
	double **aa = (double **)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double * ) );
	aa[order] = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	aa[order][0] = 1.0;
	for ( i = 1; i <= order; ++i )
	{
		aa[order][i] = -a[i];
	}
	for ( i = order; i >= 1; --i )
	{
		aa[i - 1] = (double *)Simex::Allocator::Alloc( i * sizeof( double ) );
		double square = aa[i][i] * aa[i][i];
		divisor = 1.0 - square;
		for ( j = 1; j <= i - 1; ++j )
		{
			aa[i - 1][j] = ( aa[i][j] + aa[i][i] * aa[i][i - j] ) / divisor;
		}
	}
	r[0] = 1.0;
	for ( i = 1; i <= order; ++i )
	{
		r[i] = 0.0;
		for ( j = 1; j <= i; ++j )
		{
			r[i] += aa[i][j] * r[i - j];
		}
	}
	Simex::Allocator::Free( aa[order] );
	for ( i = order; i >= 1; --i )
		Simex::Allocator::Free( aa[i - 1] );
	Simex::Allocator::Free( aa );
}

double model_dist( double *a, double *b, int order )
{
	int i, j;
	double *r = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	double *ra = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	rfroma( b, order, r );
	for ( i = 0; i <= order; ++i )
	{
		ra[i] = 0.0;
		for ( j = 0; j <= order - i; ++j )
		{
			ra[i] += a[j] * a[j + i];
		}
	}
	double dist = r[0] * ra[0];
	for ( i = 1; i <= order; ++i )
	{
		dist += 2.0 * r[i] * ra[i];
	}
	Simex::Allocator::Free( r );
	Simex::Allocator::Free( ra );
	return dist;
}

void acmat( short *pSrc, int order, int length, double **matrix )
{
	int i, j, sample;
	for ( i = 1; i <= order; ++i )
	{
		for ( j = 1; j <= order; ++j )
		{
			matrix[i][j] = 0.0;
			for ( sample = 0; sample < length; ++sample )
			{
				matrix[i][j] += pSrc[sample - i] * pSrc[sample - j];
			}
		}
	}
}

void acvect( short *pSrc, int order, int length, double *vector )
{
	int i, sample;
	for ( i = 0; i <= order; ++i )
	{
		vector[i] = 0.0;
		for ( sample = 0; sample < length; ++sample )
		{
			vector[i] -= pSrc[sample - i] * pSrc[sample];
		}
	}
}

int lud( double **matrix, int order, int *index, int *pSign )
{
	int i, j, k;
	double big, sum, dum, diagvalue, min, largest, magnitude;
	int imax = 0;
	double *vv = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	*pSign = 1;
	for ( i = 1; i <= order; ++i )
	{
		big = 0.0;
		for ( j = 1; j <= order; ++j )
		{
			magnitude = fabs( matrix[i][j] );
			if ( magnitude > big )
			{
				big = magnitude;
			}
		}
		if ( big == 0.0 )
		{
			Simex::Allocator::Free( vv );
			return 1;
		}
		vv[i] = 1.0 / big;
	}
	for ( j = 1; j <= order; ++j )
	{
		for ( i = 1; i < j; ++i )
		{
			sum = matrix[i][j];
			for ( k = 1; k < i; ++k )
			{
				sum -= matrix[i][k] * matrix[k][j];
			}
			matrix[i][j] = sum;
		}
		big = 0.0;
		for ( i = j; i <= order; ++i )
		{
			sum = matrix[i][j];
			for ( k = 1; k < j; ++k )
			{
				sum -= matrix[i][k] * matrix[k][j];
			}
			matrix[i][j] = sum;
			dum = vv[i] * fabs( sum );
			if ( dum >= big )
			{
				big = dum;
				imax = i;
			}
		}
		if ( j != imax )
		{
			for ( k = 1; k <= order; ++k )
			{
				dum = matrix[imax][k];
				matrix[imax][k] = matrix[j][k];
				matrix[j][k] = dum;
			}
			*pSign = -*pSign;
			vv[imax] = vv[j];
		}
		index[j] = imax;
		if ( matrix[j][j] == 0.0 )
		{
			Simex::Allocator::Free( vv );
			return 1;
		}
		if ( j != order )
		{
			dum = 1.0 / matrix[j][j];
			for ( i = j + 1; i <= order; ++i )
			{
				matrix[i][j] *= dum;
			}
		}
	}

	Simex::Allocator::Free( vv );
	largest = 0.0;
	min = 1.0 / GCADPCM_TINY;
	for ( j = 1; j <= order; ++j )
	{
		diagvalue = fabs( matrix[j][j] );
		if ( diagvalue < min )
		{
			min = diagvalue;
		}
		if ( diagvalue > largest )
		{
			largest = diagvalue;
		}
	}
	if ( min / largest < GCADPCM_TINY )
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

void lubksb( double **matrix, int order, int *index, double b[] )
{
	int i, j;
	int ip;
	double sum;
	int ii = 0;
	for ( i = 1; i <= order; ++i )
	{
		ip = index[i];
		sum = b[ip];
		b[ip] = b[i];
		if ( ii )
		{
			for ( j = ii; j <= i - 1; ++j )
			{
				sum -= matrix[i][j] * b[j];
			}
		}
		else if ( sum != 0.0 )
		{
			ii = i;
		}
		b[i] = sum;
	}
	for ( i = order; i >= 1; --i )
	{
		sum = b[i];
		for ( j = i + 1; j <= order; ++j )
		{
			sum -= matrix[i][j] * b[j];
		}
		b[i] = sum / matrix[i][i];
	}
}

void split( double **table, double *delta, int order, int count, double scale )
{
	for ( int i = 0; i < count; ++i )
	{
		for ( int j = 0; j <= order; ++j )
		{
			table[i + count][j] = table[i][j] + scale * delta[j];
		}
	}
}

void refine( double **table, int order, int count, double **data, int samples, int iterations, double threshold )
{
	int j;
	double *r;
	double dist;
	double **sums;
	int sampleIndex;
	double mindist;
	int row, repeat;
	double residual;
	int *uses;
	int closest;

	// SDK bug: The codebook work buffers are used without checking for allocation failure.
	sums = (double **)Simex::Allocator::Alloc( count * sizeof( double * ) );
	for ( row = 0; row < count; ++row )
		sums[row] = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	uses = (int *)Simex::Allocator::Alloc( count * sizeof( int ) );
	r = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	for ( repeat = 0; repeat < iterations; ++repeat )
	{
		for ( j = 0; j < count; ++j )
		{
			uses[j] = 0;
			for ( row = 0; row <= order; ++row )
			{
				sums[j][row] = 0.0;
			}
		}
		for ( sampleIndex = 0; sampleIndex < samples; ++sampleIndex )
		{
			closest = 0;
			mindist = 1.0e30;
			for ( row = 0; row < count; ++row )
			{
				dist = model_dist( table[row], data[sampleIndex], order );
				if ( dist < mindist )
				{
					mindist = dist;
					closest = row;
				}
			}
			++uses[closest];
			rfroma( data[sampleIndex], order, r );
			for ( row = 0; row <= order; ++row )
			{
				sums[closest][row] += r[row];
			}
		}
		for ( row = 0; row < count; ++row )
		{
			if ( uses[row] > 0 )
			{
				for ( j = 0; j <= order; ++j )
				{
					sums[row][j] /= uses[row];
				}
			}
		}
		for ( row = 0; row < count; ++row )
		{
			durbin( sums[row], order, r, table[row], &residual );
			for ( j = 1; j <= order; ++j )
			{
				if ( r[j] >= 1.0 )
				{
					r[j] = 1.0 - GCADPCM_TINY;
				}
				if ( r[j] <= -1.0 )
				{
					r[j] = GCADPCM_TINY - 1.0;
				}
			}
			afromk( r, table[row], order );
		}
	}
	Simex::Allocator::Free( uses );
	for ( row = 0; row < count; ++row )
		Simex::Allocator::Free( sums[row] );
	Simex::Allocator::Free( sums );
	Simex::Allocator::Free( r );
}

void GCADPCM_codebookgen( short *pSrc, int numSamples, short *pCodeBook )
{
	double **codebook, **a;
	double predErr;
	int depth, pos, block, j, order;
	short *frame;
	double *delta;
	int determinant;
	double coef;
	int samplesPerBlock;
	double *corrVec;
	double **data;
	int numVectors, remaining;
	int *rowMap;
	double threshold;
	double *coeffs;
	int refinePasses, frameCount, stage, size, count;
	int row;
	short *input;

	threshold = 10.0;
	order = 2;
	refinePasses = 2;
	samplesPerBlock = 14;
	frameCount = ( numSamples + samplesPerBlock - 1 ) / samplesPerBlock;
	for ( depth = 1; ( 1 << depth ) < 8; ++depth )
	{
	}

	// SDK bug: The work buffers are numVectors without checking for allocation failure.
	codebook = (double **)Simex::Allocator::Alloc( ( 1 << depth ) * sizeof( double * ) );
	for ( row = 0; row < ( 1 << depth ); ++row )
		codebook[row] = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	delta = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	input = (short *)Simex::Allocator::Alloc( 1024 * samplesPerBlock * sizeof(short) );
	frame = (short *)Simex::Allocator::Alloc( 2 * samplesPerBlock * sizeof(short) );
	for ( row = 0; row < 2 * samplesPerBlock; ++row )
		frame[row] = 0;
	corrVec = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	coeffs = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	a = (double **)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double * ) );
	for ( row = 0; row <= order; ++row )
		a[row] = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
	rowMap = (int *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( int ) );
	data = (double **)Simex::Allocator::Alloc( frameCount * sizeof( double * ) );

	block = 0;
	numVectors = 0;
	remaining = numSamples;
	while ( remaining > 0 )
	{
		if ( remaining > samplesPerBlock * 1024 )
		{
			size = samplesPerBlock * 1024;
			remaining -= samplesPerBlock * 1024;
		}
		else
		{
			size = remaining;
			for ( row = 0; row < samplesPerBlock; ++row )
			{
				if ( size + row >= samplesPerBlock * 1024 )
					break;
				input[size + row] = 0;
			}
			remaining = 0;
		}
		memcpy( input, pSrc, size * sizeof(short) );
		pSrc += size;
		pos = 0;
		while ( pos < size )
		{
			for ( row = 0; row < samplesPerBlock; ++row )
				frame[row] = frame[row + samplesPerBlock];
			for ( row = 0; row < samplesPerBlock; ++row )
				frame[samplesPerBlock + row] = input[pos++];
			acvect( frame + samplesPerBlock, order, samplesPerBlock, corrVec );
			if ( fabs( corrVec[0] ) > threshold )
			{
				acmat( frame + samplesPerBlock, order, samplesPerBlock, a );
				if ( !lud( a, order, rowMap, &determinant ) )
				{
					lubksb( a, order, rowMap, corrVec );
					corrVec[0] = 1.0;
					if ( !kfroma( corrVec, coeffs, order ) )
					{
						data[numVectors] = (double *)Simex::Allocator::Alloc( ( order + 1 ) * sizeof( double ) );
						data[numVectors][0] = 1.0;
						for ( row = 1; row <= order; ++row )
						{
							if ( coeffs[row] >= 1.0 )
							{
								coeffs[row] = 1.0 - GCADPCM_TINY;
							}
							if ( coeffs[row] <= -1.0 )
							{
								coeffs[row] = GCADPCM_TINY - 1.0;
							}
						}
						afromk( coeffs, data[numVectors], order );
						++numVectors;
					}
				}
			}
			++block;
		}
	}

	corrVec[0] = 1.0;
	for ( j = 1; j <= order; ++j )
	{
		corrVec[j] = 0.0;
	}
	for ( row = 0; row < numVectors; ++row )
	{
		rfroma( data[row], order, codebook[0] );
		for ( j = 1; j <= order; ++j )
		{
			corrVec[j] += codebook[0][j];
		}
	}
	// SDK bug: silent input can leave no predictors to average.
	for ( j = 1; j <= order; ++j )
	{
		corrVec[j] /= numVectors;
	}
	durbin( corrVec, order, coeffs, codebook[0], &predErr );
	for ( j = 1; j <= order; ++j )
	{
		if ( coeffs[j] >= 1.0 )
		{
			coeffs[j] = 1.0 - GCADPCM_TINY;
		}
		if ( coeffs[j] <= -1.0 )
		{
			coeffs[j] = GCADPCM_TINY - 1.0;
		}
	}
	afromk( coeffs, codebook[0], order );
	stage = 0;
	while ( stage < depth )
	{
		count = 1 << stage;
		for ( row = 0; row <= order; ++row )
		{
			delta[row] = 0.0;
		}
		delta[order - 1] = -1.0;
		split( codebook, delta, order, count, 0.01 );
		++stage;
		refine( codebook, order, 1 << stage, data, numVectors, refinePasses, 0.0 );
	}
	count = 1 << stage;
	for ( row = 0; row < count; ++row )
	{
		for ( j = 0; j < order; ++j )
		{
			coef = -codebook[row][j + 1] * 2048.0;
			if ( coef > 0.0 )
			{
				if ( coef > 32767.0 )
				{
					pCodeBook[row * 2 + j] = 32767;
				}
				else
				{
					pCodeBook[row * 2 + j] = (short)( coef + 0.5 );
				}
			}
			else
			{
				if ( coef < -32768.0 )
				{
					pCodeBook[row * 2 + j] = -32768;
				}
				else
				{
					pCodeBook[row * 2 + j] = (short)( coef - 0.5 );
				}
			}
		}
	}

	for ( row = 0; row < ( 1 << depth ); ++row )
		Simex::Allocator::Free( codebook[row] );
	for ( row = 0; row < numVectors; ++row )
		Simex::Allocator::Free( data[row] );
	for ( row = 0; row <= order; ++row )
		Simex::Allocator::Free( a[row] );
	Simex::Allocator::Free( codebook );
	Simex::Allocator::Free( data );
	Simex::Allocator::Free( a );
	Simex::Allocator::Free( input );
	Simex::Allocator::Free( frame );
	Simex::Allocator::Free( corrVec );
	Simex::Allocator::Free( coeffs );
	Simex::Allocator::Free( delta );
	Simex::Allocator::Free( rowMap );
}

int GCADPCM_encode( short *pSrc, unsigned char *pDst, short *pCodeBook )
{
	int encoded[8][14];
	unsigned short scaleByte;
	int i, j, scale;
	double min;
	int bestShift;
	double quantized;
	int best;
	int decodeBuffer[8][16];
	int maxclip;
	int maximum;
	double dist;
	int k;
	double d;
	int residualData[14];

	min = 1.0e30;
	best = 0;
	bestShift = 0;
	for ( i = 0; i < 8; ++i )
	{
		for ( k = 0; k < 2; ++k )
			decodeBuffer[i][k] = pSrc[k];
		for ( j = 0; j < 14; ++j )
		{
			decodeBuffer[i][j + 2] = 0;
			for ( k = 0; k < 2; ++k )
				decodeBuffer[i][j + 2] += pSrc[j + 2 - k - 1] * pCodeBook[i * 2 + k];
			decodeBuffer[i][j + 2] /= 2048;
			residualData[j] = pSrc[j + 2] - decodeBuffer[i][j + 2];
			if ( residualData[j] > 32767 )
				residualData[j] = 32767;
			if ( residualData[j] < -32768 )
				residualData[j] = -32768;
		}

		maximum = 0;
		for ( j = 0; j < 14; ++j )
		{
			if ( fabs( (float)residualData[j] ) > (float)fabs( (double)maximum ) )
				maximum = residualData[j];
		}
		for ( scale = 0; scale <= 12; ++scale )
		{
			if ( maximum <= 7 && maximum >= -8 )
				break;
			maximum /= 2;
		}
		scale -= 2;
		if ( scale < -1 )
			scale = -1;

		do
		{
			++scale;
			maxclip = 0;
			dist = 0.0;
			for ( j = 0; j < 14; ++j )
			{
				decodeBuffer[i][j + 2] = 0;
				for ( k = 0; k < 2; ++k )
					decodeBuffer[i][j + 2] += decodeBuffer[i][j + 2 - k - 1] * pCodeBook[i * 2 + k];
				residualData[j] = ( pSrc[j + 2] << 11 ) - decodeBuffer[i][j + 2];
				residualData[j] /= 2048;
				quantized = residualData[j] / (float)( 1 << scale );
				if ( residualData[j] > 0 )
					encoded[i][j] = (int)( quantized + 0.4999999 );
				else
					encoded[i][j] = (int)( quantized - 0.4999999 );
				if ( encoded[i][j] < -8 )
				{
					if ( maxclip < -8 - encoded[i][j] )
						maxclip = -8 - encoded[i][j];
					encoded[i][j] = -8;
				}
				if ( encoded[i][j] > 7 )
				{
					if ( maxclip < encoded[i][j] - 7 )
						maxclip = encoded[i][j] - 7;
					encoded[i][j] = 7;
				}

				decodeBuffer[i][j + 2] += ( encoded[i][j] * ( 1 << scale ) ) << 11;
				decodeBuffer[i][j + 2] += 1024;
				decodeBuffer[i][j + 2] >>= 11;
				if ( decodeBuffer[i][j + 2] > 32767 )
					decodeBuffer[i][j + 2] = 32767;
				if ( decodeBuffer[i][j + 2] < -32768 )
					decodeBuffer[i][j + 2] = -32768;
				d = pSrc[j + 2] - decodeBuffer[i][j + 2];
				dist += d * d;
			}
			k = maxclip + 8;
			while ( k > 256 )
			{
				k >>= 1;
				if ( ++scale >= 12 )
					scale = 11;
			}
		}
		while ( scale < 12 && maxclip > 1 );
		if ( dist < min )
		{
			best = i;
			min = dist;
			bestShift = scale;
		}
	}

	for ( i = 0; i < 14; ++i )
		pSrc[i + 2] = (short)decodeBuffer[best][i + 2];
	*pDst = (unsigned char)( ( best << 4 ) | ( bestShift & 15 ) );
	scaleByte = *pDst++;
	for ( i = 0; i < 14; i += 2 )
		*pDst++ = (unsigned char)( ( ( encoded[best][i] & 15 ) << 4 ) | ( encoded[best][i + 1] & 15 ) );
	return scaleByte;
}

void GCADPCM_decode( unsigned char *pSrc, short *pDst, short *pCodeBook, int loopStart, void *state )
{
	unsigned char ps;
	int yn_1, yn_2;
	short scale, pred;
	short samples[14];
	short j, k;
	int pos, result;
	short *stateData;
	unsigned char *info;

	pos = 0;
	yn_2 = pDst[0];
	yn_1 = pDst[1];
	pDst += 2;
	ps = *pSrc;
	scale = 1 << ( *pSrc & 15 );
	pred = *pSrc >> 4;
	++pSrc;

	for ( k = 0; k < 14; k += 2 )
	{
		samples[k] = *pSrc >> 4;
		samples[k + 1] = *pSrc++ & 15;
	}
	for ( k = 0; k < 14; ++k )
	{
		if ( samples[k] >= 8 )
			samples[k] -= 16;
	}
	for ( k = 0; k < 14; ++k )
	{
		result = ( samples[k] * scale ) << 11;
		for ( j = 0; j < 2; ++j )
			result += *( pDst - ( j + 1 ) ) * pCodeBook[2 * pred + j];
		result += 1024;
		result >>= 11;
		if ( result > 32767 )
			result = 32767;
		else if ( result < -32768 )
			result = -32768;

		if ( pos == loopStart )
		{
			stateData = (short *)state;
			info = (unsigned char *)state;
			info[4] = ps;
			stateData[0] = (short)yn_1;
			stateData[1] = (short)yn_2;
		}
		++pos;
		yn_2 = yn_1;
		yn_1 = (short)result;
		*pDst++ = (short)result;
	}
}

void GCADPCM_loopstategen( unsigned char *pSrc, short *pCodeBook, int numSamples, int loopStart, void *state )
{
	short pcm[16];
	int i, loopOffset, size, blocks, firstSample, src;

	for ( i = 0; i < 16; ++i )
		pcm[i] = 0;
	blocks = ( numSamples + 13 ) / 14;
	size = blocks * 8;
	src = 0;
	firstSample = 0;
	while ( src < size )
	{
		if ( loopStart >= firstSample && loopStart < firstSample + 14 )
		{
			loopOffset = loopStart % 14;
			GCADPCM_decode( pSrc + src, pcm, pCodeBook, loopOffset, state );
			break;
		}
		GCADPCM_decode( pSrc + src, pcm, pCodeBook, -1, state );
		for ( i = 0; i < 2; ++i )
			pcm[i] = pcm[i + 14];
		src += 8;
		firstSample += 14;
	}
}
