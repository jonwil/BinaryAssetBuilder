#include "rw/audio/core/encoders/encgcadpcm.h"
#include "rw/audio/core/ftoi.h"
#include <math.h>
#include <endian.h>

namespace rw
{
namespace audio
{
namespace core
{

double GcadpcmEnc::GCADPCM_TINY = 1.0e-10;

EncoderDesc GcadpcmEnc::sEncoderDesc = { GUID, CreateInstance, 0, 0, 0, 0, 1 };

EncoderDesc *GcadpcmEnc::GetEncoderDesc()
{
	return &sEncoderDesc;
}

void GcadpcmEnc::Release()
{
	System *pSystem = GetSystem();
	if ( mpStoredSrcArray )
	{
		int numChannels = GetChannels();
		for ( int i = 0; i < numChannels; ++i )
		{
			if ( mpStoredSrcArray[i] )
			{
				pSystem->Free( mpStoredSrcArray[i] );
			}
		}
		pSystem->Free( mpStoredSrcArray );
	}
	Encoder::Release();
}

int GcadpcmEnc::GetDataRateOverhead()
{
	return GetChannels() * sizeof( GcadpcmChanInfo ) * 2 + 48;
}

void GcadpcmEnc::DeInterleaveToShort( float *pSrc, int numSamples )
{
	int numChannels = GetChannels();
	float *pInput = pSrc;
	if ( numChannels == 1 )
	{
		short *pChannel0 = mpStoredSrcArray[0] + mStoredSamples;
		for ( int i = 0; i < numSamples; ++i )
		{
			pChannel0[i] = ( short )FToI::Fast( pInput[0] * 32768.0f );
			pInput += numChannels;
		}
	}
	else if ( numChannels == 2 )
	{
		short *pChannel0 = mpStoredSrcArray[0] + mStoredSamples;
		short *pChannel1 = mpStoredSrcArray[1] + mStoredSamples;
		for ( int i = 0; i < numSamples; ++i )
		{
			pChannel0[i] = ( short )FToI::Fast( pInput[0] * 32768.0f );
			pChannel1[i] = ( short )FToI::Fast( pInput[1] * 32768.0f );
			pInput += numChannels;
		}
	}
	else if ( numChannels == 3 )
	{
		short *pChannel0 = mpStoredSrcArray[0] + mStoredSamples;
		short *pChannel1 = mpStoredSrcArray[1] + mStoredSamples;
		short *pChannel2 = mpStoredSrcArray[2] + mStoredSamples;
		for ( int i = 0; i < numSamples; ++i )
		{
			pChannel0[i] = ( short )FToI::Fast( pInput[0] * 32768.0f );
			pChannel1[i] = ( short )FToI::Fast( pInput[1] * 32768.0f );
			pChannel2[i] = ( short )FToI::Fast( pInput[2] * 32768.0f );
			pInput += numChannels;
		}
	}
	else if ( numChannels == 4 )
	{
		short *pChannel0 = mpStoredSrcArray[0] + mStoredSamples;
		short *pChannel1 = mpStoredSrcArray[1] + mStoredSamples;
		short *pChannel2 = mpStoredSrcArray[2] + mStoredSamples;
		short *pChannel3 = mpStoredSrcArray[3] + mStoredSamples;
		for ( int i = 0; i < numSamples; ++i )
		{
			pChannel0[i] = ( short )FToI::Fast( pInput[0] * 32768.0f );
			pChannel1[i] = ( short )FToI::Fast( pInput[1] * 32768.0f );
			pChannel2[i] = ( short )FToI::Fast( pInput[2] * 32768.0f );
			pChannel3[i] = ( short )FToI::Fast( pInput[3] * 32768.0f );
			pInput += numChannels;
		}
	}
	else if ( numChannels == 5 )
	{
		short *pChannel0 = mpStoredSrcArray[0] + mStoredSamples;
		short *pChannel1 = mpStoredSrcArray[1] + mStoredSamples;
		short *pChannel2 = mpStoredSrcArray[2] + mStoredSamples;
		short *pChannel3 = mpStoredSrcArray[3] + mStoredSamples;
		short *pChannel4 = mpStoredSrcArray[4] + mStoredSamples;
		for ( int i = 0; i < numSamples; ++i )
		{
			pChannel0[i] = ( short )FToI::Fast( pInput[0] * 32768.0f );
			pChannel1[i] = ( short )FToI::Fast( pInput[1] * 32768.0f );
			pChannel2[i] = ( short )FToI::Fast( pInput[2] * 32768.0f );
			pChannel3[i] = ( short )FToI::Fast( pInput[3] * 32768.0f );
			pChannel4[i] = ( short )FToI::Fast( pInput[4] * 32768.0f );
			pInput += numChannels;
		}
	}
	else if ( numChannels == 6 )
	{
		short *pChannel0 = mpStoredSrcArray[0] + mStoredSamples;
		short *pChannel1 = mpStoredSrcArray[1] + mStoredSamples;
		short *pChannel2 = mpStoredSrcArray[2] + mStoredSamples;
		short *pChannel3 = mpStoredSrcArray[3] + mStoredSamples;
		short *pChannel4 = mpStoredSrcArray[4] + mStoredSamples;
		short *pChannel5 = mpStoredSrcArray[5] + mStoredSamples;
		for ( int i = 0; i < numSamples; ++i )
		{
			pChannel0[i] = ( short )FToI::Fast( pInput[0] * 32768.0f );
			pChannel1[i] = ( short )FToI::Fast( pInput[1] * 32768.0f );
			pChannel2[i] = ( short )FToI::Fast( pInput[2] * 32768.0f );
			pChannel3[i] = ( short )FToI::Fast( pInput[3] * 32768.0f );
			pChannel4[i] = ( short )FToI::Fast( pInput[4] * 32768.0f );
			pChannel5[i] = ( short )FToI::Fast( pInput[5] * 32768.0f );
			pInput += numChannels;
		}
	}
	else
	{
		for ( int channel = 0; channel < numChannels; ++channel )
		{
			short *pDst = mpStoredSrcArray[channel] + mStoredSamples;
			pInput = pSrc + channel;
			for ( int i = 0; i < numSamples; ++i )
			{
				pDst[i] = ( short )FToI::Fast( *pInput * 32768.0f );
				pInput += numChannels;
			}
		}
	}
	mStoredSamples += numSamples;
}

int GcadpcmEnc::EncodeBlock( short *pSrc, unsigned char *pDst, short *pCodeBook )
{
	const int samplesPerBlock = GCADPCM_NIBBLESPERFRAME - 2;
	int encoded[GCADPCM_NUMCOEF][samplesPerBlock];
	unsigned short predScale;
	int i, j, scale;
	double minimum;
	int bestScale;
	double quantized;
	int best;
	int decoded[GCADPCM_NUMCOEF][GCADPCM_NIBBLESPERFRAME];
	int clip;
	int maximum;
	double error;
	int k;
	double difference;
	int residual[samplesPerBlock];

	minimum = 1.0e30;
	best = 0;
	bestScale = 0;
	for ( i = 0; i < GCADPCM_NUMCOEF; ++i )
	{
		for ( k = 0; k < GCADPCM_COEFORDER; ++k )
		{
			decoded[i][k] = pSrc[k];
		}
		for ( j = 0; j < samplesPerBlock; ++j )
		{
			decoded[i][j + GCADPCM_COEFORDER] = 0;
			for ( k = 0; k < GCADPCM_COEFORDER; ++k )
			{
				decoded[i][j + GCADPCM_COEFORDER] += pSrc[j + GCADPCM_COEFORDER - k - 1] * pCodeBook[i * GCADPCM_COEFORDER + k];
			}
			decoded[i][j + GCADPCM_COEFORDER] /= GCADPCM_COEFSCALING;
			residual[j] = pSrc[j + GCADPCM_COEFORDER] - decoded[i][j + GCADPCM_COEFORDER];
			if ( residual[j] > 32767 )
			{
				residual[j] = 32767;
			}
			if ( residual[j] < -32768 )
			{
				residual[j] = -32768;
			}
		}

		maximum = 0;
		for ( j = 0; j < samplesPerBlock; ++j )
		{
			if ( fabs( ( float )residual[j] ) > ( float )fabs( ( double )maximum ) )
			{
				maximum = residual[j];
			}
		}
		for ( scale = 0; scale <= GCADPCM_MAXSCALE; ++scale )
		{
			if ( maximum <= 7 && maximum >= -8 )
			{
				break;
			}
			maximum /= 2;
		}
		scale -= 2;
		if ( scale < -1 )
		{
			scale = -1;
		}

		do
		{
			++scale;
			clip = 0;
			error = 0.0;
			for ( j = 0; j < samplesPerBlock; ++j )
			{
				decoded[i][j + GCADPCM_COEFORDER] = 0;
				for ( k = 0; k < GCADPCM_COEFORDER; ++k )
				{
					decoded[i][j + GCADPCM_COEFORDER] += decoded[i][j + GCADPCM_COEFORDER - k - 1] * pCodeBook[i * GCADPCM_COEFORDER + k];
				}
				residual[j] = ( pSrc[j + GCADPCM_COEFORDER] << GCADPCM_COEFSCALINGBIT ) - decoded[i][j + GCADPCM_COEFORDER];
				residual[j] /= GCADPCM_COEFSCALING;
				quantized = residual[j] / ( float )( 1 << scale );
				if ( residual[j] > 0 )
				{
					encoded[i][j] = ( int )( quantized + 0.4999999 );
				}
				else
				{
					encoded[i][j] = ( int )( quantized - 0.4999999 );
				}
				if ( encoded[i][j] < -8 )
				{
					if ( clip < -8 - encoded[i][j] )
					{
						clip = -8 - encoded[i][j];
					}
					encoded[i][j] = -8;
				}
				if ( encoded[i][j] > 7 )
				{
					if ( clip < encoded[i][j] - 7 )
					{
						clip = encoded[i][j] - 7;
					}
					encoded[i][j] = 7;
				}

				decoded[i][j + GCADPCM_COEFORDER] += ( encoded[i][j] * ( 1 << scale ) ) << GCADPCM_COEFSCALINGBIT;
				decoded[i][j + GCADPCM_COEFORDER] += GCADPCM_COEFSCALING / 2;
				decoded[i][j + GCADPCM_COEFORDER] >>= GCADPCM_COEFSCALINGBIT;
				if ( decoded[i][j + GCADPCM_COEFORDER] > 32767 )
				{
					decoded[i][j + GCADPCM_COEFORDER] = 32767;
				}
				if ( decoded[i][j + GCADPCM_COEFORDER] < -32768 )
				{
					decoded[i][j + GCADPCM_COEFORDER] = -32768;
				}
				difference = pSrc[j + GCADPCM_COEFORDER] - decoded[i][j + GCADPCM_COEFORDER];
				error += difference * difference;
			}
			k = clip + 8;
			while ( k > 256 )
			{
				k >>= 1;
				if ( ++scale >= GCADPCM_MAXSCALE )
				{
					scale = GCADPCM_MAXSCALE - 1;
				}
			}
		}
		while ( scale < GCADPCM_MAXSCALE && clip > GCADPCM_MAXCLIP );
		if ( error < minimum )
		{
			best = i;
			minimum = error;
			bestScale = scale;
		}
	}

	for ( i = 0; i < samplesPerBlock; ++i )
	{
		pSrc[i + GCADPCM_COEFORDER] = ( short )decoded[best][i + GCADPCM_COEFORDER];
	}
	*pDst = ( unsigned char )( ( best << 4 ) | ( bestScale & 15 ) );
	predScale = *pDst++;
	for ( i = 0; i < samplesPerBlock; i += 2 )
	{
		*pDst++ = ( unsigned char )( ( ( encoded[best][i] & 15 ) << 4 ) | ( encoded[best][i + 1] & 15 ) );
	}
	return predScale;
}

void GcadpcmEnc::Decode( unsigned char *pSrc, short *pDst, short *pCodeBook, int loopStart, GcadpcmChanInfo *pInfo )
{
	unsigned char predScale;
	int yn1, yn2;
	short scale, predictor;
	short samples[GCADPCM_NIBBLESPERFRAME - 2];
	short j, k;
	int sample, value;

	sample = 0;
	yn2 = pDst[0];
	yn1 = pDst[1];
	pDst += GCADPCM_COEFORDER;
	predScale = *pSrc;
	scale = 1 << ( *pSrc & 15 );
	predictor = *pSrc >> 4;
	++pSrc;

	for ( k = 0; k < GCADPCM_NIBBLESPERFRAME - 2; k += 2 )
	{
		samples[k] = *pSrc >> 4;
		samples[k + 1] = *pSrc++ & 15;
	}
	for ( k = 0; k < GCADPCM_NIBBLESPERFRAME - 2; ++k )
	{
		if ( samples[k] >= 8 )
		{
			samples[k] -= 16;
		}
	}
	for ( k = 0; k < GCADPCM_NIBBLESPERFRAME - 2; ++k )
	{
		value = ( samples[k] * scale ) << GCADPCM_COEFSCALINGBIT;
		for ( j = 0; j < GCADPCM_COEFORDER; ++j )
		{
			value += *( pDst - ( j + 1 ) ) * pCodeBook[GCADPCM_COEFORDER * predictor + j];
		}
		value += GCADPCM_COEFSCALING / 2;
		value >>= GCADPCM_COEFSCALINGBIT;
		if ( value > 32767 )
		{
			value = 32767;
		}
		else if ( value < -32768 )
		{
			value = -32768;
		}

		if ( sample == loopStart )
		{
			pInfo->loopPredScale = predScale;
			pInfo->loopYn1 = ( unsigned short )yn1;
			pInfo->loopYn2 = ( unsigned short )yn2;
		}
		++sample;
		yn2 = yn1;
		yn1 = ( short )value;
		*pDst++ = ( short )value;
	}
}

int GcadpcmEnc::Durbin( double *r, int order, double *k, double *a, double *pError )
{
	double error = r[0];
	int unstable = 0;
	a[0] = 1.0;
	for ( int i = 1; i <= order; ++i )
	{
		double sum = 0.0;
		for ( int j = 1; j < i; ++j )
		{
			sum += r[i - j] * a[j];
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
			++unstable;
		}
		for ( int j = 1; j < i; ++j )
		{
			a[j] += a[i - j] * a[i];
		}
		double square = a[i] * a[i];
		error *= 1.0 - square;
	}
	*pError = error;
	return unstable;
}

void GcadpcmEnc::Afromk( double *k, double *a, int order )
{
	a[0] = 1.0;
	for ( int i = 1; i <= order; ++i )
	{
		a[i] = k[i];
		for ( int j = 1; j < i; ++j )
		{
			a[j] += a[i - j] * a[i];
		}
	}
}

int GcadpcmEnc::Kfroma( double *a, double *k, int order )
{
	int unstable = 0;
	k[order] = a[order];
	for ( int i = order - 1; i > 0; --i )
	{
		for ( int j = 0; j <= i; ++j )
		{
			double square = k[i + 1] * k[i + 1];
			double divisor = 1.0 - square;
			if ( divisor == 0.0 )
			{
				return 1;
			}
			double coefficient = a[i + 1 - j];
			double reflection = k[i + 1];
			mpKfromaArray[j] = ( a[j] - coefficient * reflection ) / divisor;
		}
		for ( int j = 0; j <= i; ++j )
		{
			a[j] = mpKfromaArray[j];
		}
		k[i] = mpKfromaArray[i];
		if ( fabs( k[i] ) > 1.0 )
		{
			++unstable;
		}
	}
	return unstable;
}

void GcadpcmEnc::Rfroma( double *a, int order, double *r )
{
	int i;
	int j;
	mpRfromaaa[order][0] = 1.0;
	for ( i = 1; i <= order; ++i )
	{
		mpRfromaaa[order][i] = -a[i];
	}
	for ( i = order; i >= 1; --i )
	{
		double divisor = 1.0 - mpRfromaaa[i][i] * mpRfromaaa[i][i];
		for ( j = 1; j <= i - 1; ++j )
		{
			double product = mpRfromaaa[i][i - j] * mpRfromaaa[i][i];
			mpRfromaaa[i - 1][j] = ( mpRfromaaa[i][j] + product ) / divisor;
		}
	}
	r[0] = 1.0;
	for ( int lag = 1; lag <= order; ++lag )
	{
		r[lag] = 0.0;
		for ( j = 1; j <= lag; ++j )
		{
			r[lag] += r[lag - j] * mpRfromaaa[lag][j];
		}
	}
}

double GcadpcmEnc::ModelDist( double *a, double *b, int order )
{
	Rfroma( b, order, mpModelDistr );
	for ( int i = 0; i <= order; ++i )
	{
		mpModelDistra[i] = 0.0;
		for ( int j = 0; j <= order - i; ++j )
		{
			mpModelDistra[i] += a[j] * a[i + j];
		}
	}
	double distance = mpModelDistra[0] * mpModelDistr[0];
	for ( int i = 1; i <= order; ++i )
	{
		distance += 2.0 * mpModelDistra[i] * mpModelDistr[i];
	}
	return distance;
}

void GcadpcmEnc::Acmat( short *pSrc, int order, int length, double **matrix )
{
	for ( int i = 1; i <= order; ++i )
	{
		for ( int j = 1; j <= order; ++j )
		{
			matrix[i][j] = 0.0;
			for ( int k = 0; k < length; ++k )
			{
				matrix[i][j] += pSrc[k - i] * pSrc[k - j];
			}
		}
	}
}

void GcadpcmEnc::Acvect( short *pSrc, int order, int length, double *vector )
{
	for ( int i = 0; i <= order; ++i )
	{
		vector[i] = 0.0;
		for ( int j = 0; j < length; ++j )
		{
			vector[i] -= pSrc[j - i] * pSrc[j];
		}
	}
}

int GcadpcmEnc::Lud( double **matrix, int order, int *index, int *pSign )
{
	int i;
	int j;
	int k;
	int pivot = 0;
	double sum;
	double value;
	double largest;

	*pSign = 1;
	for ( i = 1; i <= order; ++i )
	{
		largest = 0.0;
		for ( j = 1; j <= order; ++j )
		{
			value = fabs( matrix[i][j] );
			if ( value > largest )
			{
				largest = value;
			}
		}
		if ( largest == 0.0 )
		{
			return 1;
		}
		mpLudvv[i] = 1.0 / largest;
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
		largest = 0.0;
		for ( i = j; i <= order; ++i )
		{
			sum = matrix[i][j];
			for ( k = 1; k < j; ++k )
			{
				sum -= matrix[i][k] * matrix[k][j];
			}
			matrix[i][j] = sum;
			value = mpLudvv[i] * fabs( sum );
			if ( value >= largest )
			{
				largest = value;
				pivot = i;
			}
		}
		if ( j != pivot )
		{
			for ( int k = 1; k <= order; ++k )
			{
				double temp = matrix[pivot][k];
				matrix[pivot][k] = matrix[j][k];
				matrix[j][k] = temp;
			}
			*pSign = -*pSign;
			mpLudvv[pivot] = mpLudvv[j];
		}
		index[j] = pivot;
		if ( matrix[j][j] == 0.0 )
		{
			return 1;
		}
		if ( j != order )
		{
			double scale = 1.0 / matrix[j][j];
			for ( i = j + 1; i <= order; ++i )
			{
				matrix[i][j] *= scale;
			}
		}
	}

	largest = 0.0;
	double smallest = 1.0 / GCADPCM_TINY;
	for ( i = 1; i <= order; ++i )
	{
		value = fabs( matrix[i][i] );
		if ( value < smallest )
		{
			smallest = value;
		}
		if ( value > largest )
		{
			largest = value;
		}
	}
	if ( smallest / largest < GCADPCM_TINY )
	{
		return 1;
	}
	return 0;
}

void GcadpcmEnc::Lubksb( double **matrix, int order, int *index, double *b )
{
	int j;
	int first = 0;
	for ( int i = 1; i <= order; ++i )
	{
		int pivot = index[i];
		double sum = b[pivot];
		b[pivot] = b[i];
		if ( first )
		{
			for ( j = first; j <= i - 1; ++j )
			{
				sum -= matrix[i][j] * b[j];
			}
		}
		else if ( sum != 0.0 )
		{
			first = i;
		}
		b[i] = sum;
	}
	for ( int i = order; i >= 1; --i )
	{
		double sum = b[i];
		for ( j = i + 1; j <= order; ++j )
		{
			sum -= matrix[i][j] * b[j];
		}
		double diagonal = matrix[i][i];
		b[i] = sum / diagonal;
	}
}

void GcadpcmEnc::Split( double **table, double *delta, int order, int count, double scale )
{
	for ( int i = 0; i < count; ++i )
	{
		for ( int j = 0; j <= order; ++j )
		{
			table[i + count][j] = table[i][j] + delta[j] * scale;
		}
	}
}

bool GcadpcmEnc::EnsureSpace( int numSamples )
{
	int available = mStoredCapacity - mStoredSamples - ( GCADPCM_NIBBLESPERFRAME - 2 );
	int newSamples = AlignUp( numSamples, 2048 );
	if ( available < numSamples )
	{
		int capacity = mStoredCapacity;
		if ( mStoredCapacity < 1024 * 1024 )
		{
			capacity = 2 * capacity + newSamples;
		}
		else
		{
			capacity += capacity / 4 + newSamples;
		}
		int numChannels = GetChannels();
		for ( int i = 0; i < numChannels; ++i )
		{
			short *pBuf = ( short * )GetSystem()->Alloc( capacity * sizeof( short ), 0, 16 );
			if ( !pBuf )
			{
				return false;
			}
			MemSet( pBuf, 0, capacity * sizeof( short ) );
			if ( mpStoredSrcArray[i] )
			{
				MemCpy( pBuf, mpStoredSrcArray[i], mStoredSamples * sizeof( short ) );
				GetSystem()->Free( mpStoredSrcArray[i] );
			}
			mpStoredSrcArray[i] = pBuf;
		}
		mStoredCapacity = capacity;
	}
	if ( mStoredSamples == 0 )
	{
		mStoredSamples = GCADPCM_COEFORDER;
	}
	return true;
}

void GcadpcmEnc::LoopStateGen( unsigned char *pSrc, short *pCodeBook, int numSamples, int loopStart, GcadpcmChanInfo *pInfo )
{
	short samples[GCADPCM_NIBBLESPERFRAME];
	for ( int i = 0; i < GCADPCM_NIBBLESPERFRAME; ++i )
	{
		samples[i] = 0;
	}
	const int samplesPerBlock = GCADPCM_NIBBLESPERFRAME - 2;
	int size = ( numSamples + samplesPerBlock - 1 ) / samplesPerBlock * GCADPCM_BYTESPERBLOCK;
	int offset = 0;
	int sample = 0;
	while ( offset < size )
	{
		if ( loopStart >= sample && loopStart < sample + samplesPerBlock )
		{
			Decode( pSrc + offset, samples, pCodeBook, loopStart % samplesPerBlock, pInfo );
			break;
		}
		Decode( pSrc + offset, samples, pCodeBook, -1, pInfo );
		samples[0] = samples[samplesPerBlock];
		samples[1] = samples[samplesPerBlock + 1];
		offset += GCADPCM_BYTESPERBLOCK;
		sample += samplesPerBlock;
	}
}

void GcadpcmEnc::Refine( double **table, int order, int count, double **data, int samples, int iterations, double threshold )
{
	unsigned int size = 0;
	LinearAllocAddSize( &size, count * sizeof( double * ), GCADPCM_ALIGN );
	LinearAllocAddSize( &size, count * ( order + 1 ) * sizeof( double ), GCADPCM_ALIGN );
	LinearAllocAddSize( &size, count * sizeof( int ), GCADPCM_ALIGN );
	LinearAllocAddSize( &size, ( order + 1 ) * sizeof( double ), GCADPCM_ALIGN );
	System *pSystem = GetSystem();
	void *pBuffer = pSystem->Alloc( size, "GcadpcmEnc Refine", 16 );
	// SDK bug: the allocation is used without checking for failure.
	void *pMemory = pBuffer;
	double **sums;
	int *counts;
	double *r;
	LinearAlloc( &sums, &pMemory, count * sizeof( double * ), GCADPCM_ALIGN );
	for ( int i = 0; i < count; ++i )
	{
		LinearAlloc( &sums[i], &pMemory, ( order + 1 ) * sizeof( double ), GCADPCM_ALIGN );
	}
	LinearAlloc( &counts, &pMemory, count * sizeof( int ), GCADPCM_ALIGN );
	LinearAlloc( &r, &pMemory, ( order + 1 ) * sizeof( double ), GCADPCM_ALIGN );

	for ( int pass = 0; pass < iterations; ++pass )
	{
		for ( int i = 0; i < count; ++i )
		{
			counts[i] = 0;
			for ( int j = 0; j <= order; ++j )
			{
				sums[i][j] = 0.0;
			}
		}
		for ( int i = 0; i < samples; ++i )
		{
			double minimum = 1.0e30;
			int best = 0;
			for ( int j = 0; j < count; ++j )
			{
				double distance = ModelDist( table[j], data[i], order );
				if ( distance < minimum )
				{
					minimum = distance;
					best = j;
				}
			}
			++counts[best];
			Rfroma( data[i], order, r );
			for ( int j = 0; j <= order; ++j )
			{
				double &sum = sums[best][j];
				sum += r[j];
			}
		}
		for ( int i = 0; i < count; ++i )
		{
			if ( counts[i] > 0 )
			{
				for ( int j = 0; j <= order; ++j )
				{
					sums[i][j] /= counts[i];
				}
			}
		}
		for ( int i = 0; i < count; ++i )
		{
			double error;
			Durbin( sums[i], order, r, table[i], &error );
			for ( int j = 1; j <= order; ++j )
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
			Afromk( r, table[i], order );
		}
	}
	pSystem->Free( pBuffer );
}

Encoder *GcadpcmEnc::CreateInstance( int numChannels, int sampleRate, System *pSystem )
{
	const int order = GCADPCM_COEFORDER;
	const int size = sizeof( double ) * ( order + 1 );
	unsigned int allocation = sizeof( GcadpcmEnc );
	for ( int i = 0; i < 4; ++i )
	{
		LinearAllocAddSize( &allocation, size, GCADPCM_ALIGN );
	}
	LinearAllocAddSize( &allocation, ( order + 1 ) * sizeof( double * ), GCADPCM_ALIGN );
	for ( int i = 0; i <= order; ++i )
	{
		LinearAllocAddSize( &allocation, size, GCADPCM_ALIGN );
	}
	GcadpcmEnc *pThis;
	pSystem->New( &pThis, AlignUp( allocation, 16 ), 16 );
	if ( !pThis )
	{
		return 0;
	}
	void *pMemory = pThis + 1;
	LinearAlloc( &pThis->mpKfromaArray, &pMemory, size, GCADPCM_ALIGN );
	LinearAlloc( &pThis->mpModelDistr, &pMemory, size, GCADPCM_ALIGN );
	LinearAlloc( &pThis->mpModelDistra, &pMemory, size, GCADPCM_ALIGN );
	LinearAlloc( &pThis->mpLudvv, &pMemory, size, GCADPCM_ALIGN );
	LinearAlloc( &pThis->mpRfromaaa, &pMemory, ( order + 1 ) * sizeof( double * ), GCADPCM_ALIGN );
	for ( int i = 0; i <= order; ++i )
	{
		LinearAlloc( &pThis->mpRfromaaa[i], &pMemory, ( i + 1 ) * sizeof( double ), GCADPCM_ALIGN );
	}
	pThis->mpStoredSrcArray = 0;
	pThis->mpStoredSrcArray = ( short ** )pSystem->Alloc( numChannels * sizeof( short * ), 0, 16 );
	if ( !pThis->mpStoredSrcArray )
	{
		pSystem->Free( pThis );
		return 0;
	}
	MemSet( pThis->mpStoredSrcArray, 0, numChannels * sizeof( short * ) );
	pThis->mStoredCapacity = 0;
	pThis->mStoredSamples = 0;
	pThis->mLoopStart = 0;
	pThis->mLoopEnd = 0;
	pThis->mAverageDataRate = numChannels * sampleRate * ( 8.0f / 14.0f );
	pThis->mVbrQuality = 0;
	pThis->mCbrRate = 4000;
	return pThis;
}

int GcadpcmEnc::Encode( float *pSrc, unsigned char *pDst, int numSamples, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	*pNumBytes = 0;
	if ( pNumSeekBytes )
	{
		*pNumSeekBytes = 0;
	}
	if ( EnsureSpace( numSamples ) )
	{
		DeInterleaveToShort( pSrc, numSamples );
	}
	return 0;
}

void GcadpcmEnc::CodeBookGen( short *pSrc, int numSamples, short *pCodeBook )
{
	double **table, **matrix;
	double error;
	int levels, sample, j, order;
	short *window;
	double *delta;
	int sign;
	double coefficient;
	int samplesPerBlock;
	double *vector;
	double **data;
	int used, remaining;
	int *index;
	double threshold;
	double *k;
	int iterations, blocks, level, length, count;
	int i;
	short *input;

	System *pSystem = GetSystem();
	threshold = 10.0;
	order = GCADPCM_COEFORDER;
	iterations = 2;
	samplesPerBlock = GCADPCM_NIBBLESPERFRAME - 2;
	blocks = ( numSamples + samplesPerBlock - 1 ) / samplesPerBlock;
	for ( levels = 1; ( 1 << levels ) < GCADPCM_NUMCOEF; ++levels )
	{
	}

	int rowSize = ( order + 1 ) * sizeof( double );
	count = 1 << levels;
	unsigned int size = 0;
	LinearAllocAddSize( &size, count * sizeof( double * ), GCADPCM_ALIGN );
	LinearAllocAddSize( &size, count * rowSize, GCADPCM_ALIGN );
	LinearAllocAddSize( &size, rowSize, GCADPCM_ALIGN );
	LinearAllocAddSize( &size, GCADPCM_INBUFFERSIZE * sizeof( short ), GCADPCM_ALIGN );
	LinearAllocAddSize( &size, 2 * samplesPerBlock * sizeof( short ), GCADPCM_ALIGN );
	LinearAllocAddSize( &size, rowSize, GCADPCM_ALIGN );
	LinearAllocAddSize( &size, rowSize, GCADPCM_ALIGN );
	LinearAllocAddSize( &size, ( order + 1 ) * sizeof( double * ), GCADPCM_ALIGN );
	LinearAllocAddSize( &size, ( order + 1 ) * rowSize, GCADPCM_ALIGN );
	LinearAllocAddSize( &size, ( order + 1 ) * sizeof( int ), GCADPCM_ALIGN );
	LinearAllocAddSize( &size, blocks * sizeof( double * ), GCADPCM_ALIGN );
	LinearAllocAddSize( &size, blocks * rowSize, GCADPCM_ALIGN );
	void *pBuffer = pSystem->Alloc( size, "GcadpcmEnc CodeBookGen", 16 );
	// SDK bug: the allocation is used without checking for failure.
	void *pMemory = pBuffer;
	LinearAlloc( &table, &pMemory, count * sizeof( double * ), GCADPCM_ALIGN );
	for ( i = 0; i < count; ++i )
	{
		LinearAlloc( &table[i], &pMemory, rowSize, GCADPCM_ALIGN );
	}
	LinearAlloc( &delta, &pMemory, rowSize, GCADPCM_ALIGN );
	LinearAlloc( &input, &pMemory, GCADPCM_INBUFFERSIZE * sizeof( short ), GCADPCM_ALIGN );
	LinearAlloc( &window, &pMemory, 2 * samplesPerBlock * sizeof( short ), GCADPCM_ALIGN );
	for ( i = 0; i < 2 * samplesPerBlock; ++i )
	{
		window[i] = 0;
	}
	LinearAlloc( &vector, &pMemory, rowSize, GCADPCM_ALIGN );
	LinearAlloc( &k, &pMemory, rowSize, GCADPCM_ALIGN );
	LinearAlloc( &matrix, &pMemory, ( order + 1 ) * sizeof( double * ), GCADPCM_ALIGN );
	for ( i = 0; i <= order; ++i )
	{
		LinearAlloc( &matrix[i], &pMemory, rowSize, GCADPCM_ALIGN );
	}
	LinearAlloc( &index, &pMemory, ( order + 1 ) * sizeof( int ), GCADPCM_ALIGN );
	LinearAlloc( &data, &pMemory, blocks * sizeof( double * ), GCADPCM_ALIGN );
	for ( i = 0; i < blocks; ++i )
	{
		LinearAlloc( &data[i], &pMemory, rowSize, GCADPCM_ALIGN );
	}

	used = 0;
	remaining = numSamples;
	while ( remaining > 0 )
	{
		if ( remaining > GCADPCM_INBUFFERSIZE )
		{
			length = GCADPCM_INBUFFERSIZE;
			remaining -= GCADPCM_INBUFFERSIZE;
		}
		else
		{
			length = remaining;
			for ( i = 0; i < samplesPerBlock; ++i )
			{
				if ( length + i >= GCADPCM_INBUFFERSIZE )
				{
					break;
				}
				input[length + i] = 0;
			}
			remaining = 0;
		}
		MemCpy( input, pSrc, length * sizeof( short ) );
		pSrc += length;
		sample = 0;
		while ( sample < length )
		{
			for ( i = 0; i < samplesPerBlock; ++i )
			{
				window[i] = window[i + samplesPerBlock];
			}
			for ( i = 0; i < samplesPerBlock; ++i )
			{
				window[samplesPerBlock + i] = input[sample++];
			}
			Acvect( window + samplesPerBlock, order, samplesPerBlock, vector );
			if ( fabs( vector[0] ) > threshold )
			{
				Acmat( window + samplesPerBlock, order, samplesPerBlock, matrix );
				if ( !Lud( matrix, order, index, &sign ) )
				{
					Lubksb( matrix, order, index, vector );
					vector[0] = 1.0;
					if ( !Kfroma( vector, k, order ) )
					{
						data[used][0] = 1.0;
						for ( i = 1; i <= order; ++i )
						{
							if ( k[i] >= 1.0 )
							{
								k[i] = 1.0 - GCADPCM_TINY;
							}
							if ( k[i] <= -1.0 )
							{
								k[i] = GCADPCM_TINY - 1.0;
							}
						}
						Afromk( k, data[used], order );
						++used;
					}
				}
			}
		}
	}

	vector[0] = 1.0;
	for ( j = 1; j <= order; ++j )
	{
		vector[j] = 0.0;
	}
	for ( i = 0; i < used; ++i )
	{
		Rfroma( data[i], order, table[0] );
		for ( j = 1; j <= order; ++j )
		{
			vector[j] += table[0][j];
		}
	}
	// SDK bug: silent input can leave no predictors to average.
	for ( j = 1; j <= order; ++j )
	{
		vector[j] /= used;
	}
	Durbin( vector, order, k, table[0], &error );
	for ( j = 1; j <= order; ++j )
	{
		if ( k[j] >= 1.0 )
		{
			k[j] = 1.0 - GCADPCM_TINY;
		}
		if ( k[j] <= -1.0 )
		{
			k[j] = GCADPCM_TINY - 1.0;
		}
	}
	Afromk( k, table[0], order );
	level = 0;
	while ( level < levels )
	{
		count = 1 << level;
		for ( i = 0; i <= order; ++i )
		{
			delta[i] = 0.0;
		}
		delta[order - 1] = -1.0;
		Split( table, delta, order, count, 0.01 );
		++level;
		Refine( table, order, 1 << level, data, used, iterations, 0.0 );
	}
	for ( i = 0; i < ( 1 << level ); ++i )
	{
		for ( j = 0; j < order; ++j )
		{
			coefficient = -table[i][j + 1] * GCADPCM_COEFSCALING;
			if ( coefficient > 0.0 )
			{
				if ( coefficient > 32767.0 )
				{
					pCodeBook[i * GCADPCM_COEFORDER + j] = 32767;
				}
				else
				{
					pCodeBook[i * GCADPCM_COEFORDER + j] = ( short )( coefficient + 0.5 );
				}
			}
			else
			{
				if ( coefficient < -32768.0 )
				{
					pCodeBook[i * GCADPCM_COEFORDER + j] = -32768;
				}
				else
				{
					pCodeBook[i * GCADPCM_COEFORDER + j] = ( short )( coefficient - 0.5 );
				}
			}
		}
	}

	pSystem->Free( pBuffer );
}

int GcadpcmEnc::Flush( unsigned char *pDst, int *pNumBytes, void *pSeekData, int *pNumSeekBytes )
{
	if ( pNumSeekBytes )
	{
		*pNumSeekBytes = 0;
	}
	int numSamples = mStoredSamples - GCADPCM_COEFORDER;
	GcadpcmHeader header;
	MemSet( &header, 0, sizeof( header ) );
	unsigned int totalHeaderSize = RoundUp( sizeof( header ) + GetChannels() * sizeof( GcadpcmChanInfo ), 32 );
	if ( mLoopEnd > 0 )
	{
		totalHeaderSize += 12;
	}
	else
	{
		totalHeaderSize += 16;
	}
	ENDIAN::ToBig( header.headerSize, totalHeaderSize );
	if ( mLoopEnd > 0 )
	{
		ENDIAN::ToBig( header.loopStartOffset, NibbleGetAddress( mLoopStart ) );
		ENDIAN::ToBig( header.endOffset, NibbleGetAddress( mLoopEnd ) );
	}
	else
	{
		ENDIAN::ToBig( header.endOffset, NibbleGetAddress( numSamples ) );
	}
	const int samplesPerBlock = GCADPCM_NIBBLESPERFRAME - 2;
	unsigned int adpcmSize = RoundUp( numSamples, samplesPerBlock ) / samplesPerBlock * GCADPCM_BYTESPERBLOCK;
	// SDK bug: the remainder itself is added as padding.
	unsigned int padding = adpcmSize % 32;
	adpcmSize += padding;
	ENDIAN::ToBig( header.adpcmSize, adpcmSize );
	MemCpy( pDst, &header, sizeof( header ) );

	unsigned int offset = totalHeaderSize;
	int numChannels = GetChannels();
	for ( int chan = 0; chan < numChannels; ++chan )
	{
		unsigned char *pChanHeader = pDst + sizeof( header ) + chan * sizeof( GcadpcmChanInfo );
		GcadpcmChanInfo chanInfo;
		GcadpcmChanInfo chanInfoBigEndian;
		MemSet( &chanInfo, 0, sizeof( chanInfo ) );
		MemSet( &chanInfoBigEndian, 0, sizeof( chanInfoBigEndian ) );
		CodeBookGen( mpStoredSrcArray[chan] + GCADPCM_COEFORDER, numSamples, ( short * )chanInfo.codeBook );
		for ( int i = 0; i < GCADPCM_NUMCOEF * GCADPCM_COEFORDER; ++i )
		{
			ENDIAN::ToBig( chanInfoBigEndian.codeBook[i], chanInfo.codeBook[i] );
		}
		unsigned char *pAdpcm = pDst + offset;
		int adpcmOffset = 0;
		for ( int i = 0; i < numSamples; i += samplesPerBlock )
		{
			EncodeBlock( mpStoredSrcArray[chan] + i, pAdpcm + adpcmOffset, ( short * )chanInfo.codeBook );
			adpcmOffset += GCADPCM_BYTESPERBLOCK;
			offset += GCADPCM_BYTESPERBLOCK;
		}
		chanInfo.predScale = *pAdpcm;
		ENDIAN::ToBig( chanInfoBigEndian.predScale, chanInfo.predScale );
		if ( mLoopEnd > 0 )
		{
			LoopStateGen( pAdpcm, ( short * )chanInfo.codeBook, numSamples, mLoopStart, &chanInfo );
			ENDIAN::ToBig( chanInfoBigEndian.loopPredScale, chanInfo.loopPredScale );
			ENDIAN::ToBig( chanInfoBigEndian.loopYn1, chanInfo.loopYn1 );
			ENDIAN::ToBig( chanInfoBigEndian.loopYn2, chanInfo.loopYn2 );
		}
		MemCpy( pChanHeader, &chanInfoBigEndian, sizeof( chanInfoBigEndian ) );
		MemSet( pDst + offset, 0, padding );
		offset += padding;
	}
	mStoredSamples = 0;
	*pNumBytes = offset;
	return numSamples;
}

}
}
}
