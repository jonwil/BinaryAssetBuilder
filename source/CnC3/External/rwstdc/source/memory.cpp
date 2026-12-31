#include <rw/core/stdc/memory.h>

namespace rw
{
namespace core
{
namespace stdc
{

void MemMove( void *dst, const void *src, unsigned int size )
{
	const char *pSrc = (const char *)src;
	char *pDst = (char *)dst;

	if ( pDst <= pSrc || pDst >= pSrc + size )
	{
		MemCopy( dst, src, size );
	}
	else
	{
		pSrc += size;
		pDst += size;
		while ( size-- )
		{
			*--pDst = *--pSrc;
		}
	}
}

void MemFill8( void *dst, unsigned char value, unsigned int size )
{
	unsigned int v = value;

	MemFill32( dst, ( v << 24 ) + ( v << 16 ) + ( v << 8 ) + v, size );
}

void MemFill16( void *dst, unsigned short value, unsigned int size )
{
	unsigned int v = value;

	MemFill32( dst, ( v << 16 ) + v, size );
}

void MemClear( void *dst, unsigned int size )
{
	MemFill32( dst, 0, size );
}

static void MemFill24( void *dst, const void *value, unsigned int size );
static void MemFill128( void *dst, const void *value, unsigned int size );
static void MemFillAny( void *dst, const void *value, unsigned int size, unsigned int valueSize );

void MemFillSpecific( void *dst, const void *value, unsigned int size, unsigned int valueSize )
{
	switch ( valueSize )
	{
	case 1:
	{
		unsigned char v8 = *(const unsigned char *)value;
		MemFill8( dst, v8, size );
		break;
	}
	case 2:
	{
		unsigned short v16 = *(const unsigned short *)value;
		MemFill16( dst, v16, size );
		break;
	}
	case 3:
		MemFill24( dst, value, size );
		break;
	case 4:
	{
		unsigned int v32 = *(const unsigned int *)value;
		MemFill32( dst, v32, size );
		break;
	}
	case 16:
		MemFill128( dst, value, size );
		break;
	default:
		MemFillAny( dst, value, size, valueSize );
		break;
	}
}

static void MemFill128( void *dst, const void *value, unsigned int size )
{
	unsigned char *pDest = (unsigned char *)dst;
	const unsigned char *pValue8 = (const unsigned char *)value;
	unsigned int v1, v2, v3, v4;
	unsigned int carry;
	unsigned int swap0, swap1;

	if ( (unsigned int)pValue8 & 3 )
	{
		v1 = pValue8[0] + ( pValue8[1] << 8 ) + ( pValue8[2] << 8 << 8 ) + ( pValue8[3] << 8 << 8 << 8 );
		v2 = pValue8[4] + ( pValue8[5] << 8 ) + ( pValue8[6] << 8 << 8 ) + ( pValue8[7] << 8 << 8 << 8 );
		v3 = pValue8[8] + ( pValue8[9] << 8 ) + ( pValue8[10] << 8 << 8 ) + ( pValue8[11] << 8 << 8 << 8 );
		v4 = pValue8[12] + ( pValue8[13] << 8 ) + ( pValue8[14] << 8 << 8 ) + ( pValue8[15] << 8 << 8 << 8 );
	}
	else
	{
		v1 = ( (const unsigned int *)pValue8 )[0];
		v2 = ( (const unsigned int *)pValue8 )[1];
		v3 = ( (const unsigned int *)pValue8 )[2];
		v4 = ( (const unsigned int *)pValue8 )[3];
	}
	if ( (unsigned int)pDest & 15 )
	{
		while ( ( (unsigned int)pDest & 3 ) && size > 0 )
		{
			size--;
			*pDest = (unsigned char)v1;
			pDest++;
			carry = v1;
			v1 = ( v1 >> 8 ) + ( v2 << 24 );
			v2 = ( v2 >> 8 ) + ( v3 << 24 );
			v3 = ( v3 >> 8 ) + ( v4 << 24 );
			v4 = ( v4 >> 8 ) + ( carry << 24 );
		}
		if ( size >= 256 )
		{
			switch ( (unsigned int)pDest & 12 )
			{
			case 12:
				*(unsigned int *)pDest = v1;
				pDest += 4;
				size -= 4;
				swap0 = v1;
				v1 = v2;
				v2 = v3;
				v3 = v4;
				v4 = swap0;
				break;
			case 8:
				( (unsigned int *)pDest )[0] = v1;
				( (unsigned int *)pDest )[1] = v2;
				pDest += 8;
				size -= 8;
				swap0 = v1;
				swap1 = v3;
				v1 = swap1;
				v3 = swap0;
				swap0 = v2;
				swap1 = v4;
				v2 = swap1;
				v4 = swap0;
				break;
			case 4:
				( (unsigned int *)pDest )[0] = v1;
				( (unsigned int *)pDest )[1] = v2;
				( (unsigned int *)pDest )[2] = v3;
				pDest += 12;
				size -= 12;
				swap0 = v4;
				v4 = v3;
				v3 = v2;
				v2 = v1;
				v1 = swap0;
				break;
			}
		}
	}
	while ( size >= 16 )
	{
		( (unsigned int *)pDest )[0] = v1;
		( (unsigned int *)pDest )[1] = v2;
		( (unsigned int *)pDest )[2] = v3;
		( (unsigned int *)pDest )[3] = v4;
		size -= 16;
		pDest += 16;
	}
	if ( size > 0 )
	{
		unsigned int i = 0;
		while ( size >= 4 )
		{
			*(unsigned int *)pDest = v1;
			pDest += 4;
			size -= 4;
			v1 = v2;
			v2 = v3;
			v3 = v4;
		}
		for ( i = 0; i < 4 && size != 0; i++ )
		{
			*pDest = (unsigned char)v1;
			pDest++;
			v1 >>= 8;
			size--;
		}
	}
}

static void MemFill24( void *dst, const void *value, unsigned int size )
{
	unsigned char *pDest = (unsigned char *)dst;
	const unsigned char *pSrc = (const unsigned char *)value;
	unsigned int patternByte1, patternByte2, patternByte3;
	unsigned int block0, block1, block2;

	patternByte1 = pSrc[0];
	patternByte2 = pSrc[1];
	patternByte3 = pSrc[2];
	block0 = patternByte1 + ( patternByte2 << 8 ) + ( patternByte3 << 8 << 8 ) + ( patternByte1 << 8 << 8 << 8 );
	block1 = patternByte2 + ( patternByte3 << 8 ) + ( patternByte1 << 8 << 8 ) + ( patternByte2 << 8 << 8 << 8 );
	block2 = patternByte3 + ( patternByte1 << 8 ) + ( patternByte2 << 8 << 8 ) + ( patternByte3 << 8 << 8 << 8 );
	while ( ( (unsigned int)pDest & 3 ) && size > 0 )
	{
		size--;
		*pDest = (unsigned char)block0;
		pDest++;
		unsigned int carry = block0;
		block0 = ( block0 >> 8 ) + ( block1 << 24 );
		block1 = ( block1 >> 8 ) + ( block2 << 24 );
		block2 = ( block2 >> 8 ) + ( carry << 24 );
	}
	while ( size >= 12 )
	{
		( (unsigned int *)pDest )[0] = block0;
		( (unsigned int *)pDest )[1] = block1;
		( (unsigned int *)pDest )[2] = block2;
		pDest += 12;
		size -= 12;
	}
	while ( size >= 4 )
	{
		*(unsigned int *)pDest = block0;
		pDest += 4;
		size -= 4;
		block0 = block1;
		block1 = block2;
	}
	while ( size >= 1 )
	{
		*pDest = (unsigned char)block0;
		block0 >>= 8;
		pDest++;
		size--;
	}
}

static void MemFillAny( void *dst, const void *value, unsigned int size, unsigned int valueSize )
{
	unsigned char *pDst = (unsigned char *)dst;
	const unsigned char *pValue = (const unsigned char *)value;
	const unsigned char *pCur = pValue;

	if ( !( valueSize & 3 ) && !( (unsigned int)dst & 3 ) && !( (unsigned int)value & 3 ) )
	{
		unsigned int i = 0;

		while ( size >= 4 )
		{
			pCur = pValue;
			for ( i = 0; i < valueSize && size >= 4; i += 4 )
			{
				*(unsigned int *)pDst = *(const unsigned int *)pCur;
				pDst += 4;
				pCur += 4;
				size -= 4;
			}
		}
		if ( i == valueSize )
		{
			i = 0;
		}
		pCur = pValue + i;
		while ( size >= 1 )
		{
			*pDst = *pCur;
			pDst++;
			pCur++;
			size--;
		}
	}
	else
	{
		while ( size >= 1 )
		{
			pCur = pValue;
			for ( unsigned int j = 0; j < valueSize && size >= 1; j++ )
			{
				*pDst = *pCur;
				pDst++;
				pCur++;
				size--;
			}
		}
	}
}

int MemCompare( const void *a, const void *b, unsigned int size )
{
	const char *p1 = (const char *)a;
	const char *p2 = (const char *)b;

	for ( unsigned int i = 0; i < size; i++ )
	{
		if ( *p1 < *p2 )
		{
			return -1;
		}
		else if ( *p1 > *p2 )
		{
			return 1;
		}
		p1++;
		p2++;
	}
	return 0;
}

}
}
}
