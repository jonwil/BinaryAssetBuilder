#include <PPMalloc/EAGeneralAllocator.h>
#include <windows.h>
#include <string.h>
#include <new>

#ifndef PPM_NEW_CORE_SIZE_DEFAULT
#define PPM_NEW_CORE_SIZE_DEFAULT ( 16 * 1024 * 1024 )
#endif

#ifndef PPM_CORE_INCREMENT_SIZE_DEFAULT
#define PPM_CORE_INCREMENT_SIZE_DEFAULT ( 4 * 1024 * 1024 )
#endif

#ifndef PPM_MAX_MALLOC_FAILURE_COUNT_DEFAULT
#define PPM_MAX_MALLOC_FAILURE_COUNT_DEFAULT 256
#endif

struct PPMMutex
{
	CRITICAL_SECTION mCriticalSection;
	volatile int mnLockCount;

	PPMMutex() : mnLockCount( 0 )
	{
		InitializeCriticalSectionAndSpinCount( &mCriticalSection, 10 );
	}

	~PPMMutex()
	{
		DeleteCriticalSection( &mCriticalSection );
	}
};

void *PPMMutexCreate( void *pData )
{
	PPMMutex *const pMutex = new( pData ) PPMMutex;
	return pMutex;
}

void PPMMutexDestroy( void *pMutex )
{
	( (PPMMutex *)pMutex )->~PPMMutex();
}

int PPMMutexLock( void *pMutex )
{
	EnterCriticalSection( &( (PPMMutex *)pMutex )->mCriticalSection );
	return ++( (PPMMutex *)pMutex )->mnLockCount;
}

int PPMMutexUnlock( void *pMutex )
{
	const int nLockCount = --( (PPMMutex *)pMutex )->mnLockCount;
	LeaveCriticalSection( &( (PPMMutex *)pMutex )->mCriticalSection );
	return nLockCount;
}

int PPMMutexGetLockCount( const void *pMutex )
{
	return ( (const PPMMutex *)pMutex )->mnLockCount;
}

volatile EA::Allocator::GeneralAllocator::InitCallbackNode *volatile EA::Allocator::GeneralAllocator::mpInitCallbackNode = NULL;

EA::Allocator::GeneralAllocator::GeneralAllocator( void *pInitialCore, size_t nInitialCoreSize, bool bShouldFreeInitialCore, bool bShouldTrimInitialCore, CoreFreeFunction pInitialCoreFreeFunction, void *pInitialCoreFreeFunctionContext )
	: mbInitialized( false ),
	  mnMaxFastBinChunkSize( 0 ),
	  mpFastBinArray(),
	  mpBinArray(),
	  mBinBitmap(),
	  mpTopChunk( NULL ),
	  mpLastRemainderChunk( NULL ),
	  mHeadCoreBlock(),
	  mpHighFence( NULL ),
	  mbHighFenceInternallyDisabled( false ),
	  mbSystemAllocEnabled( true ),
	  mnCheckChunkReentrancyCount( 0 ),
	  mcTraceFieldDelimiter( '\t' ),
	  mcTraceRecordDelimiter( '\n' ),
	  mAutoHeapValidationLevel( kHeapValidationLevelNone ),
	  mnAutoHeapValidationFrequency( 0 ),
	  mnAutoHeapValidationEventCount( 0 ),
	  mbHeapValidationActive( false ),
	  mnMMapCount( 0 ),
	  mnMMapMallocTotal( 0 ),
	  mnMMapMaxAllowed( 0 ),
	  mnMMapThreshold( 0 ),
	  mbMMapTopDown( false ),
	  mHeadMMapChunk(),
	  mpMallocFailureFunction( NULL ),
	  mpMallocFailureFunctionContext( NULL ),
	  mnMaxMallocFailureCount( PPM_MAX_MALLOC_FAILURE_COUNT_DEFAULT ),
	  mpAssertionFailureFunction( NULL ),
	  mpAssertionFailureFunctionContext( NULL ),
	  mpTraceFunction( NULL ),
	  mpTraceFunctionContext( NULL ),
	  mnTrimThreshold( 0 ),
	  mnTopPad( 0 ),
	  mpInitialTopChunk( NULL ),
	  mnPageSize( 4096 ),
	  mnMMapPageSize( 4096 ),
	  mnNewCoreSize( PPM_NEW_CORE_SIZE_DEFAULT ),
	  mnCoreIncrementSize( PPM_CORE_INCREMENT_SIZE_DEFAULT ),
	  mbTraceInternalMemory( false ),
	  mpMutex( NULL ),
	  mpMutexData(),
	  mnFillFree( 0xdd ),
	  mnFillDelayedFree( 0xde ),
	  mnFillNew( 0xcd ),
	  mnFillGuard( 0xab ),
	  mnFillUnusedCore( 0xfe ),
	  mpName( NULL ),
	  mNotifyInitState( kNotifyInitStateInit )
{
	mpAssertionFailureFunction = AssertionFailureFunctionDefault;
	mpAssertionFailureFunctionContext = this;
	mpTraceFunction = TraceFunctionDefault;
	mpTraceFunctionContext = this;

	Init( pInitialCore, nInitialCoreSize, bShouldFreeInitialCore, bShouldTrimInitialCore, pInitialCoreFreeFunction, pInitialCoreFreeFunctionContext );
}

EA::Allocator::GeneralAllocator::~GeneralAllocator()
{
	Shutdown();
}

bool EA::Allocator::GeneralAllocator::Init( void *pInitialCore, size_t nInitialCoreSize, bool bShouldFreeInitialCore, bool bShouldTrimInitialCore, CoreFreeFunction pInitialCoreFreeFunction, void *pInitialCoreFreeFunctionContext )
{
	if ( !mbInitialized )
	{
		mbInitialized = true;

		SetOption( kOptionEnableThreadSafety, 1 );

		PPMAutoMutex autoMutex( mpMutex );

		mnMaxFastBinChunkSize = kFastBinDefaultMaxDataSize;
		memset( mpFastBinArray, 0, sizeof( mpFastBinArray ) );
		memset( mpBinArray, 0, sizeof( mpBinArray ) );

		for ( int i = 1; i < kBinCount; i++ )
		{
			Chunk *const pBin = GetBin( i );
			pBin->mpPrevChunk = pBin;
			pBin->mpNextChunk = pBin;
		}

		memset( mBinBitmap, 0, sizeof( mBinBitmap ) );
		mpTopChunk = GetInitialTopChunk();
		mpLastRemainderChunk = NULL;

		memset( &mHeadCoreBlock, 0, sizeof( mHeadCoreBlock ) );
		mHeadCoreBlock.mpNextCoreBlock = mHeadCoreBlock.mpPrevCoreBlock = &mHeadCoreBlock;

		mpHighFence = NULL;
		mbHighFenceInternallyDisabled = false;

		SetMaxFastBinDataSize( kFastBinDefaultMaxDataSize );

		mnMMapCount = 0;
		mnMMapMallocTotal = 0;
		mnMMapMaxAllowed = kDefaultMMapMaxCount;
		mnMMapThreshold = kDefaultMMapThreshold;
		mbMMapTopDown = false;

		memset( &mHeadMMapChunk, 0, sizeof( mHeadMMapChunk ) );
		mHeadMMapChunk.mpNextChunk = mHeadMMapChunk.mpPrevChunk = &mHeadMMapChunk;

		mnTrimThreshold = kDefaultTrimThreshold;
		mnTopPad = kDefaultTopPad;
		mpInitialTopChunk = (char *)mpTopChunk;
		mnPageSize = GetPageSize();
	}

	if ( pInitialCore || nInitialCoreSize )
		AddCore( pInitialCore, nInitialCoreSize, bShouldFreeInitialCore, bShouldTrimInitialCore, pInitialCoreFreeFunction, pInitialCoreFreeFunctionContext );

	if ( mNotifyInitState == kNotifyInitStateInit )
	{
		mNotifyInitState = kNotifyInitStateShutdown;

		for ( volatile InitCallbackNode *pNode = mpInitCallbackNode; pNode; pNode = pNode->mpNext )
			pNode->mpInitCallbackFunction( this, true, pNode->mpContext );
	}

	return true;
}

#pragma optimize( "", off )

bool EA::Allocator::GeneralAllocator::Shutdown()
{
	if ( mNotifyInitState == kNotifyInitStateShutdown )
	{
		mNotifyInitState = kNotifyInitStateInit;

		for ( volatile InitCallbackNode *pNode = mpInitCallbackNode; pNode; pNode = pNode->mpNext )
			pNode->mpInitCallbackFunction( this, false, pNode->mpContext );
	}

	if ( mpMutex )
		PPMMutexLock( mpMutex );

	if ( mbInitialized )
	{
		mbInitialized = false;

		if ( GetFastBinChunksExist() )
			ClearFastBins();

		while ( mHeadMMapChunk.mpNextChunk != &mHeadMMapChunk )
		{
			Chunk *const pChunk = GetMMapChunkFromMMapListChunk( mHeadMMapChunk.mpNextChunk );
			FreeInternal( GetDataPtrFromChunkPtr( pChunk ) );
		}

		while ( mHeadCoreBlock.mpNextCoreBlock != &mHeadCoreBlock )
		{
			CoreBlock *const pCoreBlock = mHeadCoreBlock.mpNextCoreBlock;
			UnlinkCoreBlock( pCoreBlock );
			FreeCore( pCoreBlock, true );
		}

		mpTopChunk = GetInitialTopChunk();
		mpHighFence = NULL;
		mbHighFenceInternallyDisabled = false;
	}

	if ( mpMutex )
	{
		int nMutexLockCount;
		void *const pMutex = mpMutex;
		mpMutex = NULL;
		PPMMutexUnlock( pMutex );
		PPMMutexDestroy( pMutex );
	}

	return true;
}

#pragma optimize( "", on )

void EA::Allocator::GeneralAllocator::SetOption( int option, int nValue )
{
	switch ( option )
	{
		case kOptionEnableThreadSafety:
			if ( nValue )
			{
				if ( !mpMutex )
					mpMutex = PPMMutexCreate( mpMutexData );
			}
			else if ( mpMutex )
			{
				PPMMutexLock( mpMutex );
				void *const pMutex = mpMutex;
				mpMutex = NULL;
				PPMMutexUnlock( pMutex );
				PPMMutexDestroy( pMutex );
			}
			break;

		case kOptionEnableHighAllocation:
		{
			PPMAutoMutex autoMutex( mpMutex );

			if ( nValue )
			{
				if ( !mbHighFenceInternallyDisabled )
				{
					if ( !mpHighFence )
						mpHighFence = (void *)1;
					AdjustHighFence();
				}
			}
			else
				mpHighFence = NULL;
			break;
		}

		case kOptionEnableSystemAlloc:
			mbSystemAllocEnabled = ( nValue != 0 );
			break;

		case kOptionNewCoreSize:
			if ( nValue == 0 )
				mnNewCoreSize = PPM_NEW_CORE_SIZE_DEFAULT;
			else
			{
				mnNewCoreSize = ( (size_type)nValue > mnPageSize ) ? (size_type)nValue : mnPageSize;
				mnNewCoreSize = AlignUp( mnNewCoreSize, mnPageSize );
			}
			break;

		case kOptionCoreIncrementSize:
			if ( nValue == 0 )
				mnCoreIncrementSize = PPM_CORE_INCREMENT_SIZE_DEFAULT;
			else
			{
				mnCoreIncrementSize = ( (size_type)nValue > mnPageSize ) ? (size_type)nValue : mnPageSize;
				mnCoreIncrementSize = AlignUp( mnCoreIncrementSize, mnPageSize );
				if ( mnCoreIncrementSize > mnNewCoreSize )
					mnCoreIncrementSize = mnNewCoreSize;
			}
			break;

		case kOptionMaxFastBinRequestSize:
		{
			PPMAutoMutex autoMutex( mpMutex );
			ClearFastBins();
			SetMaxFastBinDataSize( (size_type)nValue );
			break;
		}

		case kOptionTrimThreshold:
			mnTrimThreshold = (size_type)nValue;
			break;

		case kOptionTopPad:
			mnTopPad = (size_type)nValue;
			break;

		case kOptionMMapThreshold:
			mnMMapThreshold = (size_type)nValue;
			break;

		case kOptionMMapMaxAllowed:
			mnMMapMaxAllowed = nValue;
			break;

		case kOptionMMapTopDown:
			mbMMapTopDown = ( nValue != 0 );
			break;

		case kOptionTraceInternalMemory:
			mbTraceInternalMemory = ( nValue != 0 );
			break;

		case kOptionMaxMallocFailureCount:
			mnMaxMallocFailureCount = (size_type)nValue;
			break;
	}
}

int EA::Allocator::GeneralAllocator::GetLargeBinIndexFromChunkSize( size_type nSize )
{
	return ( ( nSize >> 6 ) <= 32 ) ? 56 + (int)( nSize >> 6 ) :
	       ( ( nSize >> 9 ) <= 20 ) ? 91 + (int)( nSize >> 9 ) :
	       ( ( nSize >> 12 ) <= 10 ) ? 110 + (int)( nSize >> 12 ) :
	       ( ( nSize >> 15 ) <= 4 ) ? 119 + (int)( nSize >> 15 ) :
	       ( ( nSize >> 18 ) <= 2 ) ? 124 + (int)( nSize >> 18 ) : 126;
}

bool EA::Allocator::GeneralAllocator::GetChunkIsFenceChunk( const Chunk *pChunk ) const
{
	const size_type nChunkSize = GetChunkSize( pChunk );

	if ( nChunkSize < kMinChunkSize )
	{
		const CoreBlock *const pCoreBlock = FindCoreBlockForAddress( pChunk );

		if ( pCoreBlock && ( pChunk >= GetFenceChunk( pCoreBlock ) ) )
			return true;
	}

	return false;
}

void EA::Allocator::GeneralAllocator::AdjustHighFence()
{
	if ( !mbHighFenceInternallyDisabled )
		mpHighFence = (char *)mpTopChunk + ( GetChunkSize( mpTopChunk ) / 2 );
}

void EA::Allocator::GeneralAllocator::SetNewTopChunk( Chunk *pChunk, bool bFreeOldTopChunk )
{
	Chunk *const pOldTopChunk = mpTopChunk;

	mpTopChunk = pChunk;
	mpTopChunk->mpPrevChunk = mpTopChunk->mpNextChunk = mpTopChunk;

	if ( ( pOldTopChunk != GetInitialTopChunk() ) && bFreeOldTopChunk )
	{
		Chunk *const pBin = GetUnsortedBin();
		Chunk *const pNextChunk = pBin->mpNextChunk;

		pOldTopChunk->mpPrevChunk = pBin;
		pOldTopChunk->mpNextChunk = pNextChunk;
		pBin->mpNextChunk = pOldTopChunk;
		pNextChunk->mpPrevChunk = pOldTopChunk;
	}

	AdjustHighFence();
}

void EA::Allocator::GeneralAllocator::AdjustTopChunk( Chunk *pChunk, size_type nChunkSize )
{
	Chunk *const pNextChunk = GetChunkAtOffset( pChunk, nChunkSize );

	pChunk->mpNextChunk = pChunk;
	pChunk->mpPrevChunk = pChunk;
	pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
	pNextChunk->mnPriorSize = nChunkSize;

	AdjustHighFence();
}

bool EA::Allocator::GeneralAllocator::ChunkMatchesLowHigh( int bHigh, const Chunk *pChunk, size_type nChunkSize ) const
{
	if ( mpHighFence )
	{
		if ( bHigh )
			return ( (char *)pChunk + nChunkSize ) >= mpHighFence;
		else
			return pChunk < mpHighFence;
	}

	return true;
}

void EA::Allocator::GeneralAllocator::SetFencepostAfterChunk( const Chunk *pChunk, size_type nChunkSize )
{
	Chunk *pFenceChunk = GetChunkAtOffset( pChunk, nChunkSize );

	pFenceChunk->mnPriorSize = nChunkSize;
	pFenceChunk->mnSize = kFenceChunkSize;

	pFenceChunk = GetChunkAtOffset( pFenceChunk, kFenceChunkSize );
	pFenceChunk->mnPriorSize = kFenceChunkSize;
	pFenceChunk->mnSize = kFenceChunkSize | kChunkFlagPrevInUse;
}

void EA::Allocator::GeneralAllocator::AddDoubleFencepost( Chunk *pChunk, int nPrevChunkFlags )
{
	size_type nChunkSize = GetChunkSize( pChunk );

	nChunkSize = ( nChunkSize - kDoubleFenceChunkSize ) & ~kMinAlignmentMask;
	SetChunkSizePreserveFlags( pChunk, nChunkSize );

	Chunk *pFenceChunk = GetChunkAtOffset( pChunk, nChunkSize );
	pFenceChunk->mnPriorSize = nChunkSize;
	pFenceChunk->mnSize = nPrevChunkFlags | kFenceChunkSize;

	pFenceChunk = GetChunkAtOffset( pChunk, nChunkSize + kFenceChunkSize );
	pFenceChunk->mnPriorSize = kFenceChunkSize;
	pFenceChunk->mnSize = kFenceChunkSize | kChunkFlagPrevInUse;
}

EA::Allocator::GeneralAllocator::Chunk *EA::Allocator::GeneralAllocator::MakeChunkFromCore( void *pCore, size_t nCoreSize, int nFlags )
{
	Chunk *const pChunk = (Chunk *)pCore;

	pChunk->mnPriorSize = 0;
	pChunk->mnSize = nCoreSize | nFlags;
	AddDoubleFencepost( pChunk, 0 );

	return pChunk;
}

void EA::Allocator::GeneralAllocator::AssertionFailureFunctionDefault( const AssertionFailureInfo *pInfo, void *pContext )
{
	TraceFunctionDefault( pInfo->mpDescription, pContext );
	TraceFunctionDefault( "\n", pContext );
	PPM_DebugBreak();
}

void EA::Allocator::GeneralAllocator::InsertChunkInBin( Chunk *pChunk, size_type nChunkSize, bool bUnlink )
{
	int nBinIndex;
	Chunk *pPrevChunk;
	Chunk *pNextChunk;

	if ( bUnlink )
	{
		pPrevChunk = pChunk->mpPrevChunk;
		Chunk *const pUnsortedBin = GetUnsortedBin();
		pUnsortedBin->mpPrevChunk = pPrevChunk;
		pPrevChunk->mpNextChunk = pUnsortedBin;
	}

	if ( SizeIsWithinSmallBinRange( nChunkSize ) )
	{
		nBinIndex = GetSmallBinIndexFromChunkSize( nChunkSize );
		pPrevChunk = GetBin( nBinIndex );
		pNextChunk = pPrevChunk->mpNextChunk;
	}
	else
	{
		nBinIndex = GetLargeBinIndexFromChunkSize( nChunkSize );
		pPrevChunk = GetBin( nBinIndex );
		pNextChunk = pPrevChunk->mpNextChunk;

		if ( pPrevChunk != pNextChunk )
		{
			if ( nChunkSize < pPrevChunk->mpPrevChunk->mnSize )
			{
				pNextChunk = pPrevChunk;
				pPrevChunk = pPrevChunk->mpPrevChunk;
			}
			else if ( nChunkSize >= kMinSortedBinChunkSize )
			{
				while ( nChunkSize < GetChunkSize( pNextChunk ) )
					pNextChunk = pNextChunk->mpNextChunk;
				pPrevChunk = pNextChunk->mpPrevChunk;
			}
		}
	}

	MarkBinBitmapBit( nBinIndex );
	pChunk->mpPrevChunk = pPrevChunk;
	pChunk->mpNextChunk = pNextChunk;
	pNextChunk->mpPrevChunk = pChunk;
	pPrevChunk->mpNextChunk = pChunk;
}

__forceinline void *EA::Allocator::GeneralAllocator::AllocateChunk( Chunk *pChunk, size_type nChunkSize, size_type nRequiredSize )
{
	UnlinkChunk( pChunk );
	const size_type nRemainderChunkSize = nChunkSize - nRequiredSize;

	if ( nRemainderChunkSize < kMinChunkSize )
		SetChunkInUseOffset( pChunk, nChunkSize );
	else
	{
		Chunk *const pRemainder = GetChunkAtOffset( pChunk, nRequiredSize );
		Chunk *const pUnsortedBin = GetUnsortedBin();
		LinkChunk( pRemainder, pUnsortedBin, pUnsortedBin->mpNextChunk );

		if ( SizeIsWithinSmallBinRange( nRequiredSize ) )
			mpLastRemainderChunk = pRemainder;

		pChunk->mnSize = nRequiredSize | kChunkFlagPrevInUse;
		pRemainder->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
		SetNextChunkPrevSize( pRemainder, nRemainderChunkSize );
	}

	return GetDataPtrFromChunkPtr( pChunk );
}

void *EA::Allocator::GeneralAllocator::Malloc( size_t nSize, int nAllocationFlags )
{
	void *pReturnValue;

	{
		PPMAutoMutex autoMutex( mpMutex );
		pReturnValue = MallocInternal( nSize, nAllocationFlags );
	}

	return pReturnValue;
}

void *EA::Allocator::GeneralAllocator::MallocInternal( size_t nSize, int nAllocationFlags )
{
	size_type nNormalizedSize;
	int nBinIndex = 0;
	Chunk *pBin;
	Chunk *pPrevChunk;
	size_type nMallocFailureCount = 0;
	void *pReturnValue = NULL;
	Chunk *pCurrentChunk;
	Chunk *pRemainder;
	size_type nFoundSize;
	size_type nRemainderChunkSize;
	unsigned int nBitmapWord;
	unsigned int nBitMask;
	unsigned int nBinMapWord;

	if ( nAllocationFlags & kAllocationFlagMMap )
		return MMapMalloc( nSize );

TryAgain:
	nNormalizedSize = GetChunkSizeFromDataSize( nSize );

	const int bHigh = nAllocationFlags & kAllocationFlagHigh;
	const int bUseTop = nAllocationFlags & kAllocationFlagUseTop;

	if ( !bUseTop )
	{
		if ( ( nNormalizedSize <= mnMaxFastBinChunkSize ) && !bHigh )
		{
			Chunk **const ppFastBin = &mpFastBinArray[GetFastBinIndexFromChunkSize( nNormalizedSize )];

			if ( ( pCurrentChunk = *ppFastBin ) != NULL )
			{
				pCurrentChunk->mnSize &= ~( kChunkFlagFastBin | kChunkFlagInternal );
				*ppFastBin = pCurrentChunk->mpNextChunk;
				pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
				return pReturnValue;
			}
		}

		if ( SizeIsWithinSmallBinRange( nNormalizedSize ) )
		{
			nBinIndex = GetSmallBinIndexFromChunkSize( nNormalizedSize );
			pBin = GetBin( nBinIndex );

			if ( ( ( pCurrentChunk = GetLastChunkInBin( pBin ) ) != pBin ) && ChunkMatchesLowHigh( bHigh, pCurrentChunk, nNormalizedSize ) )
			{
				SetChunkInUseOffset( pCurrentChunk, nNormalizedSize );
				UnlinkChunk( pCurrentChunk );
				pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
				return pReturnValue;
			}
		}
		else
		{
			nBinIndex = GetLargeBinIndexFromChunkSize( nNormalizedSize );

			if ( GetFastBinChunksExist() )
				ClearFastBins();
		}
	}

	for ( ;; )
	{
		if ( !bUseTop )
		{
			Chunk *const pUnsortedBin = GetUnsortedBin();

			while ( ( pCurrentChunk = GetLastChunkInBin( pUnsortedBin ) ) != pUnsortedBin )
			{
				nFoundSize = GetChunkSize( pCurrentChunk );
				pPrevChunk = pCurrentChunk->mpPrevChunk;

				const bool bMatchesLowHigh = ChunkMatchesLowHigh( bHigh, pCurrentChunk, nFoundSize );

				if ( SizeIsWithinSmallBinRange( nNormalizedSize ) && ( pCurrentChunk == mpLastRemainderChunk ) && ( pPrevChunk == pUnsortedBin ) && ( nFoundSize > ( nNormalizedSize + kMinChunkSize ) ) && bMatchesLowHigh )
				{
					return AllocateChunk( pCurrentChunk, nFoundSize, nNormalizedSize );
				}

				pUnsortedBin->mpPrevChunk = pPrevChunk;
				pPrevChunk->mpNextChunk = pUnsortedBin;

				if ( ( nFoundSize == nNormalizedSize ) && bMatchesLowHigh )
				{
					SetChunkInUseOffset( pCurrentChunk, nFoundSize );
					pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
					return pReturnValue;
				}

				InsertChunkInBin( pCurrentChunk, nFoundSize, false );
			}

			if ( !SizeIsWithinSmallBinRange( nNormalizedSize ) )
			{
				pBin = GetBin( nBinIndex );

				for ( pCurrentChunk = GetLastChunkInBin( pBin ); pCurrentChunk != pBin; pCurrentChunk = pCurrentChunk->mpPrevChunk )
				{
					nFoundSize = GetChunkSize( pCurrentChunk );

					if ( nFoundSize >= nNormalizedSize )
					{
						if ( !ChunkMatchesLowHigh( bHigh, pCurrentChunk, nFoundSize ) )
							continue;

						return AllocateChunk( pCurrentChunk, nFoundSize, nNormalizedSize );
					}
				}
			}

			++nBinIndex;
			pBin = GetBin( nBinIndex );
			nBitmapWord = GetBinBitmapWordFromBinIndex( nBinIndex );
			nBinMapWord = mBinBitmap[nBitmapWord];
			nBitMask = GetBinBitmapBitFromBinIndex( nBinIndex );

			for ( ;; )
			{
				if ( ( nBitMask > nBinMapWord ) || ( nBitMask == 0 ) )
				{
					do
					{
						if ( ++nBitmapWord >= kBinBitmapWordCount )
							goto UseTop;
					} while ( ( nBinMapWord = mBinBitmap[nBitmapWord] ) == 0 );

					pBin = GetBin( nBitmapWord << kBinBitmapShift );
					nBitMask = 1;
				}

				while ( ( nBitMask & nBinMapWord ) == 0 )
				{
					pBin = GetNextBin( pBin );
					nBitMask <<= 1;
				}

				pCurrentChunk = GetLastChunkInBin( pBin );

				if ( pCurrentChunk == pBin )
				{
					mBinBitmap[nBitmapWord] = nBinMapWord &= ~nBitMask;
					pBin = GetNextBin( pBin );
					nBitMask <<= 1;
				}
				else
				{
					nFoundSize = GetChunkSize( pCurrentChunk );

					while ( ( pCurrentChunk != pBin ) && !ChunkMatchesLowHigh( bHigh, pCurrentChunk, nFoundSize ) )
					{
						pCurrentChunk = pCurrentChunk->mpPrevChunk;
						nFoundSize = GetChunkSize( pCurrentChunk );
					}

					if ( pCurrentChunk == pBin )
					{
						pBin = GetNextBin( pBin );
						nBitMask <<= 1;
						continue;
					}

					return AllocateChunk( pCurrentChunk, nFoundSize, nNormalizedSize );
				}
			}
		}

	UseTop:
		pCurrentChunk = mpTopChunk;
		nFoundSize = GetChunkSize( mpTopChunk );

		if ( nFoundSize >= ( nNormalizedSize + kMinChunkSize ) )
		{
			if ( bHigh )
			{
				pRemainder = mpTopChunk;
				pCurrentChunk = (Chunk *)( (char *)pRemainder + nFoundSize - nNormalizedSize );

				if ( GetIsAligned( pCurrentChunk, kMinAlignment ) )
					nRemainderChunkSize = nFoundSize - nNormalizedSize;
				else
				{
					pCurrentChunk = (Chunk *)( (size_t)pCurrentChunk & ~kMinAlignmentMask );
					nRemainderChunkSize = (size_type)( (char *)pCurrentChunk - (char *)pRemainder );
					nNormalizedSize = nFoundSize - nRemainderChunkSize;
				}

				pCurrentChunk->mnSize = nNormalizedSize;
				Chunk *const pFenceChunk = GetChunkAtOffset( pCurrentChunk, nNormalizedSize );
				pFenceChunk->mnPriorSize = nNormalizedSize;
				pFenceChunk->mnSize |= kChunkFlagPrevInUse;
			}
			else
			{
				nRemainderChunkSize = nFoundSize - nNormalizedSize;
				pCurrentChunk->mnSize = nNormalizedSize | kChunkFlagPrevInUse;
				pRemainder = GetChunkAtOffset( pCurrentChunk, nNormalizedSize );
				pRemainder->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
			}

			mpTopChunk = pRemainder;
			AdjustTopChunk( mpTopChunk, nRemainderChunkSize );
			pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
			return pReturnValue;
		}
		else if ( GetFastBinChunksExist() )
		{
			ClearFastBins();
			nBinIndex = GetSmallBinIndexFromChunkSize( nNormalizedSize );
		}
		else
		{
			if ( bUseTop )
			{
				nAllocationFlags &= ~kAllocationFlagUseTop;
				goto TryAgain;
			}

			if ( mbSystemAllocEnabled && ( nNormalizedSize >= mnMMapThreshold ) && ( mnMMapCount < mnMMapMaxAllowed ) )
			{
				pReturnValue = MMapMalloc( nSize );

				if ( pReturnValue )
					return pReturnValue;
			}

			if ( !( nAllocationFlags & kAllocationFlagRetry ) && !mbHighFenceInternallyDisabled )
			{
				nAllocationFlags |= kAllocationFlagRetry;

				if ( bHigh )
					return MallocInternal( nSize, nAllocationFlags & ~( kAllocationFlagHigh | kAllocationFlagEndFit ) );
				else
					return MallocInternal( nSize, nAllocationFlags | kAllocationFlagHigh );
			}

			if ( mbSystemAllocEnabled )
			{
				pCurrentChunk = ExtendCoreInternal( nNormalizedSize );

				if ( pCurrentChunk )
				{
					SetChunkIsInUse( pCurrentChunk );
					pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
				}
			}

			break;
		}
	}

	if ( !pReturnValue && mpMallocFailureFunction && ( ++nMallocFailureCount < mnMaxMallocFailureCount ) )
	{
		int nLockCount = 0;

		if ( mpMutex )
		{
			nLockCount = PPMMutexGetLockCount( mpMutex );
			for ( int i = 0; i < nLockCount; i++ )
				PPMMutexUnlock( mpMutex );
		}

		const bool bShouldRetry = mpMallocFailureFunction( this, nSize, nSize + 64, mpMallocFailureFunctionContext );

		if ( mpMutex )
		{
			for ( int i = 0; i < nLockCount; i++ )
				PPMMutexLock( mpMutex );
		}

		if ( bShouldRetry )
			goto TryAgain;
	}

	return pReturnValue;
}

void EA::Allocator::GeneralAllocator::Free( void *p )
{
	PPMAutoMutex autoMutex( mpMutex );
	FreeInternal( p );
}

void EA::Allocator::GeneralAllocator::FreeInternal( void *p )
{
	Chunk **ppFastBin;
	Chunk *pNextChunk;
	size_type nNextChunkSize;
	size_type nPrevChunkSize;
	Chunk *pUnsortedBin;
	Chunk *pChunk;
	size_type nChunkSize;

	if ( p )
	{
		pChunk = GetChunkPtrFromDataPtr( p );
		nChunkSize = GetChunkSize( pChunk );

		if ( ( nChunkSize <= mnMaxFastBinChunkSize ) && ChunkMatchesLowHigh( 0, pChunk, nChunkSize ) )
		{
			SetFastBinChunksExist( true );

			ppFastBin = &mpFastBinArray[GetFastBinIndexFromChunkSize( nChunkSize )];
			pChunk->mpNextChunk = *ppFastBin;
			pChunk->mnSize |= ( kChunkFlagFastBin | kChunkFlagInternal );
			*ppFastBin = pChunk;
		}
		else if ( !GetChunkIsMMapped( pChunk ) )
		{
			pNextChunk = GetChunkAtOffset( pChunk, nChunkSize );
			nNextChunkSize = GetChunkSize( pNextChunk );

			if ( !GetPrevChunkIsInUse( pChunk ) )
			{
				nPrevChunkSize = pChunk->mnPriorSize;
				nChunkSize += nPrevChunkSize;
				pChunk = GetChunkAtOffset( pChunk, -(int)nPrevChunkSize );
				pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
				pNextChunk->mnPriorSize = nChunkSize;
				UnlinkChunk( pChunk );
			}

			if ( GetChunkInUseOffset( pNextChunk, nNextChunkSize ) )
			{
				ClearChunkInUseOffset( pNextChunk, 0 );
				pNextChunk->mnPriorSize = nChunkSize;
			}
			else
			{
				UnlinkChunk( pNextChunk );
				nChunkSize += nNextChunkSize;
				pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
				SetNextChunkPrevSize( pChunk, nChunkSize );
			}

			if ( ( pChunk != mpTopChunk ) && ( pNextChunk != mpTopChunk ) )
			{
				// SDK bug: neither the constructor nor Init sets mbUseUnsortedBin.
				if ( mbUseUnsortedBin )
				{
					pUnsortedBin = GetUnsortedBin();
					LinkChunk( pChunk, pUnsortedBin, pUnsortedBin->mpNextChunk );
				}
				else
					InsertChunkInBin( pChunk, nChunkSize, false );
			}
			else
			{
				mpTopChunk = pChunk;
				AdjustTopChunk( mpTopChunk, nChunkSize );
			}

			if ( nChunkSize >= kFastBinConsolidationThreshold )
			{
				const Chunk *const pFenceChunk = GetChunkAtOffset( pChunk, nChunkSize );

				if ( GetChunkIsFenceChunk( pFenceChunk ) && ( nChunkSize >= mnTrimThreshold ) )
					TrimCore( mnTopPad );
			}
		}
		else
		{
			char *const pMMapMemory = (char *)pChunk - pChunk->mnPriorSize;
			const size_type nMMapSize = pChunk->mnPriorSize + nChunkSize + sizeof( Chunk );
			Chunk *const pListChunk = GetChunkAtOffset( pChunk, nChunkSize );

			UnlinkChunk( pListChunk );
			mnMMapMallocTotal -= nMMapSize;
			mnMMapCount--;
			MMapFreeInternal( pMMapMemory, nMMapSize );
		}
	}
}

void *EA::Allocator::GeneralAllocator::MallocAligned( size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags )
{
	void *pReturnValue;

	{
		PPMAutoMutex autoMutex( mpMutex );
		pReturnValue = MallocAlignedInternal( nSize, nAlignment, nAlignmentOffset, nAllocationFlags );
	}

	return pReturnValue;
}

void *EA::Allocator::GeneralAllocator::MallocAlignedInternal( size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags )
{
	void *pReturnValue;
	size_type nRequiredSize;
	size_type nChunkSize;
	char *pData;
	Chunk *pRemainder;
	size_type nRemainderChunkSize;
	Chunk *pChunk;
	Chunk *pNewChunk;
	size_type nLeadingSize;

	if ( ( nAlignment <= kMinAlignment ) && ( nAlignmentOffset == 0 ) && !( nAllocationFlags & kAllocationFlagForceAlignment ) )
	{
		pReturnValue = MallocInternal( nSize, nAllocationFlags );
		return pReturnValue;
	}

	if ( nAlignment < kMinChunkSize )
		nAlignment = kMinChunkSize;

	if ( nAlignment & ( nAlignment - 1 ) )
	{
		nAlignment--;
		nAlignment |= nAlignment >> 1;
		nAlignment |= nAlignment >> 2;
		nAlignment |= nAlignment >> 4;
		nAlignment |= nAlignment >> 8;
		nAlignment |= nAlignment >> 16;
		nAlignment++;
	}

	if ( nAlignmentOffset % kMinAlignment )
		nAlignmentOffset = AlignUp( nAlignmentOffset, kMinAlignment );

	nRequiredSize = GetChunkSizeFromDataSize( nSize );

	const int bHigh = nAllocationFlags & kAllocationFlagHigh;

	if ( ( nAllocationFlags & kAllocationFlagBestFit ) && ( nAllocationFlags & kAllocationFlagEndFit ) )
	{
		Chunk *pLow = NULL;
		Chunk *pLowAligned = NULL;
		Chunk *pHigh = NULL;
		Chunk *pHighAligned = NULL;
		const int nFirstBin = GetBinIndexFromChunkSize( nRequiredSize );
		const size_type nHighReserve = 20 * 1024 * 1024;

		for ( int i = 0; i < kBinCount; i++ )
		{
			Chunk *pBin;

			if ( i == 0 )
			{
				pBin = GetUnsortedBin();
				i = nFirstBin - 1;
			}
			else
				pBin = GetBin( i );

			for ( pChunk = pBin->mpNextChunk; pChunk != pBin; pChunk = pChunk->mpNextChunk )
			{
				if ( GetChunkSize( pChunk ) >= nRequiredSize )
				{
					Chunk *pEnd;
					Chunk *const pStart = GetAlignedChunk( pChunk, nRequiredSize, nAlignment, nAlignmentOffset, &pEnd );

					if ( pStart )
					{
						if ( ( (char *)pChunk < (char *)mpTopChunk - nHighReserve ) && ( !pLow || pChunk < pLow ) )
						{
							pLow = pChunk;
							pLowAligned = pStart;
						}

						if ( ( pChunk >= mpTopChunk ) && ( pChunk > pHigh ) )
						{
							pHigh = pChunk;
							pHighAligned = pEnd;
						}
					}
				}
			}
		}

		if ( pHigh && bHigh )
			return GetDataPtrFromChunkPtr( SplitAlignedChunk( pHigh, GetChunkSize( pHigh ), pHighAligned, nRequiredSize ) );

		nChunkSize = GetChunkSize( mpTopChunk );
		if ( nChunkSize > nHighReserve )
			nAllocationFlags &= ~kAllocationFlagUseLow;

		if ( pLow && ( !bHigh || ( nAllocationFlags & kAllocationFlagUseLow ) ) )
			return GetDataPtrFromChunkPtr( SplitAlignedChunk( pLow, GetChunkSize( pLow ), pLowAligned, nRequiredSize ) );

		const bool bCanUseTopChunk = ( nAllocationFlags & kAllocationFlagUseLow ) == 0;
		if ( bCanUseTopChunk && ( nChunkSize >= nRequiredSize + nAlignment + nAlignmentOffset + kMinChunkSize ) && ( nAllocationFlags & kAllocationFlagHigh ) )
		{
			pRemainder = mpTopChunk;
			const size_t nEnd = (size_t)GetDataPtrFromChunkPtr( pRemainder ) + GetChunkSize( pRemainder ) - nRequiredSize + nAlignmentOffset;
			pChunk = GetChunkPtrFromDataPtr( (void *)( ( nEnd & -(int)nAlignment ) - nAlignmentOffset ) );
			nRemainderChunkSize = (size_type)( (char *)pChunk - (char *)pRemainder );
			nRequiredSize = nChunkSize - nRemainderChunkSize;
			pChunk->mnSize = nRequiredSize;
			Chunk *const pFenceChunk = GetChunkAtOffset( pChunk, nRequiredSize );
			pFenceChunk->mnPriorSize = nRequiredSize;
			pFenceChunk->mnSize |= kChunkFlagPrevInUse;
			mpTopChunk = pRemainder;
			AdjustTopChunk( mpTopChunk, nRemainderChunkSize );
			return GetDataPtrFromChunkPtr( pChunk );
		}
	}

	pData = (char *)MallocInternal( nRequiredSize + nAlignment + nAlignmentOffset + kMinChunkSize, nAllocationFlags );

	if ( pData )
	{
		pChunk = GetChunkPtrFromDataPtr( pData );

		if ( (size_t)( pData + nAlignmentOffset ) % nAlignment )
		{
			const size_t nAlignedAddress = (size_t)( pData + nAlignmentOffset + nAlignment - 1 ) & -(int)nAlignment;
			char *const pAlignedData = (char *)nAlignedAddress;
			char *pAlignedChunk = (char *)GetChunkPtrFromDataPtr( pAlignedData ) - nAlignmentOffset;

			if ( (size_type)( pAlignedChunk - (char *)pChunk ) < kMinChunkSize )
				pAlignedChunk += nAlignment;

			pNewChunk = (Chunk *)pAlignedChunk;
			nLeadingSize = (size_type)( pAlignedChunk - (char *)pChunk );
			nChunkSize = GetChunkSize( pChunk ) - nLeadingSize;

			if ( GetChunkIsMMapped( pChunk ) )
			{
				pNewChunk->mnPriorSize = pChunk->mnPriorSize + nLeadingSize;
				pNewChunk->mnSize = nChunkSize | kChunkFlagMMapped;
				SetNextChunkPrevSize( pNewChunk, nChunkSize );
				pReturnValue = GetDataPtrFromChunkPtr( pNewChunk );
				return pReturnValue;
			}
			else
			{
				pNewChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
				SetChunkInUseOffset( pNewChunk, nChunkSize );
				SetNextChunkPrevSize( pNewChunk, nChunkSize );
				SetChunkSizePreserveFlags( pChunk, nLeadingSize );
				pNewChunk->mnPriorSize = nLeadingSize;

				const HeapValidationLevel savedHeapValidationLevel = mAutoHeapValidationLevel;
				mAutoHeapValidationLevel = kHeapValidationLevelNone;
				FreeInternal( GetDataPtrFromChunkPtr( pChunk ) );
				mAutoHeapValidationLevel = savedHeapValidationLevel;

				pChunk = pNewChunk;
			}
		}

		if ( !GetChunkIsMMapped( pChunk ) )
		{
			nChunkSize = GetChunkSize( pChunk );

			if ( nChunkSize > ( nRequiredSize + kMinChunkSize ) )
			{
				nRemainderChunkSize = nChunkSize - nRequiredSize;
				pRemainder = GetChunkAtOffset( pChunk, nRequiredSize );
				pRemainder->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
				SetChunkSizePreserveFlags( pChunk, nRequiredSize );

				Chunk *const pNextChunk = GetChunkAtOffset( pRemainder, nRemainderChunkSize );

				if ( GetChunkIsInUse( pNextChunk ) )
				{
					const HeapValidationLevel savedHeapValidationLevel = mAutoHeapValidationLevel;
					mAutoHeapValidationLevel = kHeapValidationLevelNone;
					FreeInternal( GetDataPtrFromChunkPtr( pRemainder ) );
					mAutoHeapValidationLevel = savedHeapValidationLevel;
				}
				else
				{
					const size_type nNextChunkSize = GetChunkSize( pNextChunk );

					UnlinkChunk( pNextChunk );
					nRemainderChunkSize += nNextChunkSize;
					pRemainder->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
					SetNextChunkPrevSize( pRemainder, nRemainderChunkSize );

					if ( ( pRemainder != mpTopChunk ) && ( pNextChunk != mpTopChunk ) )
					{
						Chunk *const pUnsortedBin = GetUnsortedBin();
						LinkChunk( pRemainder, pUnsortedBin, pUnsortedBin->mpNextChunk );
					}
					else
					{
						mpTopChunk = pRemainder;
						AdjustTopChunk( mpTopChunk, nRemainderChunkSize );
					}
				}
			}
		}

		pReturnValue = GetDataPtrFromChunkPtr( pChunk );
	}
	else
		pReturnValue = NULL;

	return pReturnValue;
}

void EA::Allocator::GeneralAllocator::ClearFastBins()
{
	Chunk **ppFastBin;
	Chunk *pUnsortedBinHead;
	Chunk *pFastChunk;
	Chunk *pNextFastChunk;
	Chunk *pNextChunk;
	size_type nChunkSize;
	size_type nNextChunkSize;
	size_type nPreviousSize;
	int bNextInUse;
	Chunk **ppMaxFastBin;

	if ( mnMaxFastBinChunkSize )
	{
		pUnsortedBinHead = GetUnsortedBin();
		ppMaxFastBin = &mpFastBinArray[GetFastBinIndexFromChunkSize( mnMaxFastBinChunkSize )];
		ppFastBin = &mpFastBinArray[0];

		do
		{
			if ( ( pFastChunk = *ppFastBin ) != NULL )
			{
				*ppFastBin = NULL;

				do
				{
					pNextFastChunk = pFastChunk->mpNextChunk;
					pFastChunk->mnSize &= ~( kChunkFlagFastBin | kChunkFlagInternal );
					nChunkSize = GetChunkSize( pFastChunk );
					pNextChunk = GetChunkAtOffset( pFastChunk, nChunkSize );
					nNextChunkSize = GetChunkSize( pNextChunk );

					if ( !GetPrevChunkIsInUse( pFastChunk ) )
					{
						nPreviousSize = pFastChunk->mnPriorSize;
						nChunkSize += nPreviousSize;
						pFastChunk = GetChunkAtOffset( pFastChunk, -(int)nPreviousSize );
						pFastChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
						pNextChunk->mnPriorSize = nChunkSize;
						UnlinkChunk( pFastChunk );
					}

					if ( ( bNextInUse = GetChunkInUseOffset( pNextChunk, nNextChunkSize ) ) != 0 )
					{
						ClearChunkInUseOffset( pNextChunk, 0 );
						pNextChunk->mnPriorSize = nChunkSize;
					}
					else
					{
						UnlinkChunk( pNextChunk );
						nChunkSize += nNextChunkSize;
						pFastChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
						SetNextChunkPrevSize( pFastChunk, nChunkSize );
					}

					if ( ( pFastChunk != mpTopChunk ) && ( pNextChunk != mpTopChunk ) )
						LinkChunk( pFastChunk, pUnsortedBinHead, pUnsortedBinHead->mpNextChunk );
					else
					{
						mpTopChunk = pFastChunk;
						AdjustTopChunk( mpTopChunk, nChunkSize );
					}
				}
				while ( ( pFastChunk = pNextFastChunk ) != NULL );
			}
		}
		while ( ppFastBin++ != ppMaxFastBin );

		SetFastBinChunksExist( false );
	}
	else
		Init();
}

void EA::Allocator::GeneralAllocator::LinkCoreBlock( CoreBlock *pCoreBlock, CoreBlock *pNext )
{
	pCoreBlock->mpNextCoreBlock = pNext;
	pCoreBlock->mpPrevCoreBlock = pNext->mpPrevCoreBlock;
	pNext->mpPrevCoreBlock = pCoreBlock;
	pCoreBlock->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlock;
}

void EA::Allocator::GeneralAllocator::UnlinkCoreBlock( CoreBlock *pCoreBlock )
{
	pCoreBlock->mpPrevCoreBlock->mpNextCoreBlock = pCoreBlock->mpNextCoreBlock;
	pCoreBlock->mpNextCoreBlock->mpPrevCoreBlock = pCoreBlock->mpPrevCoreBlock;
}

EA::Allocator::GeneralAllocator::CoreBlock *EA::Allocator::GeneralAllocator::FindCoreBlockForAddress( const void *pAddress ) const
{
	for ( CoreBlock *pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock; pCoreBlock = pCoreBlock->mpPrevCoreBlock )
	{
		if ( ( pAddress >= pCoreBlock ) && ( pAddress < ( (char *)pCoreBlock + pCoreBlock->mnSize ) ) )
			return pCoreBlock;
	}

	return NULL;
}

bool EA::Allocator::GeneralAllocator::AddCore( void *pCore, size_t nSize, bool bShouldFreeCore, bool bShouldTrimCore, CoreFreeFunction pCoreFreeFunction, void *pCoreFreeFunctionContext )
{
	PPMAutoMutex autoMutex( mpMutex );

	if ( pCore )
	{
		if ( nSize >= 64 )
		{
			if ( nSize % mnPageSize )
				nSize &= ~( mnPageSize - 1 );

			if ( nSize % kMinChunkSize )
				nSize = ( nSize / kMinChunkSize ) * kMinChunkSize;

			CoreBlock *const pCoreBlock = (CoreBlock *)pCore;

			pCoreBlock->mpCore = (char *)AlignUp( (size_type)( pCoreBlock + 1 ), kMinAlignment );
			pCoreBlock->mnSize = nSize;
			pCoreBlock->mnReservedSize = nSize;
			pCoreBlock->mbMMappedMemory = false;
			pCoreBlock->mbShouldFree = bShouldFreeCore;
			pCoreBlock->mbShouldFreeOnShutdown = bShouldFreeCore;
			pCoreBlock->mbShouldTrim = bShouldTrimCore;
			pCoreBlock->mpCoreFreeFunction = pCoreFreeFunction;
			pCoreBlock->mpCoreFreeFunctionContext = pCoreFreeFunctionContext;
			LinkCoreBlock( pCoreBlock, &mHeadCoreBlock );

			if ( !pCoreFreeFunction )
			{
				MEMORY_BASIC_INFORMATION mbi;

				mbi.BaseAddress = pCore;
				VirtualQuery( mbi.BaseAddress, &mbi, sizeof( mbi ) );

				if ( mbi.State == MEM_RESERVE )
					pCoreBlock->mnSize = 0;
			}

			Chunk *const pChunk = MakeChunkFromCore( pCoreBlock->mpCore, nSize - ( pCoreBlock->mpCore - (char *)pCoreBlock ), kChunkFlagPrevInUse );
			SetNewTopChunk( pChunk, mpTopChunk != GetInitialTopChunk() );
			return true;
		}
	}
	else if ( nSize > 0 )
	{
		nSize = AlignUp( nSize, mnPageSize );

		Chunk *const pChunk = AddCoreInternal( nSize, true );

		if ( pChunk )
		{
			SetNewTopChunk( pChunk, true );
			return true;
		}
	}

	return false;
}

EA::Allocator::GeneralAllocator::Chunk *EA::Allocator::GeneralAllocator::ExtendCoreInternal( size_t nMinSize )
{
	bool bIsTop = false;
	Chunk *pChunk = NULL;
	size_type nChunkSize = 0;
	size_type nSizeToCommit = 0;
	CoreBlock *pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock;

	while ( pCoreBlock != &mHeadCoreBlock )
	{
		if ( nMinSize <= ( pCoreBlock->mnReservedSize - pCoreBlock->mnSize ) )
		{
			nSizeToCommit = nMinSize;

			if ( nSizeToCommit < mnCoreIncrementSize )
				nSizeToCommit = mnCoreIncrementSize;

			if ( nSizeToCommit > ( pCoreBlock->mnReservedSize - pCoreBlock->mnSize ) )
				nSizeToCommit = pCoreBlock->mnReservedSize - pCoreBlock->mnSize;

			const void *const pResult = VirtualAlloc( (char *)pCoreBlock + pCoreBlock->mnSize, nSizeToCommit, MEM_COMMIT, PAGE_READWRITE );

			if ( pResult )
				break;

			// SDK bug: the failure path still adds nSizeToCommit to the block below.
			pCoreBlock->mnReservedSize = pCoreBlock->mnSize;

			break;
		}

		pCoreBlock = pCoreBlock->mpPrevCoreBlock;
	}

	if ( pCoreBlock != &mHeadCoreBlock )
	{
		if ( pCoreBlock->mnSize )
		{
			Chunk *const pFenceChunk = GetFenceChunk( pCoreBlock );

			if ( GetPrevChunkIsInUse( pFenceChunk ) )
			{
				pChunk = pFenceChunk;
				nChunkSize = nSizeToCommit;
				pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
			}
			else
			{
				pChunk = GetChunkAtOffset( pFenceChunk, -(int)pFenceChunk->mnPriorSize );
				UnlinkChunk( pChunk );
				nChunkSize = pFenceChunk->mnPriorSize + nSizeToCommit;
				pChunk->mnSize = nChunkSize | kChunkFlagPrevInUse;
				bIsTop = ( pChunk == mpTopChunk );
			}

			SetFencepostAfterChunk( pChunk, nChunkSize );
		}
		else
		{
			pCoreBlock->mpCore = (char *)AlignUp( (size_type)( pCoreBlock + 1 ), kMinAlignment );
			pChunk = MakeChunkFromCore( pCoreBlock->mpCore, nSizeToCommit - ( pCoreBlock->mpCore - (char *)pCoreBlock ), kChunkFlagPrevInUse );
			nChunkSize = nSizeToCommit;
			SetNewTopChunk( pChunk, true );
			bIsTop = true;
		}

		pCoreBlock->mnSize += nSizeToCommit;
	}

	if ( !pChunk )
	{
		pChunk = AddCoreInternal( nMinSize, false );

		if ( pChunk )
		{
			SetNewTopChunk( pChunk, true );
			bIsTop = true;
			nChunkSize = GetChunkSize( pChunk );
		}
	}

	if ( pChunk && ( nChunkSize > nMinSize ) )
	{
		pChunk->mnSize = nMinSize | kChunkFlagPrevInUse;

		Chunk *const pRemainder = GetChunkAtOffset( pChunk, nMinSize );
		const size_type nRemainderChunkSize = nChunkSize - nMinSize;

		pRemainder->mnPriorSize = nMinSize;
		pRemainder->mnSize = nRemainderChunkSize;
		SetNextChunkPrevSize( pRemainder, nRemainderChunkSize );

		if ( bIsTop )
			SetNewTopChunk( pRemainder, false );
		else
		{
			Chunk *const pUnsortedBin = GetUnsortedBin();
			LinkChunk( pRemainder, pUnsortedBin, pUnsortedBin->mpNextChunk );
		}
	}

	return pChunk;
}

EA::Allocator::GeneralAllocator::Chunk *EA::Allocator::GeneralAllocator::AddCoreInternal( size_t nMinSize, bool bCommitAll )
{
	int nFlags = kChunkFlagPrevInUse;

	nMinSize = AlignUp( nMinSize, mnPageSize );

	size_type nCoreSize = nMinSize;

	if ( nCoreSize < mnNewCoreSize )
		nCoreSize = AlignUp( mnNewCoreSize, mnPageSize );

	const size_type nCoreSizeSaved = nCoreSize;
	size_type nReservedSize = AlignUp( nCoreSize, 65536 );
	void *pCore = VirtualAlloc( NULL, nReservedSize, MEM_RESERVE, PAGE_READWRITE );

	if ( pCore )
	{
		nCoreSize = nMinSize;

		if ( nCoreSize < mnCoreIncrementSize )
			nCoreSize = AlignUp( mnCoreIncrementSize, mnPageSize );

		if ( ( nCoreSize > nReservedSize ) || bCommitAll )
			nCoreSize = nReservedSize;

		// SDK bug: a failed commit loses the address of the reservation.
		pCore = VirtualAlloc( pCore, nCoreSize, MEM_COMMIT, PAGE_READWRITE );
	}

	if ( !pCore )
	{
		nCoreSize = nCoreSizeSaved;
		pCore = MMapAllocInternal( nCoreSize, &nCoreSize );

		if ( pCore )
		{
			nFlags |= kChunkFlagMMapped;
			nReservedSize = nCoreSize;
		}
	}

	if ( pCore )
	{
		CoreBlock *const pCoreBlock = (CoreBlock *)pCore;

		pCoreBlock->mpCore = (char *)AlignUp( (size_type)( pCoreBlock + 1 ), kMinAlignment );
		pCoreBlock->mnSize = nCoreSize;
		pCoreBlock->mnReservedSize = nCoreSize;
		pCoreBlock->mbMMappedMemory = ( nFlags & kChunkFlagMMapped ) != 0;
		pCoreBlock->mbShouldFree = ( mHeadCoreBlock.mpNextCoreBlock != &mHeadCoreBlock );
		pCoreBlock->mbShouldFreeOnShutdown = true;
		pCoreBlock->mbShouldTrim = pCoreBlock->mbShouldFree;
		pCoreBlock->mpCoreFreeFunction = NULL;
		pCoreBlock->mpCoreFreeFunctionContext = NULL;
		LinkCoreBlock( pCoreBlock, &mHeadCoreBlock );
		pCoreBlock->mnReservedSize = nReservedSize;

		if ( !mbHighFenceInternallyDisabled && !GetCoreIsContiguous() )
		{
			mbHighFenceInternallyDisabled = true;
			mpHighFence = NULL;
		}

		Chunk *const pChunk = MakeChunkFromCore( pCoreBlock->mpCore, nCoreSize - ( pCoreBlock->mpCore - (char *)pCoreBlock ), nFlags );
		return pChunk;
	}

	return NULL;
}

bool EA::Allocator::GeneralAllocator::FreeCore( CoreBlock *pCoreBlock, bool bInShutdown )
{
	bool bReturnValue = false;

	if ( pCoreBlock->mbShouldFree || ( bInShutdown && pCoreBlock->mbShouldFreeOnShutdown ) )
	{
		if ( pCoreBlock->mpCoreFreeFunction )
		{
			pCoreBlock->mpCoreFreeFunction( this, pCoreBlock, pCoreBlock->mnReservedSize, pCoreBlock->mpCoreFreeFunctionContext );
			bReturnValue = true;
		}
		else
		{
			VirtualFree( pCoreBlock, 0, MEM_RELEASE );
			bReturnValue = true;
		}
	}

	return bReturnValue;
}

size_t EA::Allocator::GeneralAllocator::TrimCore( size_t nPadding )
{
	PPMAutoMutex autoMutex( mpMutex );
	size_t nTrimmedSize = 0;

	for ( CoreBlock *pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock; pCoreBlock = pCoreBlock->mpPrevCoreBlock )
	{
		if ( pCoreBlock->mbShouldFree )
		{
			Chunk *const pFenceChunk = GetFenceChunk( pCoreBlock );

			if ( !GetPrevChunkIsInUse( pFenceChunk ) )
			{
				Chunk *const pLastChunk = GetPrevChunk( pFenceChunk );

				if ( pCoreBlock->mbShouldTrim )
				{
					const size_type nLastChunkSize = GetChunkSize( pLastChunk );
					const size_type nMinSize = nPadding + 64;

					if ( nLastChunkSize > nMinSize )
					{
						const size_type nIncrementSize = AlignUp( mnCoreIncrementSize / 2, 65536 );
						size_type nDecommitSize = nIncrementSize;
						const size_type nTrimmableSize = nLastChunkSize - nMinSize;

						while ( ( nDecommitSize + nIncrementSize ) < nTrimmableSize )
							nDecommitSize += nIncrementSize;

						if ( nDecommitSize < nTrimmableSize )
						{
							char *const pDecommitAddress = (char *)pCoreBlock + pCoreBlock->mnSize - nDecommitSize;

							if ( VirtualFree( pDecommitAddress, nDecommitSize, MEM_DECOMMIT ) )
							{
								nTrimmedSize += nDecommitSize;
								pCoreBlock->mnSize -= nDecommitSize;

								if ( pLastChunk != mpTopChunk )
									UnlinkChunk( pLastChunk );

								SetChunkSizePreserveFlags( pLastChunk, ( nLastChunkSize - nDecommitSize ) + kDoubleFenceChunkSize );
								AddDoubleFencepost( pLastChunk, 0 );

								if ( pLastChunk != mpTopChunk )
								{
									Chunk *const pUnsortedBin = GetUnsortedBin();
									LinkChunk( pLastChunk, pUnsortedBin, pUnsortedBin->mpNextChunk );
								}
							}
						}
					}
				}
			}
		}
	}

	return nTrimmedSize;
}

void *EA::Allocator::GeneralAllocator::MMapMalloc( size_type nSize )
{
	size_type nMMapSize = GetMMapChunkSizeFromDataSize( nSize );

	if ( nMMapSize >= nSize )
	{
		char *const pMMapMemory = (char *)MMapAllocInternal( nMMapSize, &nMMapSize );

		if ( pMMapMemory )
		{
			void *pReturnValue;
			Chunk *pMMappedChunk;
			size_type nMisalignment;

			mnMMapCount++;
			mnMMapMallocTotal += nMMapSize;
			nMMapSize -= sizeof( Chunk );
			pReturnValue = pMMapMemory + kChunkInternalHeaderSize;

			if ( ( nMisalignment = (size_t)pReturnValue & kMinAlignmentMask ) != 0 )
			{
				const size_type nCorrection = kMinAlignment - nMisalignment;

				pMMappedChunk = (Chunk *)( pMMapMemory + nCorrection );
				pMMappedChunk->mnPriorSize = nCorrection;
				nMMapSize -= nCorrection;
				// SDK bug: takes the correction off a second time; VirtualAlloc's memory is always aligned, so this never runs.
				SetChunkSize( pMMappedChunk, ( nMMapSize - nCorrection ) | kChunkFlagMMapped );
			}
			else
			{
				pMMappedChunk = (Chunk *)pMMapMemory;
				pMMappedChunk->mnPriorSize = 0;
				SetChunkSize( pMMappedChunk, nMMapSize | kChunkFlagMMapped );
			}

			Chunk *const pListChunk = GetChunkAtOffset( pMMappedChunk, nMMapSize );

			pListChunk->mnPriorSize = nMMapSize;
			pListChunk->mnSize = kMinChunkSize | kChunkFlagMMapped | kChunkFlagPrevInUse;
			LinkChunk( pListChunk, &mHeadMMapChunk, mHeadMMapChunk.mpNextChunk );
			pReturnValue = GetDataPtrFromChunkPtr( pMMappedChunk );
			return pReturnValue;
		}
	}

	return NULL;
}

void *EA::Allocator::GeneralAllocator::MMapAllocInternal( size_type nSize, size_type *pSizeAllocated )
{
	int nAllocationType = MEM_RESERVE | MEM_COMMIT;

	if ( mbMMapTopDown )
		nAllocationType |= MEM_TOP_DOWN;

	void *const pMemory = VirtualAlloc( NULL, nSize, nAllocationType, PAGE_READWRITE );

	if ( pMemory && pSizeAllocated )
		*pSizeAllocated = nSize;

	return pMemory;
}

void EA::Allocator::GeneralAllocator::MMapFreeInternal( void *pAddress, size_type nSize )
{
	VirtualFree( pAddress, 0, MEM_RELEASE );
}

inline void EA::Allocator::GeneralAllocator::SetMaxFastBinDataSize( size_type nSize )
{
	const size_type nFlags = mnMaxFastBinChunkSize & kFlagFastBinChunksExist;

	if ( nSize )
	{
		if ( nSize > kFastBinMaxDataSize )
			nSize = kFastBinMaxDataSize;
		mnMaxFastBinChunkSize = GetChunkSizeFromDataSize( nSize ) | nFlags;
	}
	else
		mnMaxFastBinChunkSize = nFlags;
}

inline void EA::Allocator::GeneralAllocator::SetChunkIsInUse( Chunk *pChunk )
{
	( (Chunk *)( (char *)pChunk + ( pChunk->mnSize & kChunkSizeMask ) ) )->mnSize |= kChunkFlagPrevInUse;
}

inline void EA::Allocator::GeneralAllocator::MarkBinBitmapBit( int nBinIndex )
{
	const int nWord = GetBinBitmapWordFromBinIndex( nBinIndex );
	const int nBit = GetBinBitmapBitFromBinIndex( nBinIndex );
	mBinBitmap[nWord] |= nBit;
}

EA::Allocator::GeneralAllocator::Chunk *EA::Allocator::GeneralAllocator::GetAlignedChunk( Chunk *pChunk, size_type nSize, size_type nAlignment, size_type nAlignmentOffset, Chunk **ppHighChunk )
{
	const size_type nChunkSize = GetChunkSize( pChunk );
	Chunk *pAlignedChunk = GetChunkPtrFromDataPtr( (void *)( ( ( (size_t)pChunk + nAlignment + nAlignmentOffset + kChunkInternalHeaderSize - 1 ) & -(int)nAlignment ) - nAlignmentOffset ) );

	if ( pAlignedChunk != pChunk )
	{
		if ( (size_type)( (char *)pAlignedChunk - (char *)pChunk ) < kMinChunkSize )
			pAlignedChunk = GetChunkPtrFromDataPtr( (void *)( ( ( (size_t)pChunk + nAlignment + nAlignmentOffset + kMinChunkSize + kChunkInternalHeaderSize - 1 ) & -(int)nAlignment ) - nAlignmentOffset ) );

		const int nRemaining = (int)( nChunkSize - ( (char *)pAlignedChunk - (char *)pChunk ) - nSize );
		if ( nRemaining && ( nRemaining < (int)kMinChunkSize ) )
			return NULL;
	}

	if ( pAlignedChunk )
	{
		const size_t nEnd = (size_t)pChunk + ( nChunkSize - nSize );
		*ppHighChunk = GetChunkPtrFromDataPtr( (void *)( ( ( nEnd + nAlignmentOffset + kChunkInternalHeaderSize ) & -(int)nAlignment ) - nAlignmentOffset ) );
	}

	return pAlignedChunk;
}

EA::Allocator::GeneralAllocator::Chunk *EA::Allocator::GeneralAllocator::SplitAlignedChunk( Chunk *pChunk, size_type nChunkSize, Chunk *pAlignedChunk, size_type nSize )
{
	const size_type nLeadingSize = (size_type)( (char *)pAlignedChunk - (char *)pChunk );
	size_type nRequiredSize = nLeadingSize + nSize;
	UnlinkChunk( pChunk );

	size_type nRemainderChunkSize = nChunkSize - nRequiredSize;

	if ( nRemainderChunkSize < kMinChunkSize )
		SetChunkInUseOffset( pChunk, nChunkSize );
	else
	{
		Chunk *const pRemainder = GetChunkAtOffset( pChunk, nRequiredSize );
		Chunk *const pUnsortedBin = GetUnsortedBin();
		LinkChunk( pRemainder, pUnsortedBin, pUnsortedBin->mpNextChunk );
		if ( SizeIsWithinSmallBinRange( nRequiredSize ) )
			mpLastRemainderChunk = pRemainder;

		pChunk->mnSize = nRequiredSize | kChunkFlagPrevInUse;
		pRemainder->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
		SetNextChunkPrevSize( pRemainder, nRemainderChunkSize );
	}

	const size_type nSplitSize = GetChunkSize( pChunk );
	nRequiredSize = nSplitSize - (size_type)( (char *)pAlignedChunk - (char *)pChunk );
	nRemainderChunkSize = nSplitSize - nRequiredSize;
	if ( nRemainderChunkSize < kMinChunkSize )
		SetChunkInUseOffset( pChunk, nSplitSize );
	else
	{
		Chunk *const pUnsortedBin = GetUnsortedBin();
		LinkChunk( pChunk, pUnsortedBin, pUnsortedBin->mpNextChunk );
		if ( SizeIsWithinSmallBinRange( nRemainderChunkSize ) )
			mpLastRemainderChunk = pChunk;

		pAlignedChunk->mnSize = nRequiredSize;
		SetChunkInUseOffset( pAlignedChunk, nRequiredSize );
		pChunk->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
		SetNextChunkPrevSize( pChunk, nRemainderChunkSize );
	}

	return pAlignedChunk;
}
