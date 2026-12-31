#include <intrin.h>
#include <windows.h>
#include <float.h>
#include <limits.h>
#include <malloc.h>
#include <string.h>
#include <algorithm>
#include <atomic>
#include <exception>
#include <functional>
#include <new>
#include <vector>
#include "CompressDXT.h"

// For DXT1 the library reads a local it never sets, unless four colours are forced. By what is on the stack
// it then tries only blocks with three colours (0), only those with four (1) or both (anything else).
// Both is much the best, so the stack the library is going to use is filled with that first.
static __declspec( noinline ) void FillStack()
{
	const size_t StackSize = 128 * 1024;
	__stosb( static_cast<unsigned char *>( _alloca( StackSize ) ), 0xFF, StackSize );
}

// What the library needs to make mipmaps, in bytes for a pixel of the image.
static const unsigned long long LibraryMemorySize = 104;

static NV_ERROR_CODE IgnoreData( const void *, size_t, const MIPMapData *, void * )
{
	return NV_OK;
}

// Any colour that DXT1 cannot hold makes the library fill all its tables.
static bool FillTables()
{
	nvImage<rgba_t> image;
	image.resize( 8, 8 );
	for ( size_t i = 0; i < image.size(); i++ )
	{
		image[i].set( 100, 150, 200, 255 );
	}
	nvCompressionOptions options;
	options.textureFormat = kDXT1;
	options.GenerateMIPMaps( 0 );
	FillStack();
	nvDDS::nvDXTcompress( image, &options, IgnoreData );
	return true;
}

// The library fills its tables when it is first used, which must not happen in two threads at once.
static void Prepare()
{
	static const bool isPrepared = FillTables();
}

// Calls a function for every number below a count, in several threads. They round as the calling thread does, because
// the result of the library depends on that.
class ParallelLoop
{
public:
	typedef std::function<NV_ERROR_CODE( size_t )> Function;

private:
	const Function &m_Function;
	size_t m_Count;
	std::atomic<size_t> m_Next;
	std::atomic<NV_ERROR_CODE> m_Error;
	SRWLOCK m_ExceptionLock;
	std::exception_ptr m_Exception;
	unsigned int m_ControlWordX87;
	unsigned int m_ControlWordSse;

	ParallelLoop( size_t count, const Function &function ) :
		m_Function( function ),
		m_Count( count ),
		m_Next( 0 ),
		m_Error( NV_OK )
	{
		InitializeSRWLock( &m_ExceptionLock );
		__control87_2( 0, 0, &m_ControlWordX87, &m_ControlWordSse );
	}

	static void SetControlWords( unsigned int x87, unsigned int sse )
	{
		__control87_2( x87, _MCW_EM | _MCW_IC | _MCW_RC | _MCW_PC, &x87, NULL );
		__control87_2( sse, _MCW_EM | _MCW_RC | _MCW_DN, NULL, &sse );
	}

	static void CALLBACK RunInThread( PTP_CALLBACK_INSTANCE instance, void *context, PTP_WORK work )
	{
		ParallelLoop *loop = static_cast<ParallelLoop *>( context );
		unsigned int x87;
		unsigned int sse;
		__control87_2( 0, 0, &x87, &sse );
		SetControlWords( loop->m_ControlWordX87, loop->m_ControlWordSse );
		loop->RunNext();
		SetControlWords( x87, sse );
	}

	void RunNext()
	{
		try
		{
			size_t next;
			while ( !m_Error && ( next = m_Next++ ) < m_Count )
			{
				NV_ERROR_CODE error = m_Function( next );
				if ( error )
				{
					m_Error = error;
				}
			}
		}
		catch ( ... )
		{
			AcquireSRWLockExclusive( &m_ExceptionLock );
			m_Exception = std::current_exception();
			ReleaseSRWLockExclusive( &m_ExceptionLock );
			m_Error = NV_FAIL;
		}
	}

public:
	static size_t GetThreadCount()
	{
		return GetActiveProcessorCount( ALL_PROCESSOR_GROUPS );
	}

	static NV_ERROR_CODE Run( size_t count, const Function &function )
	{
		ParallelLoop loop( count, function );
		PTP_WORK work = count > 1 ? CreateThreadpoolWork( RunInThread, &loop, NULL ) : NULL;
		if ( work )
		{
			for ( size_t i = std::min<size_t>( GetThreadCount(), count ); i > 1; i-- )
			{
				SubmitThreadpoolWork( work );
			}
		}
		loop.RunNext();
		if ( work )
		{
			WaitForThreadpoolWorkCallbacks( work, TRUE );
			CloseThreadpoolWork( work );
		}
		if ( loop.m_Exception )
		{
			std::rethrow_exception( loop.m_Exception );
		}
		return loop.m_Error;
	}
};

// Makes rows of a mipmap exactly as the library does, but without its several copies of the whole image in floating point.
// Every mipmap comes straight from the image, through a triangle filter that is twice as wide for each level. The library
// works with x87 registers and stores a float after every step, so Real is the type with the precision they are set to.
template <typename Real>
class MipMapFilter
{
private:
	// Of the pixels of the image for a pixel of the mipmap, in one direction.
	struct Weights
	{
		size_t First;
		std::vector<Real> Values;
	};

	const nvImage<rgba_t> &m_Image;
	size_t m_Width;
	size_t m_ScaleX;
	size_t m_ScaleY;
	bool m_RowsFirst;
	std::vector<Weights> m_Weights;
	std::vector<float> m_Row;

	static Real GetTriangle( size_t pixel, Real center, Real scale )
	{
		Real x = ( static_cast<Real>( pixel ) + static_cast<Real>( 0.5 ) - center ) / scale;
		return x < -1 ? 0 : x < 0 ? 1 + x : x < 1 ? 1 - x : 0;
	}

	static Weights GetWeights( size_t pixel, size_t scale, size_t size )
	{
		Real width = static_cast<Real>( scale );
		Real center = ( static_cast<Real>( pixel ) + static_cast<Real>( 0.5 ) ) * width;
		Weights weights;
		weights.First = static_cast<size_t>( std::max<Real>( center - width + static_cast<Real>( 0.5 ), 0 ) );
		size_t end = std::min<size_t>( static_cast<size_t>( center + width + static_cast<Real>( 0.5 ) ), size );
		Real sum = 0;
		for ( size_t i = weights.First; i < end; i++ )
		{
			sum += GetTriangle( i, center, width );
		}
		Real factor = 1 / sum;
		sum = 0;
		for ( size_t i = weights.First; i < end; i++ )
		{
			weights.Values.push_back( GetTriangle( i, center, width ) * factor );
			sum += weights.Values.back();
		}
		if ( sum != 1 )
		{
			size_t middle = std::min<size_t>( static_cast<size_t>( center + static_cast<Real>( 0.5 ) ), end - 1 );
			weights.Values[middle - weights.First] += 1 - sum;
		}
		return weights;
	}

	static __m128 Load( const rgba_t &pixel )
	{
		const __m128i zero = _mm_setzero_si128();
		__m128i values = _mm_cvtsi32_si128( *reinterpret_cast<const int *>( &pixel ) );
		return _mm_div_ps( _mm_cvtepi32_ps( _mm_unpacklo_epi16( _mm_unpacklo_epi8( values, zero ), zero ) ), _mm_set1_ps( 255 ) );
	}

	static __m128 AddWeighted( __m128 sum, __m128 pixel, float weight )
	{
		return _mm_add_ps( sum, _mm_mul_ps( pixel, _mm_set1_ps( weight ) ) );
	}

	static __m128 AddWeighted( __m128 sum, __m128 pixel, double weight )
	{
		__m128d factor = _mm_set1_pd( weight );
		__m128d low = _mm_add_pd( _mm_cvtps_pd( sum ), _mm_mul_pd( _mm_cvtps_pd( pixel ), factor ) );
		__m128d high = _mm_add_pd( _mm_cvtps_pd( _mm_movehl_ps( sum, sum ) ), _mm_mul_pd( _mm_cvtps_pd( _mm_movehl_ps( pixel, pixel ) ), factor ) );
		return _mm_movelh_ps( _mm_cvtpd_ps( low ), _mm_cvtpd_ps( high ) );
	}

public:
	MipMapFilter( const nvImage<rgba_t> &image, size_t width, size_t height ) :
		m_Image( image ),
		m_Width( width ),
		m_ScaleX( image.width() / width ),
		m_ScaleY( image.height() / height ),
		m_Row( image.width() * 4 )
	{
		// The library adds up rows of the image first, unless fewer steps are needed when it begins with the pixels in a row.
		m_RowsFirst = width * ( height * m_ScaleY + image.height() * m_ScaleX ) >= height * ( width * m_ScaleX + image.width() * m_ScaleY );
		for ( size_t x = 0; x < width; x++ )
		{
			m_Weights.push_back( GetWeights( x, m_ScaleX, image.width() ) );
		}
	}

	void MakeRow( size_t row, float *result )
	{
		Weights rows = GetWeights( row, m_ScaleY, m_Image.height() );
		std::fill( m_Row.begin(), m_Row.end(), 0.0f );
		std::fill( result, result + m_Width * 4, 0.0f );
		for ( size_t i = 0; i < rows.Values.size(); i++ )
		{
			const rgba_t *pixels = &m_Image[( rows.First + i ) * m_Image.width()];
			if ( m_RowsFirst )
			{
				float *sum = &m_Row[0];
				for ( size_t x = 0; x < m_Image.width(); x++, sum += 4 )
				{
					_mm_storeu_ps( sum, AddWeighted( _mm_loadu_ps( sum ), Load( pixels[x] ), rows.Values[i] ) );
				}
			}
			else
			{
				float *sum = result;
				for ( size_t x = 0; x < m_Width; x++, sum += 4 )
				{
					const Weights &weights = m_Weights[x];
					__m128 pixel = _mm_setzero_ps();
					for ( size_t j = 0; j < weights.Values.size(); j++ )
					{
						pixel = AddWeighted( pixel, Load( pixels[weights.First + j] ), weights.Values[j] );
					}
					_mm_storeu_ps( sum, AddWeighted( _mm_loadu_ps( sum ), pixel, rows.Values[i] ) );
				}
			}
		}
		if ( m_RowsFirst )
		{
			for ( size_t x = 0; x < m_Width; x++ )
			{
				const Weights &weights = m_Weights[x];
				const float *pixels = &m_Row[weights.First * 4];
				__m128 sum = _mm_setzero_ps();
				for ( size_t i = 0; i < weights.Values.size(); i++ )
				{
					sum = AddWeighted( sum, _mm_loadu_ps( pixels + i * 4 ), weights.Values[i] );
				}
				_mm_storeu_ps( result + x * 4, sum );
			}
		}
	}
};

// Cuts an image and its mipmaps into strips, which are compressed in several threads. The result is what the library makes
// of the whole image, because a block of 4x4 pixels does not depend on the others.
class StripCompressor
{
private:
	struct Level
	{
		size_t Width;
		size_t Height;
		// Of a mipmap, four floats for a pixel. The first level is the image itself.
		std::vector<float> MipMap;
		std::vector<unsigned char> Blocks;
	};

	struct Strip
	{
		size_t Level;
		size_t Row;
		size_t Height;
	};

	struct Output
	{
		unsigned char *Position;
		unsigned char *End;
	};

	static const size_t MinimumImageSize = 128 * 128;
	static const size_t MinimumBlocks = 256;
	// The rows of the image that are added up for a strip of a mipmap.
	static const size_t RowsPerMipMapStrip = 64;
	// For what the library needs to compress strips in all threads.
	static const size_t StripMemorySize = 0x1000000;

	nvImage<rgba_t> &m_Image;
	nvCompressionOptions m_Options;
	std::vector<Level> m_Levels;

	static NV_ERROR_CODE AddBlocks( const void *data, size_t size, const MIPMapData *mipMap, void *userData )
	{
		Output &output = *static_cast<Output *>( userData );
		if ( mipMap )
		{
			if ( size > static_cast<size_t>( output.End - output.Position ) )
			{
				return NV_FAIL;
			}
			memcpy( output.Position, data, size );
			output.Position += size;
		}
		return NV_OK;
	}

	size_t GetBlockSize() const
	{
		return m_Options.textureFormat == kDXT1 ? 8 : 16;
	}

	void AddLevels()
	{
		Level level;
		level.Width = m_Image.width();
		level.Height = m_Image.height();
		m_Levels.push_back( level );
		if ( m_Options.mipMapGeneration == kGenerateMipMaps )
		{
			size_t count = m_Options.numMipMapsToWrite;
			while ( ( level.Width > 1 || level.Height > 1 ) && ( count == 0 || m_Levels.size() < count ) )
			{
				level.Width = std::max<size_t>( level.Width / 2, 1 );
				level.Height = std::max<size_t>( level.Height / 2, 1 );
				m_Levels.push_back( level );
			}
		}
	}

	void AddStrips( std::vector<Strip> &strips, size_t level, size_t height )
	{
		Strip strip;
		strip.Level = level;
		for ( strip.Row = 0; strip.Row < m_Levels[level].Height; strip.Row += height )
		{
			strip.Height = std::min<size_t>( height, m_Levels[level].Height - strip.Row );
			strips.push_back( strip );
		}
	}

	// Of the x87 registers. The mipmaps can only be made for two of the three, and with the usual rounding.
	static unsigned int GetPrecision()
	{
		unsigned int x87;
		unsigned int sse;
		__control87_2( 0, 0, &x87, &sse );
		return ( x87 & _MCW_RC ) == _RC_NEAR && ( sse & _MCW_RC ) == _RC_NEAR ? x87 & _MCW_PC : _PC_64;
	}

	// Has the library process some rows of a level.
	NV_ERROR_CODE Process( const Strip &strip, nvCompressionOptions &options, DXTWriteCallback callback )
	{
		const Level &level = m_Levels[strip.Level];
		if ( strip.Level == 0 )
		{
			nvImage<rgba_t> image;
			image.resize( level.Width, strip.Height );
			memcpy( image.pixels(), m_Image.pixels() + strip.Row * level.Width, image.size() * sizeof( rgba_t ) );
			FillStack();
			return nvDDS::nvDXTcompress( image, &options, callback );
		}
		fpImage image;
		image.resize( level.Width, strip.Height );
		for ( size_t row = 0; row < strip.Height; row++ )
		{
			memcpy( image.pixelsRC( row, 0 ), &level.MipMap[( strip.Row + row ) * level.Width * 4], level.Width * sizeof( fpPixel ) );
		}
		FillStack();
		return nvDDS::nvDXTcompress( image, &options, callback );
	}

	template <typename Real>
	void MakeMipMapStrip( const Strip &strip )
	{
		Level &level = m_Levels[strip.Level];
		MipMapFilter<Real> filter( m_Image, level.Width, level.Height );
		for ( size_t row = strip.Row; row < strip.Row + strip.Height; row++ )
		{
			filter.MakeRow( row, &level.MipMap[row * level.Width * 4] );
		}
	}

	NV_ERROR_CODE MakeMipMaps()
	{
		std::vector<Strip> strips;
		for ( size_t i = 1; i < m_Levels.size(); i++ )
		{
			Level &level = m_Levels[i];
			level.MipMap.resize( level.Width * level.Height * 4 );
			AddStrips( strips, i, std::max<size_t>( RowsPerMipMapStrip * level.Height / m_Image.height() / 2, 1 ) );
		}
		bool isSinglePrecision = GetPrecision() == _PC_24;
		return ParallelLoop::Run( strips.size(), [this, &strips, isSinglePrecision]( size_t index )
		{
			if ( isSinglePrecision )
			{
				MakeMipMapStrip<float>( strips[index] );
			}
			else
			{
				MakeMipMapStrip<double>( strips[index] );
			}
			return NV_OK;
		} );
	}

	NV_ERROR_CODE CompressStrip( const Strip &strip )
	{
		Level &level = m_Levels[strip.Level];
		size_t rowSize = ( level.Width + 3 ) / 4 * GetBlockSize();
		Output output;
		output.Position = &level.Blocks[strip.Row / 4 * rowSize];
		output.End = output.Position + ( strip.Height + 3 ) / 4 * rowSize;
		nvCompressionOptions options = m_Options;
		options.DoNotGenerateMIPMaps();
		options.user_data = &output;
		NV_ERROR_CODE error = Process( strip, options, AddBlocks );
		return error == NV_OK && output.Position != output.End ? NV_FAIL : error;
	}

	NV_ERROR_CODE CompressLevels()
	{
		std::vector<Strip> strips;
		for ( size_t i = 0; i < m_Levels.size(); i++ )
		{
			Level &level = m_Levels[i];
			size_t blocksPerRow = ( level.Width + 3 ) / 4;
			level.Blocks.resize( blocksPerRow * ( ( level.Height + 3 ) / 4 ) * GetBlockSize() );
			AddStrips( strips, i, ( MinimumBlocks + blocksPerRow - 1 ) / blocksPerRow * 4 );
		}
		return ParallelLoop::Run( strips.size(), [this, &strips]( size_t index ) { return CompressStrip( strips[index] ); } );
	}

	NV_ERROR_CODE Write( DXTWriteCallback callback, void *userData )
	{
		const unsigned int HeaderSize = 124;
		const unsigned int PixelFormatSize = 32;
		bool hasMipMaps = m_Options.mipMapGeneration != kNoMipMaps;
		unsigned int header[1 + HeaderSize / 4] = { 0 };
		header[0] = MAKEFOURCC( 'D', 'D', 'S', ' ' );
		header[1] = HeaderSize;
		header[2] = 0x81007 | ( hasMipMaps ? 0x20000 : 0 );
		header[3] = m_Levels[0].Height;
		header[4] = m_Levels[0].Width;
		header[5] = m_Levels[0].Blocks.size();
		header[7] = hasMipMaps ? m_Levels.size() : 0;
		header[19] = PixelFormatSize;
		header[20] = 4;
		header[21] = m_Options.textureFormat == kDXT5 ? MAKEFOURCC( 'D', 'X', 'T', '5' ) : m_Options.textureFormat == kDXT3 ? MAKEFOURCC( 'D', 'X', 'T', '3' ) : MAKEFOURCC( 'D', 'X', 'T', '1' );
		header[27] = 0x1000 | ( hasMipMaps ? 0x400008 : 0 );
		NV_ERROR_CODE error = callback( header, sizeof( header ), NULL, userData );
		for ( size_t i = 0; i < m_Levels.size() && !error; i++ )
		{
			MIPMapData mipMap;
			mipMap.mipLevel = i;
			mipMap.width = m_Levels[i].Width;
			mipMap.height = m_Levels[i].Height;
			mipMap.faceNumber = 0;
			mipMap.numFaces = 1;
			error = callback( &m_Levels[i].Blocks[0], m_Levels[i].Blocks.size(), &mipMap, userData );
		}
		return error;
	}

public:
	StripCompressor( nvImage<rgba_t> &image, const nvCompressionOptions &options ) :
		m_Image( image ),
		m_Options( options )
	{
	}

	// Small images are not worth it. With kDXT1a a block does depend on the one before it.
	static bool CanCompress( const nvImage<rgba_t> &image, const nvCompressionOptions &options )
	{
		size_t width = image.width();
		size_t height = image.height();
		return width * height >= MinimumImageSize && ( width & ( width - 1 ) ) == 0 && ( height & ( height - 1 ) ) == 0 &&
			( options.textureFormat == kDXT1 || options.textureFormat == kDXT3 || options.textureFormat == kDXT5 ) &&
			options.textureType == kTextureTypeTexture2D && options.rescaleImageType == kRescaleNone &&
			( options.mipMapGeneration == kNoMipMaps || options.mipMapGeneration == kGenerateMipMaps && width > 1 && height > 1 &&
				options.mipFilterType == kMipFilterTriangle && !options.bEnableFilterGamma && !options.bOverrideFilterWidth && GetPrecision() != _PC_64 );
	}

	// The mipmaps and the blocks take less than eight bytes for a pixel of the image.
	static unsigned long long GetMemorySize( const nvImage<rgba_t> &image )
	{
		return image.width() * image.height() * 8ull + StripMemorySize;
	}

	NV_ERROR_CODE Compress( DXTWriteCallback callback )
	{
		AddLevels();
		NV_ERROR_CODE error = MakeMipMaps();
		if ( !error )
		{
			error = CompressLevels();
		}
		return error ? error : Write( callback, m_Options.user_data );
	}
};

unsigned long long GetCompressionMemorySize( const nvImage<rgba_t> &image, const nvCompressionOptions &options )
{
	unsigned long long size = image.width() * image.height() * LibraryMemorySize;
	return StripCompressor::CanCompress( image, options ) ? std::min<unsigned long long>( size, StripCompressor::GetMemorySize( image ) ) : size;
}

// The library works its sizes out in 32 bits. Those of a larger image wrap around, and it writes past the end of its memory.
static void CheckSize( unsigned long long pixelCount, const nvCompressionOptions &options )
{
	if ( options.mipMapGeneration == kGenerateMipMaps && pixelCount * LibraryMemorySize > UINT_MAX )
		throw std::bad_alloc();
}

__declspec( noinline ) NV_ERROR_CODE CompressDXT( nvImage<rgba_t> &image, nvCompressionOptions *options, DXTWriteCallback callback )
{
	Prepare();
	if ( StripCompressor::CanCompress( image, *options ) )
	{
		return StripCompressor( image, *options ).Compress( callback );
	}
	CheckSize( image.size(), *options );
	FillStack();
	return nvDDS::nvDXTcompress( image, options, callback );
}

__declspec( noinline ) NV_ERROR_CODE CompressDXT( const RGBAMipMappedVolumeMap &volume, nvCompressionOptions *options, DXTWriteCallback callback )
{
	Prepare();
	FillStack();
	return nvDDS::nvDXTcompress( volume, options, callback );
}
