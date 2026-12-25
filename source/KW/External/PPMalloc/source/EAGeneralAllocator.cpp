#include <PPMalloc/EAGeneralAllocator.h>
#include <windows.h>
#include <stdio.h>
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
		InitializeCriticalSection( &mCriticalSection );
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

namespace EA
{
namespace Allocator
{

bool MemoryFillCheck( const unsigned char *pMemory, size_t nMemorySize, unsigned char c )
{
	const unsigned char *const pEnd8 = pMemory + nMemorySize;
	const unsigned int *const pEnd32 = (const unsigned int *)pMemory + ( nMemorySize / 4 );

	if ( ( nMemorySize >= 4 ) && ( ( (size_t)pMemory % 4 ) == 0 ) )
	{
		const unsigned int c32 = (unsigned int)( ( c << 24 ) | ( c << 16 ) | ( c << 8 ) | c );
		const unsigned int *pMemory32 = (const unsigned int *)pMemory;

		while ( pMemory32 < pEnd32 )
		{
			if ( *pMemory32++ != c32 )
				return false;
		}

		pMemory = (const unsigned char *)pMemory32;
	}

	while ( pMemory < pEnd8 )
	{
		if ( *pMemory++ != c )
			return false;
	}

	return true;
}

}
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
		void *const pMutex = mpMutex;
		mpMutex = NULL;
		PPMMutexUnlock( pMutex );
		PPMMutexDestroy( pMutex );
	}

	return true;
}

void *EA::Allocator::GeneralAllocator::AsInterface( int typeId )
{
	if ( typeId == kTypeId )
		return this;
	return NULL;
}

const char *EA::Allocator::GeneralAllocator::GetName() const
{
	return mpName;
}

void EA::Allocator::GeneralAllocator::SetName( const char *pName )
{
	mpName = pName;
}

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

void EA::Allocator::GeneralAllocator::SetInitCallback( InitCallbackNode *pInitCallbackNode, bool bEnable )
{
	if ( bEnable )
	{
		if ( mpInitCallbackNode )
		{
			volatile InitCallbackNode *pNode = mpInitCallbackNode;

			while ( pNode->mpNext )
				pNode = pNode->mpNext;
			pNode->mpNext = pInitCallbackNode;
		}
		else
			mpInitCallbackNode = pInitCallbackNode;

		pInitCallbackNode->mpNext = NULL;
	}
	else if ( mpInitCallbackNode )
	{
		volatile InitCallbackNode *pNode = mpInitCallbackNode;
		volatile InitCallbackNode *pNodePrev = NULL;

		while ( pNode )
		{
			if ( pNode == pInitCallbackNode )
			{
				if ( pNodePrev )
					pNodePrev->mpNext = pNode->mpNext;
				else
					mpInitCallbackNode = pNode->mpNext;
				break;
			}

			pNodePrev = pNode;
			pNode = pNode->mpNext;
		}
	}
}

void EA::Allocator::GeneralAllocator::SetMallocFailureFunction( MallocFailureFunction pMallocFailureFunction, void *pContext )
{
	mpMallocFailureFunction = pMallocFailureFunction;
	mpMallocFailureFunctionContext = pContext;
}

void EA::Allocator::GeneralAllocator::SetHookFunction( HookFunction, void * )
{
}

void EA::Allocator::GeneralAllocator::SetTraceFunction( TraceFunction pTraceFunction, void *pContext )
{
	mpTraceFunction = pTraceFunction;
	mpTraceFunctionContext = pContext;
}

void EA::Allocator::GeneralAllocator::SetTraceFieldDelimiters( unsigned char fieldDelimiter, unsigned char recordDelimiter )
{
	mcTraceFieldDelimiter = fieldDelimiter;
	mcTraceRecordDelimiter = recordDelimiter;
}

EA::Allocator::GeneralAllocator::size_type EA::Allocator::GeneralAllocator::GetPageSize()
{
	SYSTEM_INFO systemInfo;
	GetSystemInfo( &systemInfo );
	return systemInfo.dwPageSize;
}

EA::Allocator::GeneralAllocator::Chunk *EA::Allocator::GeneralAllocator::FindPriorChunk( const Chunk *pChunk ) const
{
	if ( pChunk->mnPriorSize > 0 )
	{
		const CoreBlock *const pCoreBlock = FindCoreBlockForAddress( pChunk );

		if ( pCoreBlock && ( pChunk > (const Chunk *)pCoreBlock->mpCore ) )
		{
			Chunk *pCurrentChunk = (Chunk *)pCoreBlock->mpCore;
			Chunk *pNextChunk = GetNextChunk( pCurrentChunk );

			while ( pNextChunk < pChunk )
			{
				pCurrentChunk = pNextChunk;
				pNextChunk = GetNextChunk( pNextChunk );
			}

			return pCurrentChunk;
		}
	}

	return NULL;
}

int EA::Allocator::GeneralAllocator::GetLargeBinIndexFromChunkSize( size_type nSize )
{
	return ( ( nSize >> 6 ) <= 32 ) ? 56 + (int)( nSize >> 6 ) :
	       ( ( nSize >> 9 ) <= 20 ) ? 91 + (int)( nSize >> 9 ) :
	       ( ( nSize >> 12 ) <= 10 ) ? 110 + (int)( nSize >> 12 ) :
	       ( ( nSize >> 15 ) <= 4 ) ? 119 + (int)( nSize >> 15 ) :
	       ( ( nSize >> 18 ) <= 2 ) ? 124 + (int)( nSize >> 18 ) : 126;
}

EA::Allocator::GeneralAllocator::Chunk *EA::Allocator::GeneralAllocator::FindAndSetNewTopChunk()
{
	Chunk *pNewTopChunk = GetInitialTopChunk();
	size_type nBestSize = 0;

	for ( CoreBlock *pCoreBlock = mHeadCoreBlock.mpPrevCoreBlock; pCoreBlock != &mHeadCoreBlock; pCoreBlock = pCoreBlock->mpPrevCoreBlock )
	{
		Chunk *pCurrent = (Chunk *)pCoreBlock->mpCore;
		const Chunk *const pFenceChunk = GetFenceChunk( pCoreBlock );

		while ( pCurrent < pFenceChunk )
		{
			Chunk *const pNextChunk = GetNextChunk( pCurrent );

			if ( !GetChunkIsInUse( pCurrent ) )
			{
				const size_type nChunkSize = GetChunkSize( pCurrent );

				if ( ( nChunkSize > 8192 ) || ( pNextChunk == pFenceChunk ) )
				{
					pNewTopChunk = pCurrent;
					goto Done;
				}

				if ( nChunkSize > nBestSize )
				{
					pNewTopChunk = pCurrent;
					nBestSize = nChunkSize;
				}
			}

			pCurrent = pNextChunk;
		}
	}

	Done:
	if ( pNewTopChunk != GetInitialTopChunk() )
	{
		UnlinkChunk( pNewTopChunk );
		pNewTopChunk->mpNextChunk = pNewTopChunk;
		pNewTopChunk->mpPrevChunk = pNewTopChunk;
	}

	mpTopChunk = pNewTopChunk;
	return mpTopChunk;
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

EA::Allocator::GeneralAllocator::BinType EA::Allocator::GeneralAllocator::FindChunkBin( const Chunk *pChunk ) const
{
	if ( pChunk == mpTopChunk )
		return kBinTypeTop;

	int i;
	const size_type nChunkSize = GetChunkSize( pChunk );

	if ( ( nChunkSize >= kMinChunkSize ) && ( nChunkSize <= mnMaxFastBinChunkSize ) )
	{
		i = (int)GetFastBinIndexFromChunkSize( nChunkSize );

		for ( const Chunk *pCurrent = mpFastBinArray[i]; pCurrent; )
		{
			if ( pCurrent == pChunk )
				return kBinTypeFast;
			pCurrent = pCurrent->mpNextChunk;
		}
	}

	if ( ( pChunk >= (const Chunk *)mpBinArray ) && ( pChunk < (const Chunk *)( mpBinArray + kBinCount * 2 ) ) )
		i = (int)( pChunk - (const Chunk *)mpBinArray ) + 2;
	else if ( SizeIsWithinSmallBinRange( nChunkSize ) )
		i = GetSmallBinIndexFromChunkSize( nChunkSize );
	else
		i = GetLargeBinIndexFromChunkSize( nChunkSize );

	for ( const Chunk *pCurrent = mpBinArray[i]->mpNextChunk; pCurrent != mpBinArray[i]; )
	{
		if ( pCurrent == pChunk )
			return kBinTypeNormal;
		pCurrent = pCurrent->mpNextChunk;
	}

	for ( i = 0; i < kFastBinCount; i++ )
	{
		for ( const Chunk *pCurrent = mpFastBinArray[i]; pCurrent; )
		{
			if ( pCurrent == pChunk )
				return kBinTypeFast;
			pCurrent = pCurrent->mpNextChunk;
		}
	}

	for ( i = 2; i < kBinCount * 2; i += 2 )
	{
		for ( const Chunk *pCurrent = mpBinArray[i]->mpNextChunk; pCurrent != mpBinArray[i]; )
		{
			if ( pCurrent == pChunk )
				return kBinTypeNormal;
			pCurrent = pCurrent->mpNextChunk;
		}
	}

	return kBinTypeNone;
}

void EA::Allocator::GeneralAllocator::AdjustHighFence()
{
	if ( mpHighFence && mpTopChunk )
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

	if ( !mbHighFenceInternallyDisabled )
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

int EA::Allocator::GeneralAllocator::ChunkMatchesBlockType( const Chunk *pChunk, int nBlockTypeFlags )
{
	if ( ( nBlockTypeFlags & kBlockTypeInternal ) || !GetChunkIsInternal( pChunk ) )
	{
		if ( ( nBlockTypeFlags & ( kBlockTypeAllocated | kBlockTypeFree ) ) == ( kBlockTypeAllocated | kBlockTypeFree ) )
			return 1;

		const int bChunkIsInUse = GetChunkIsInUse( pChunk ) && !GetChunkIsFastBin( pChunk );

		if ( nBlockTypeFlags & kBlockTypeAllocated )
			return bChunkIsInUse;
		else if ( nBlockTypeFlags & kBlockTypeFree )
			return !bChunkIsInUse;
	}

	return 0;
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

void EA::Allocator::GeneralAllocator::GetBlockInfoForCoreBlock( const CoreBlock *pCoreBlock, BlockInfo *pBlockInfo ) const
{
	pBlockInfo->mpCore = pCoreBlock->mpCore;
	pBlockInfo->mBlockType = kBlockTypeCore;
	pBlockInfo->mpBlock = pCoreBlock->mpCore;
	pBlockInfo->mnBlockSize = pCoreBlock->mnSize;
	pBlockInfo->mbMemoryMapped = false;
}

void EA::Allocator::GeneralAllocator::GetBlockInfoForChunk( const Chunk *pChunk, BlockInfo *pBlockInfo, const void *pCore ) const
{
	const int bIsAllocated = GetChunkIsInUse( pChunk );
	const int bIsMMapped = GetChunkIsMMapped( pChunk );
	const size_type nChunkSize = GetChunkSize( pChunk );

	pBlockInfo->mpCore = pCore;

	if ( bIsAllocated )
	{
		const size_type nUsableSize = GetUsableSize( GetDataPtrFromChunkPtr( pChunk ) );

		if ( bIsMMapped )
		{
			pBlockInfo->mBlockType = kBlockTypeAllocated;
			pBlockInfo->mpBlock = GetMMapChunkFromMMapListChunk( pChunk );
			pBlockInfo->mnBlockSize = pChunk->mnPriorSize + nChunkSize + kDoubleFenceChunkSize;
			pBlockInfo->mpData = GetDataPtrFromChunkPtr( pChunk );
			pBlockInfo->mnDataSize = nUsableSize;
			pBlockInfo->mbMemoryMapped = true;
		}
		else
		{
			pBlockInfo->mBlockType = kBlockTypeAllocated;
			pBlockInfo->mpBlock = pChunk;
			pBlockInfo->mnBlockSize = nChunkSize;
			pBlockInfo->mpData = GetDataPtrFromChunkPtr( pChunk );
			pBlockInfo->mnDataSize = nUsableSize;
			pBlockInfo->mbMemoryMapped = false;
		}
	}
	else
	{
		pBlockInfo->mBlockType = kBlockTypeFree;
		pBlockInfo->mpBlock = pChunk;
		pBlockInfo->mnBlockSize = nChunkSize;
		pBlockInfo->mpData = GetPostHeaderPtrFromChunkPtr( pChunk );
		pBlockInfo->mnDataSize = GetChunkSize( pChunk ) - ( kChunkInternalHeaderSize + kChunkListPointersSize );
		pBlockInfo->mbMemoryMapped = false;
	}
}

static int PPM_VERIFY( const EA::Allocator::GeneralAllocator *pAllocator, bool bExpression )
{
	if ( bExpression )
		return 0;
	return 1;
}

int EA::Allocator::GeneralAllocator::CheckChunk( const Chunk *pChunk )
{
	PPMAutoMutex autoMutex( mpMutex );
	int nErrorCount = 0;

	if ( mnCheckChunkReentrancyCount <= 1 )
	{
		++mnCheckChunkReentrancyCount;

		const size_type nChunkSize = GetChunkSize( pChunk );
		nErrorCount += PPM_VERIFY( this, nChunkSize < 0x40000000 );

		if ( GetChunkIsMMapped( pChunk ) )
		{
			nErrorCount += PPM_VERIFY( this, true );

			const CoreBlock *const pCoreBlock = FindCoreBlockForAddress( pChunk );
			nErrorCount += PPM_VERIFY( this, pCoreBlock == NULL );
			nErrorCount += PPM_VERIFY( this, GetIsAligned( (char *)pChunk - pChunk->mnPriorSize, mnPageSize ) );
			nErrorCount += PPM_VERIFY( this, GetIsAligned( (char *)pChunk + nChunkSize + kDoubleFenceChunkSize, mnPageSize ) );
			nErrorCount += PPM_VERIFY( this, GetIsMinAligned( GetDataPtrFromChunkPtr( pChunk ) ) );
		}
		else
		{
			const CoreBlock *const pCoreBlock = FindCoreBlockForAddress( pChunk );
			nErrorCount += PPM_VERIFY( this, pCoreBlock != NULL );
			nErrorCount += PPM_VERIFY( this, (char *)pChunk >= pCoreBlock->mpCore );
			nErrorCount += PPM_VERIFY( this, (char *)pChunk < ( pCoreBlock->mpCore + pCoreBlock->mnSize ) );
			nErrorCount += PPM_VERIFY( this, ( (char *)pChunk + nChunkSize ) < ( pCoreBlock->mpCore + pCoreBlock->mnSize ) );

			if ( pChunk == mpTopChunk )
			{
				nErrorCount += PPM_VERIFY( this, ( pChunk->mpPrevChunk == pChunk ) && ( pChunk->mpNextChunk == pChunk ) );
				nErrorCount += PPM_VERIFY( this, nChunkSize >= kMinChunkSize );
				nErrorCount += PPM_VERIFY( this, GetPrevChunkIsInUse( pChunk ) != 0 );
			}
			else if ( GetCoreIsContiguous() )
			{
				nErrorCount += PPM_VERIFY( this, (char *)pChunk >= pCoreBlock->mpCore );
				nErrorCount += PPM_VERIFY( this, GetFenceChunk( pCoreBlock ) >= GetChunkAtOffset( pChunk, nChunkSize ) );
			}
		}

		--mnCheckChunkReentrancyCount;
	}

	return nErrorCount;
}

int EA::Allocator::GeneralAllocator::CheckFreeChunk( const Chunk *pChunk )
{
	PPMAutoMutex autoMutex( mpMutex );
	int nErrorCount = 0;
	const size_type nChunkSize = GetChunkSize( pChunk );
	const Chunk *const pNextChunk = GetChunkAtOffset( pChunk, nChunkSize );

	nErrorCount += CheckChunk( pChunk );
	nErrorCount += PPM_VERIFY( this, GetChunkIsInUse( pChunk ) == 0 );
	nErrorCount += PPM_VERIFY( this, GetChunkIsMMapped( pChunk ) == 0 );

	if ( nChunkSize >= kMinChunkSize )
	{
		nErrorCount += PPM_VERIFY( this, ( nChunkSize & kMinAlignmentMask ) == 0 );
		nErrorCount += PPM_VERIFY( this, GetIsMinAligned( GetDataPtrFromChunkPtr( pChunk ) ) );
		nErrorCount += PPM_VERIFY( this, pNextChunk->mnPriorSize == nChunkSize );
		nErrorCount += PPM_VERIFY( this, GetPrevChunkIsInUse( pChunk ) != 0 );
		nErrorCount += PPM_VERIFY( this, ( pChunk == mpTopChunk ) || GetChunkIsInUse( pNextChunk ) );
		nErrorCount += PPM_VERIFY( this, pChunk->mpNextChunk->mpPrevChunk == pChunk );
		nErrorCount += PPM_VERIFY( this, pChunk->mpPrevChunk->mpNextChunk == pChunk );

		if ( ( pChunk == pChunk->mpNextChunk ) || ( pChunk == pChunk->mpPrevChunk ) )
		{
			nErrorCount += PPM_VERIFY( this, pChunk->mpPrevChunk == pChunk->mpNextChunk );
			nErrorCount += PPM_VERIFY( this, pChunk == mpTopChunk );
		}
	}
	else
		nErrorCount += PPM_VERIFY( this, kSizeTypeSize >= nChunkSize );

	return nErrorCount;
}

int EA::Allocator::GeneralAllocator::CheckUsedChunk( const Chunk *pChunk )
{
	PPMAutoMutex autoMutex( mpMutex );
	int nErrorCount = 0;

	nErrorCount += CheckChunk( pChunk );

	if ( GetChunkIsMMapped( pChunk ) )
	{
		// A memory-mapped chunk has no neighbours to check.
	}
	else
	{
		nErrorCount += PPM_VERIFY( this, GetChunkIsInUse( pChunk ) != 0 );

		const Chunk *const pNextChunk = GetNextChunk( pChunk );

		if ( !GetPrevChunkIsInUse( pChunk ) )
		{
			const Chunk *const pPrevChunk = GetPrevChunk( pChunk );
			nErrorCount += PPM_VERIFY( this, GetNextChunk( pPrevChunk ) == pChunk );
		}

		if ( pNextChunk == mpTopChunk )
		{
			nErrorCount += PPM_VERIFY( this, GetPrevChunkIsInUse( pNextChunk ) != 0 );
			nErrorCount += PPM_VERIFY( this, GetChunkSize( pNextChunk ) >= kMinChunkSize );
		}
		else if ( !GetChunkIsInUse( pNextChunk ) )
		{
			// A free next chunk is checked by CheckFreeChunk on its own.
		}
	}

	return nErrorCount;
}

int EA::Allocator::GeneralAllocator::CheckRemallocedChunk( const Chunk *pChunk, size_type nRequestedChunkSize )
{
	PPMAutoMutex autoMutex( mpMutex );
	int nErrorCount = 0;
	const size_type nChunkSize = GetChunkSize( pChunk );

	nErrorCount += CheckUsedChunk( pChunk );
	nErrorCount += PPM_VERIFY( this, ( nChunkSize & kMinAlignmentMask ) == 0 );
	nErrorCount += PPM_VERIFY( this, nChunkSize >= kMinChunkSize );
	nErrorCount += PPM_VERIFY( this, GetIsMinAligned( GetDataPtrFromChunkPtr( pChunk ) ) );
	nErrorCount += PPM_VERIFY( this, nChunkSize >= kMinAlignment );
	nErrorCount += PPM_VERIFY( this, ( nRequestedChunkSize + kMinChunkSize ) > nChunkSize );

	return nErrorCount;
}

int EA::Allocator::GeneralAllocator::CheckMallocedChunk( const Chunk *pChunk, size_type nRequestedChunkSize, bool bNewlyMalloced, bool bAllowFastBin )
{
	PPMAutoMutex autoMutex( mpMutex );
	int nErrorCount = 0;

	nErrorCount += PPM_VERIFY( this, GetChunkIsInUse( pChunk ) != 0 );
	nErrorCount += CheckRemallocedChunk( pChunk, nRequestedChunkSize );

	if ( bNewlyMalloced && !bAllowFastBin )
		nErrorCount += PPM_VERIFY( this, GetPrevChunkIsInUse( pChunk ) != 0 );

	return nErrorCount;
}

int EA::Allocator::GeneralAllocator::CheckMMappedChunk( const Chunk *pChunk )
{
	PPMAutoMutex autoMutex( mpMutex );
	int nErrorCount = 0;

	nErrorCount += CheckChunk( pChunk );
	nErrorCount += PPM_VERIFY( this, GetChunkIsMMapped( pChunk ) != 0 );

	const Chunk *pCurrentChunk = mHeadMMapChunk.mpNextChunk;

	while ( pCurrentChunk != &mHeadMMapChunk )
	{
		const Chunk *const pMMapChunk = GetMMapChunkFromMMapListChunk( pCurrentChunk );

		if ( pMMapChunk == pChunk )
			break;
		pCurrentChunk = pCurrentChunk->mpNextChunk;
	}

	nErrorCount += PPM_VERIFY( this, pCurrentChunk != &mHeadMMapChunk );

	return nErrorCount;
}

int EA::Allocator::GeneralAllocator::CheckState( HeapValidationLevel heapValidationLevel )
{
	PPMAutoMutex autoMutex( mpMutex );
	int nErrorCount = 0;
	int i, iEnd;

	if ( heapValidationLevel >= kHeapValidationLevelBasic )
	{
		size_type nTotalSize = 0;

		nErrorCount += PPM_VERIFY( this, ( kMinAlignment & ( kMinAlignment - 1 ) ) == 0 );

		if ( !mpTopChunk || ( mpTopChunk == GetInitialTopChunk() ) )
			return nErrorCount;

		nErrorCount += PPM_VERIFY( this, mnMaxFastBinChunkSize < kFastBinMaxDataSize );

		if ( heapValidationLevel >= kHeapValidationLevelDetail )
		{
			for ( i = 0, iEnd = kFastBinCount; i < iEnd; i++ )
			{
				const Chunk *pChunk = mpFastBinArray[i];
				int j = 0, jEnd = 2000000;

				while ( pChunk && ( j < jEnd ) )
				{
					const CoreBlock *const pCoreBlock = FindCoreBlockForAddress( pChunk );
					nErrorCount += PPM_VERIFY( this, pCoreBlock != NULL );
					nErrorCount += PPM_VERIFY( this, GetChunkIsFastBin( pChunk ) != 0 );
					nErrorCount += PPM_VERIFY( this, GetChunkIsInternal( pChunk ) != 0 );
					pChunk = pChunk->mpNextChunk;
					++j;
					nErrorCount += PPM_VERIFY( this, j < jEnd );
				}
			}
		}

		if ( heapValidationLevel >= kHeapValidationLevelDetail )
		{
			for ( i = 0, iEnd = kBinCount * 2; i < iEnd; i += 2 )
			{
				const Chunk *pChunk = mpBinArray[i];

				if ( i < 2 )
					nErrorCount += PPM_VERIFY( this, pChunk == NULL );
				else
				{
					int nBinCount = 0;

					nErrorCount += PPM_VERIFY( this, pChunk != NULL );
					pChunk = pChunk->mpNextChunk;

					if ( pChunk == (Chunk *)( (char *)&mpBinArray[i] - kChunkListPointersSize ) )
						++nBinCount;

					while ( pChunk != mpBinArray[i] )
					{
						if ( pChunk == (Chunk *)( (char *)&mpBinArray[i] - kChunkListPointersSize ) )
							++nBinCount;
						else
						{
							const CoreBlock *const pCoreBlock = FindCoreBlockForAddress( pChunk );
							nErrorCount += PPM_VERIFY( this, pCoreBlock != NULL );
						}

						pChunk = pChunk->mpNextChunk;
					}

					nErrorCount += PPM_VERIFY( this, nBinCount != 0 );
				}
			}
		}

		if ( heapValidationLevel >= kHeapValidationLevelDetail )
		{
			nErrorCount += PPM_VERIFY( this, mnTopPad < 100000 );
			nErrorCount += PPM_VERIFY( this, mpInitialTopChunk != NULL );
			nErrorCount += PPM_VERIFY( this, ( mnPageSize & ( mnPageSize - 1 ) ) == 0 );
		}

		if ( heapValidationLevel >= kHeapValidationLevelDetail )
		{
			const size_type nMaxFastBinChunkSize = mnMaxFastBinChunkSize & ~kFlagFastBinChunksExist;
			const int nMaxFastBinIndex = (int)GetFastBinIndexFromChunkSize( nMaxFastBinChunkSize );

			nErrorCount += PPM_VERIFY( this, nMaxFastBinChunkSize <= GetChunkSizeFromDataSize( kFastBinMaxDataSize ) );

			for ( i = 0; i < kFastBinCount; i++ )
			{
				const Chunk *pChunk = mpFastBinArray[i];

				if ( i > nMaxFastBinIndex )
					nErrorCount += PPM_VERIFY( this, pChunk == NULL );

				while ( pChunk )
				{
					nTotalSize += GetChunkSize( pChunk );
					nErrorCount += PPM_VERIFY( this, GetFastBinIndexFromChunkSize( GetChunkSize( pChunk ) ) == (size_type)i );
					pChunk = pChunk->mpNextChunk;
				}
			}

			if ( nTotalSize )
				nErrorCount += PPM_VERIFY( this, GetFastBinChunksExist() != 0 );
			else if ( !GetFastBinChunksExist() )
				nErrorCount += PPM_VERIFY( this, nTotalSize == 0 );
		}

		if ( heapValidationLevel >= kHeapValidationLevelDetail )
		{
			for ( i = 1; i < kBinCount; i++ )
			{
				const Chunk *const pBin = GetBin( i );

				if ( i >= 2 )
				{
					const bool bBitmapBit = GetBinBitmapBit( i ) != 0;
					const bool bBinNotEmpty = pBin != GetLastChunkInBin( pBin );

					if ( !bBitmapBit )
						nErrorCount += PPM_VERIFY( this, !bBinNotEmpty );
					else if ( bBinNotEmpty )
						nErrorCount += PPM_VERIFY( this, bBitmapBit );
				}

				for ( const Chunk *pChunk = GetLastChunkInBin( pBin ); pChunk != pBin; pChunk = pChunk->mpPrevChunk )
				{
					nErrorCount += CheckFreeChunk( pChunk );

					const size_type nChunkSize = GetChunkSize( pChunk );
					nTotalSize += nChunkSize;

					if ( i >= 2 )
					{
						int nBinIndex;

						if ( SizeIsWithinSmallBinRange( nChunkSize ) )
							nBinIndex = GetSmallBinIndexFromChunkSize( nChunkSize );
						else
							nBinIndex = GetLargeBinIndexFromChunkSize( nChunkSize );

						nErrorCount += PPM_VERIFY( this, nBinIndex == i );

						if ( nChunkSize >= kMinSortedBinChunkSize )
							nErrorCount += PPM_VERIFY( this, ( pChunk->mpPrevChunk == pBin ) || ( GetChunkSize( pChunk->mpPrevChunk ) >= GetChunkSize( pChunk ) ) );
					}

					for ( const Chunk *pNextChunk = GetNextChunk( pChunk ); !GetChunkIsFenceChunk( pNextChunk ) && GetChunkIsInUse( pNextChunk ) && ( GetChunkSize( pNextChunk ) >= kMinChunkSize ); pNextChunk = GetNextChunk( pNextChunk ) )
						nErrorCount += CheckUsedChunk( pNextChunk );
				}
			}
		}

		if ( heapValidationLevel >= kHeapValidationLevelDetail )
		{
			for ( const Chunk *pListChunk = mHeadMMapChunk.mpNextChunk; pListChunk != &mHeadMMapChunk; )
			{
				nErrorCount += PPM_VERIFY( this, GetChunkIsMMapped( pListChunk ) != 0 );

				const Chunk *const pMMapChunk = GetMMapChunkFromMMapListChunk( pListChunk );
				nErrorCount += PPM_VERIFY( this, GetChunkIsMMapped( pMMapChunk ) != 0 );

				pListChunk = pListChunk->mpNextChunk;
			}
		}

		nErrorCount += CheckChunk( mpTopChunk );
		nErrorCount += PPM_VERIFY( this, mnMMapCount >= 0 );
		nErrorCount += PPM_VERIFY( this, mnMMapCount <= mnMMapMaxAllowed );
	}

	if ( heapValidationLevel >= kHeapValidationLevelFull )
	{
		const Chunk *pListChunk = mHeadMMapChunk.mpNextChunk;

		while ( pListChunk != &mHeadMMapChunk )
		{
			const Chunk *const pMMapChunk = GetMMapChunkFromMMapListChunk( pListChunk );
			nErrorCount += CheckMMappedChunk( pMMapChunk );

			pListChunk = pListChunk->mpNextChunk;
		}

		const CoreBlock *pCoreBlock = mHeadCoreBlock.mpNextCoreBlock;

		while ( pCoreBlock != &mHeadCoreBlock )
		{
			const Chunk *pChunk = (const Chunk *)pCoreBlock->mpCore;
			const Chunk *const pFenceChunk = GetFenceChunk( pCoreBlock );

			while ( pChunk < pFenceChunk )
			{
				int bChunkIsInUse;

				if ( ( bChunkIsInUse = GetChunkIsInUse( pChunk ) ) != 0 )
					nErrorCount += CheckUsedChunk( pChunk );
				else
					nErrorCount += CheckFreeChunk( pChunk );

				if ( !bChunkIsInUse && ( pChunk == pChunk->mpNextChunk ) )
				{
					nErrorCount += PPM_VERIFY( this, pChunk == mpTopChunk );
					break;
				}

				pChunk = GetNextChunk( pChunk );
			}

			pCoreBlock = pCoreBlock->mpNextCoreBlock;
		}
	}

	return nErrorCount;
}

EA::Allocator::GeneralAllocator::DataType EA::Allocator::GeneralAllocator::GetDataPreview( const void *pData, size_t nDataSize, char *pBuffer, wchar_t *pBufferW, size_t nBufferLength ) const
{
	if ( nBufferLength < 5 )
	{
		if ( nBufferLength )
		{
			if ( pBuffer )
				pBuffer[0] = 0;
			if ( pBufferW )
				pBufferW[0] = 0;
		}
		return kDataTypeBinary;
	}

	const char hexDigits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };
	const char *const pData8 = (const char *)pData;
	size_t nPreviewCount = ( nBufferLength - 2 ) / 4;

	if ( nPreviewCount > nDataSize )
		nPreviewCount = nDataSize;

	if ( pBuffer )
	{
		memset( pBuffer, ' ', nBufferLength );
		pBuffer[nBufferLength - 1] = 0;
	}

	if ( pBufferW )
	{
		// SDK bug: memset fills each wide character with the byte of a space twice, 0x2020, not with L' '.
		memset( pBufferW, ' ', nBufferLength * sizeof( wchar_t ) );
		pBufferW[nBufferLength - 1] = 0;
	}

	if ( pBuffer )
		pBuffer[( nPreviewCount * 3 ) - 1] = '\t';
	if ( pBufferW )
		pBufferW[( nPreviewCount * 3 ) - 1] = '\t';

	for ( size_t i = 0; i < nPreviewCount; i++ )
	{
		const char cHigh = hexDigits[( pData8[i] & 0xf0 ) >> 4];
		const char cLow = hexDigits[pData8[i] & 0x0f];

		if ( pBuffer )
		{
			pBuffer[( i * 3 ) + 0] = cHigh;
			pBuffer[( i * 3 ) + 1] = cLow;

			if ( ( pData8[i] < 32 ) || ( pData8[i] >= 127 ) || ( pData8[i] == '"' ) || ( pData8[i] == '\'' ) )
				pBuffer[( nPreviewCount * 3 ) + i] = '.';
			else
				pBuffer[( nPreviewCount * 3 ) + i] = pData8[i];
		}

		if ( pBufferW )
		{
			pBufferW[( i * 3 ) + 0] = cHigh;
			pBufferW[( i * 3 ) + 1] = cLow;

			if ( ( pData8[i] < 32 ) || ( pData8[i] == '"' ) || ( pData8[i] == '\'' ) )
				pBufferW[( nPreviewCount * 3 ) + i] = '.';
			else
				pBufferW[( nPreviewCount * 3 ) + i] = pData8[i];
		}
	}

	return kDataTypeBinary;
}

void EA::Allocator::GeneralAllocator::AssertionFailureFunctionDefault( const char *pExpression, void *pContext )
{
	TraceFunctionDefault( pExpression, pContext );
	__debugbreak();
}

void EA::Allocator::GeneralAllocator::SetAssertionFailureFunction( AssertionFailureFunction pAssertionFailureFunction, void *pContext )
{
	mpAssertionFailureFunction = pAssertionFailureFunction;
	mpAssertionFailureFunctionContext = pContext;
}

void EA::Allocator::GeneralAllocator::AssertionFailure( const char *pExpression ) const
{
	if ( mpAssertionFailureFunction )
		mpAssertionFailureFunction( pExpression, mpAssertionFailureFunctionContext );
}

void EA::Allocator::GeneralAllocator::TraceFunctionDefault( const char *pTraceText, void *pContext )
{
	OutputDebugStringA( pTraceText );
}

size_t EA::Allocator::GeneralAllocator::DescribeChunk( const Chunk *pChunk, char *pBuffer, size_t nBufferLength, bool bAppendLineEnd ) const
{
	const char *const pBufferStart = pBuffer;
	const void *const pData = GetDataPtrFromChunkPtr( pChunk );
	const size_type nDataSize = GetChunkSize( pChunk ) - kChunkInternalHeaderSize;
	size_t nMinBufferLength;
	int nCount;

	nMinBufferLength = 20;
	if ( nBufferLength >= nMinBufferLength )
	{
		nCount = _snprintf( pBuffer, nBufferLength, "addr: 0x%08x%c", pData, mcTraceFieldDelimiter );
		pBuffer += nCount;
		nBufferLength -= nCount;
	}

	nMinBufferLength = 31;
	if ( nBufferLength >= nMinBufferLength )
	{
		nCount = _snprintf( pBuffer, nBufferLength, "size: %10u (%8x)%c", nDataSize, nDataSize, mcTraceFieldDelimiter );
		pBuffer += nCount;
		nBufferLength -= nCount;
	}

	nMinBufferLength = 266;
	if ( nBufferLength >= nMinBufferLength )
	{
		const size_t kPreviewLength = 256;
		char dataPreview[kPreviewLength] = { 0 };

		GetDataPreview( pData, nDataSize, dataPreview, NULL, kPreviewLength );
		nCount = _snprintf( pBuffer, nBufferLength, "data: %s%c", dataPreview, mcTraceFieldDelimiter );
		pBuffer += nCount;
		nBufferLength -= nCount;
	}

	if ( GetChunkIsInternal( pChunk ) || GetChunkIsMMapped( pChunk ) )
	{
		nMinBufferLength = 25;
		if ( nBufferLength >= nMinBufferLength )
		{
			nCount = _snprintf( pBuffer, nBufferLength, "attr: %s %s%c", GetChunkIsInternal( pChunk ) ? "internal" : "", GetChunkIsMMapped( pChunk ) ? "mapped" : "", mcTraceFieldDelimiter );
			pBuffer += nCount;
			nBufferLength -= nCount;
		}
	}

	if ( bAppendLineEnd )
	{
		*pBuffer++ = mcTraceRecordDelimiter;
		*pBuffer = 0;
	}

	return (size_t)( pBuffer - pBufferStart );
}

size_t EA::Allocator::GeneralAllocator::DescribeData( const void *pData, char *pBuffer, size_t nBufferLength )
{
	PPMAutoMutex autoMutex( mpMutex );
	return DescribeChunk( GetChunkPtrFromDataPtr( pData ), pBuffer, nBufferLength, true );
}

void EA::Allocator::GeneralAllocator::TraceAllocatedMemory( TraceFunction pTraceFunction, void *pTraceFunctionContext, void *pStorage, size_t nStorageSize )
{
	PPMAutoMutex autoMutex( mpMutex );
	char buffer[4000];

	if ( GetFastBinChunksExist() )
		ClearFastBins();

	if ( !pTraceFunction )
		pTraceFunction = mpTraceFunction;
	if ( !pTraceFunctionContext )
		pTraceFunctionContext = mpTraceFunctionContext;

	if ( pTraceFunction )
	{
		const void *const pContext = ReportBegin( NULL, kBlockTypeAllocated, false, pStorage, nStorageSize );

		for ( const BlockInfo *pBlockInfo = ReportNext( pContext, kBlockTypeAll ); pBlockInfo; pBlockInfo = ReportNext( pContext, kBlockTypeAll ) )
		{
			const Chunk *const pChunk = (const Chunk *)pBlockInfo->mpBlock;

			if ( mbTraceInternalMemory || !GetChunkIsInternal( pChunk ) )
			{
				DescribeChunk( pChunk, buffer, sizeof( buffer ), true );
				pTraceFunction( buffer, pTraceFunctionContext );
			}
		}

		ReportEnd( pContext );
	}
}

bool EA::Allocator::GeneralAllocator::ReportHeap( HeapReportFunction pHeapReportFunction, void *pContext, int nBlockTypeFlags, bool bMakeCopy, void *pStorage, size_t nStorageSize )
{
	bool bReturnValue = false;

	if ( pHeapReportFunction )
	{
		const void *const pReportContext = ReportBegin( NULL, nBlockTypeFlags, bMakeCopy, pStorage, nStorageSize );

		if ( pReportContext )
		{
			const BlockInfo *pBlockInfo = ReportNext( pReportContext, nBlockTypeFlags );

			bReturnValue = true;

			while ( bReturnValue && pBlockInfo )
			{
				bReturnValue = pHeapReportFunction( pBlockInfo, pContext );
				pBlockInfo = ReportNext( pReportContext, nBlockTypeFlags );
			}
		}

		ReportEnd( pReportContext );
	}

	return bReturnValue;
}

const void *EA::Allocator::GeneralAllocator::ReportBegin( void *pSnapshot, int nBlockTypeFlags, bool bMakeCopy, void *pStorage, size_t nStorageSize )
{
	Snapshot *pReportContext;

	if ( pSnapshot )
	{
		pReportContext = (Snapshot *)pSnapshot;

		if ( pReportContext->mnMagicNumber != Snapshot::kSnapshotMagicNumber )
			pReportContext = NULL;
	}
	else
	{
		pReportContext = (Snapshot *)TakeSnapshot( nBlockTypeFlags, bMakeCopy, pStorage, nStorageSize );

		if ( pReportContext )
			pReportContext->mbReport = true;
	}

	return pReportContext;
}

const EA::Allocator::GeneralAllocator::BlockInfo *EA::Allocator::GeneralAllocator::ReportNext( const void *pContext, int nBlockTypeFlags )
{
	Snapshot *const pSnapshot = (Snapshot *)pContext;

	if ( pSnapshot && ( pSnapshot->mnMagicNumber == Snapshot::kSnapshotMagicNumber ) )
	{
		if ( pSnapshot->mbDynamic )
		{
			nBlockTypeFlags &= pSnapshot->mnBlockTypeFlags;

			while ( pSnapshot->mpCurrentCoreBlock != &mHeadCoreBlock )
			{
				const Chunk *pFenceChunk = NULL;

				if ( pSnapshot->mpCurrentCoreBlock->mnSize )
				{
					pFenceChunk = GetFenceChunk( pSnapshot->mpCurrentCoreBlock );

					if ( pSnapshot->mpCurrentChunk )
						pSnapshot->mpCurrentChunk = GetNextChunk( pSnapshot->mpCurrentChunk );
					else
						pSnapshot->mpCurrentChunk = (const Chunk *)pSnapshot->mpCurrentCoreBlock->mpCore;

					while ( ( pSnapshot->mpCurrentChunk != pFenceChunk ) && !ChunkMatchesBlockType( pSnapshot->mpCurrentChunk, nBlockTypeFlags ) )
						pSnapshot->mpCurrentChunk = GetNextChunk( pSnapshot->mpCurrentChunk );

					if ( pSnapshot->mpCurrentChunk != pFenceChunk )
						break;
				}

				if ( !pSnapshot->mpCurrentCoreBlock->mnSize || ( pSnapshot->mpCurrentChunk == pFenceChunk ) )
				{
					do
						pSnapshot->mpCurrentCoreBlock = pSnapshot->mpCurrentCoreBlock->mpNextCoreBlock;
					while ( ( pSnapshot->mpCurrentCoreBlock != &mHeadCoreBlock ) && !pSnapshot->mpCurrentCoreBlock->mnSize );

					pSnapshot->mpCurrentChunk = NULL;
				}
			}

			if ( pSnapshot->mpCurrentCoreBlock != &mHeadCoreBlock )
			{
				GetBlockInfoForChunk( pSnapshot->mpCurrentChunk, pSnapshot->mBlockInfo, pSnapshot->mpCurrentCoreBlock->mpCore );
				return pSnapshot->mBlockInfo;
			}
			else if ( nBlockTypeFlags & kBlockTypeAllocated )
			{
				while ( pSnapshot->mpCurrentMChunk != &mHeadMMapChunk )
				{
					const Chunk *const pMMapChunk = GetMMapChunkFromMMapListChunk( pSnapshot->mpCurrentMChunk );

					pSnapshot->mpCurrentMChunk = pSnapshot->mpCurrentMChunk->mpNextChunk;

					if ( ( nBlockTypeFlags & kBlockTypeInternal ) || !GetChunkIsInternal( pMMapChunk ) )
					{
						GetBlockInfoForChunk( pMMapChunk, pSnapshot->mBlockInfo, pMMapChunk );
						return pSnapshot->mBlockInfo;
					}
				}
			}
		}
		else
		{
			while ( ( pSnapshot->mnBlockInfoIndex < pSnapshot->mnBlockInfoCount ) && !( pSnapshot->mBlockInfo[pSnapshot->mnBlockInfoIndex].mBlockType & nBlockTypeFlags ) )
				pSnapshot->mnBlockInfoIndex++;

			if ( pSnapshot->mnBlockInfoIndex < pSnapshot->mnBlockInfoCount )
				return &pSnapshot->mBlockInfo[pSnapshot->mnBlockInfoIndex++];
		}
	}

	return NULL;
}

void EA::Allocator::GeneralAllocator::ReportEnd( const void *pContext )
{
	Snapshot *const pSnapshot = (Snapshot *)pContext;

	if ( pSnapshot && ( pSnapshot->mnMagicNumber == Snapshot::kSnapshotMagicNumber ) )
	{
		if ( pSnapshot->mbReport )
			FreeSnapshot( (void *)pContext );
		else
			pSnapshot->mnBlockInfoIndex = 0;
	}
}

EA::Allocator::GeneralAllocator::Snapshot::Snapshot( size_t nSizeOfThis, int nBlockTypeFlags )
{
	memset( this, 0, nSizeOfThis );
	mnMagicNumber = kSnapshotMagicNumber;
	mnSizeOfThis = nSizeOfThis;
	mnBlockTypeFlags = nBlockTypeFlags;
	mbUserAllocated = false;
	mbReport = false;
	mbDynamic = false;
	mpCurrentCoreBlock = NULL;
	mpCurrentChunk = NULL;
	mpCurrentMChunk = NULL;
	mnBlockInfoCount = 0;
	mnBlockInfoIndex = 0;
}

void *EA::Allocator::GeneralAllocator::TakeSnapshot( int nBlockTypeFlags, bool bMakeCopy, void *pStorage, size_t nStorageSize )
{
	PPMAutoMutex autoMutex( mpMutex );
	Snapshot *pSnapshot = NULL;

	if ( bMakeCopy )
	{
		if ( GetFastBinChunksExist() )
			ClearFastBins();

		size_t nBlockInfoCount = 0;

		for ( size_t i = 0; i < 2; i++ )
		{
			size_t nIndex = 0;

			if ( i )
			{
				const size_t nExtraCount = 4;

				nBlockInfoCount += nExtraCount;

				const size_t nRequiredSize = sizeof( Snapshot ) + ( nBlockInfoCount * sizeof( BlockInfo ) );

				if ( pStorage && ( nStorageSize < nRequiredSize ) )
					pStorage = NULL;

				void *const pMemory = pStorage ? pStorage : MallocInternal( nRequiredSize, kAllocationFlagInternal );

				if ( pMemory )
				{
					if ( !pStorage )
						SetChunkIsInternal( GetChunkPtrFromDataPtr( pMemory ) );

					pSnapshot = new( pMemory ) Snapshot( nRequiredSize, nBlockTypeFlags );
					pSnapshot->mnSizeOfThis = nRequiredSize;
					pSnapshot->mbUserAllocated = ( pStorage != NULL );
					pSnapshot->mbDynamic = false;
					pSnapshot->mnBlockInfoCount = nBlockInfoCount;
					pSnapshot->mnBlockInfoIndex = 0;
				}

				if ( nBlockInfoCount == nExtraCount )
					break;
			}

			const CoreBlock *pCoreBlock = mHeadCoreBlock.mpNextCoreBlock;

			while ( pCoreBlock != &mHeadCoreBlock )
			{
				if ( nBlockTypeFlags & kBlockTypeCore )
				{
					if ( i && ( nIndex < nBlockInfoCount ) )
						GetBlockInfoForCoreBlock( pCoreBlock, &pSnapshot->mBlockInfo[nIndex] );
					nIndex++;
				}

				if ( nBlockTypeFlags & ( kBlockTypeAllocated | kBlockTypeFree ) )
				{
					const Chunk *pChunk = (const Chunk *)pCoreBlock->mpCore;
					const Chunk *const pFenceChunk = GetFenceChunk( pCoreBlock );

					while ( pChunk < pFenceChunk )
					{
						int bChunkIsInUse;

						if ( ( bChunkIsInUse = GetChunkIsInUse( pChunk ) ) != 0 )
						{
							if ( ( nBlockTypeFlags & kBlockTypeAllocated ) && ( ( nBlockTypeFlags & kBlockTypeInternal ) || !GetChunkIsInternal( pChunk ) ) )
							{
								if ( i && ( nIndex < nBlockInfoCount ) )
									GetBlockInfoForChunk( pChunk, &pSnapshot->mBlockInfo[nIndex], pCoreBlock->mpCore );
								nIndex++;
							}
						}
						else if ( ( nBlockTypeFlags & kBlockTypeFree ) && ( ( nBlockTypeFlags & kBlockTypeInternal ) || !GetChunkIsInternal( pChunk ) ) )
						{
							if ( i && ( nIndex < nBlockInfoCount ) )
								GetBlockInfoForChunk( pChunk, &pSnapshot->mBlockInfo[nIndex], pCoreBlock->mpCore );
							nIndex++;
						}

						if ( !bChunkIsInUse && ( pChunk == pChunk->mpNextChunk ) )
							break;

						pChunk = GetNextChunk( pChunk );
					}
				}

				pCoreBlock = pCoreBlock->mpNextCoreBlock;
			}

			if ( nBlockTypeFlags & kBlockTypeAllocated )
			{
				const Chunk *pListChunk = mHeadMMapChunk.mpNextChunk;

				while ( pListChunk != &mHeadMMapChunk )
				{
					const Chunk *const pMMapChunk = GetMMapChunkFromMMapListChunk( pListChunk );

					if ( ( nBlockTypeFlags & kBlockTypeInternal ) || !GetChunkIsInternal( pListChunk ) )
					{
						if ( i && ( nIndex < nBlockInfoCount ) )
							GetBlockInfoForChunk( pMMapChunk, &pSnapshot->mBlockInfo[nIndex], pMMapChunk );
						nIndex++;
					}

					pListChunk = pListChunk->mpNextChunk;
				}
			}

			nBlockInfoCount = nIndex;

			if ( i )
				pSnapshot->mnBlockInfoCount = nIndex;
		}
	}
	else
	{
		if ( pStorage && ( nStorageSize < sizeof( Snapshot ) ) )
			pStorage = NULL;

		const size_t nRequiredSize = sizeof( Snapshot );
		void *const pMemory = pStorage ? pStorage : MallocInternal( nRequiredSize, kAllocationFlagInternal );

		if ( pMemory )
		{
			if ( !pStorage )
				SetChunkIsInternal( GetChunkPtrFromDataPtr( pMemory ) );

			pSnapshot = new( pMemory ) Snapshot( nRequiredSize, nBlockTypeFlags );
			pSnapshot->mnSizeOfThis = nRequiredSize;
			pSnapshot->mbUserAllocated = ( pStorage != NULL );
			pSnapshot->mbDynamic = true;
			pSnapshot->mpCurrentCoreBlock = mHeadCoreBlock.mpNextCoreBlock;
			pSnapshot->mpCurrentChunk = NULL;
			pSnapshot->mpCurrentMChunk = mHeadMMapChunk.mpNextChunk;
		}
	}

	return pSnapshot;
}

void EA::Allocator::GeneralAllocator::FreeSnapshot( void *pSnapshot )
{
	Snapshot *const pSnapshotData = (Snapshot *)pSnapshot;

	if ( ( pSnapshotData->mnMagicNumber == Snapshot::kSnapshotMagicNumber ) && !pSnapshotData->mbUserAllocated )
		FreeInternal( pSnapshotData );
}

const void *EA::Allocator::GeneralAllocator::ValidateAddress( const void *pAddress, int addressType ) const
{
	PPMAutoMutex autoMutex( mpMutex );
	const CoreBlock *const pCoreBlock = FindCoreBlockForAddress( pAddress );

	if ( pCoreBlock )
	{
		if ( addressType == kAddressTypeOwned )
			return pAddress;

		const Chunk *pCurrentChunk = (const Chunk *)pCoreBlock->mpCore;
		const Chunk *pPrevChunk = pCurrentChunk;
		const Chunk *pNextChunk = GetNextChunk( pCurrentChunk );

		while ( ( pNextChunk < pAddress ) && ( pNextChunk != pCurrentChunk ) )
		{
			pPrevChunk = pCurrentChunk;
			pCurrentChunk = pNextChunk;
			pNextChunk = GetNextChunk( pNextChunk );
		}

		if ( GetChunkIsInUse( pCurrentChunk ) && !GetChunkIsFastBin( pCurrentChunk ) )
		{
			const void *const pData = GetDataPtrFromChunkPtr( pCurrentChunk );

			if ( addressType == kAddressTypeSpecific )
			{
				if ( pAddress == pData )
					return pData;
			}
			else if ( ( pAddress >= pData ) && ( pAddress < pNextChunk ) )
				return pData;
		}
	}

	for ( const Chunk *pListChunk = mHeadMMapChunk.mpNextChunk; pListChunk != &mHeadMMapChunk; pListChunk = pListChunk->mpNextChunk )
	{
		// SDK bug: every pass looks at the first memory-mapped chunk of the list, not at pListChunk's.
		const Chunk *const pMMapChunk = GetMMapChunkFromMMapListChunk( mHeadMMapChunk.mpNextChunk );
		const char *const pData = (const char *)GetDataPtrFromChunkPtr( pMMapChunk );

		if ( addressType == kAddressTypeSpecific )
		{
			if ( pAddress == pData )
				return pData;
		}
		else
		{
			size_type nUsableSize;

			if ( !GetChunkIsMMapped( pMMapChunk ) )
				nUsableSize = GetChunkSize( pMMapChunk ) + kSizeTypeSize;
			else
				nUsableSize = GetChunkSize( pMMapChunk );

			if ( ( pAddress >= pData ) && ( pAddress < ( pData + nUsableSize ) ) )
			{
				if ( addressType == kAddressTypeOwned )
					return pAddress;
				else
					return pData;
			}
		}
	}

	return NULL;
}

bool EA::Allocator::GeneralAllocator::IsAddressHigh( const void *pAddress )
{
	for ( const CoreBlock *pCoreBlock = mHeadCoreBlock.mpNextCoreBlock; pCoreBlock != &mHeadCoreBlock; pCoreBlock = pCoreBlock->mpNextCoreBlock )
	{
		if ( ( pAddress >= pCoreBlock->mpCore ) && ( pAddress < ( (char *)pCoreBlock->mpCore + pCoreBlock->mnSize ) ) )
			return ( pAddress > mpHighFence );
	}

	return false;
}

bool EA::Allocator::GeneralAllocator::ValidateHeap( HeapValidationLevel heapValidationLevel )
{
	int nErrorCount = 0;

	if ( !mbHeapValidationActive )
	{
		mbHeapValidationActive = true;
		nErrorCount += CheckState( heapValidationLevel );
		mbHeapValidationActive = false;
	}

	return ( nErrorCount == 0 );
}

void EA::Allocator::GeneralAllocator::SetAutoHeapValidation( HeapValidationLevel heapValidationLevel, size_t nFrequency )
{
	mnAutoHeapValidationFrequency = ( nFrequency > 0 ) ? nFrequency : 1;
	mAutoHeapValidationLevel = heapValidationLevel;
	mnAutoHeapValidationEventCount = 0;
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
	int nBinIndex;
	Chunk *pBin;
	Chunk *pPrevChunk;
	size_type nMallocFailureCount = 0;
	void *pReturnValue = NULL;
	Chunk *pCurrentChunk;
	Chunk *pRemainder;
	size_type nFoundSize;
	int nNewBinIndex;
	size_type nRemainderChunkSize;
	unsigned int nBitmapWord;
	Chunk *pNextChunk;
	unsigned int nBitMask;
	unsigned int nBinMapWord;

	if ( nAllocationFlags & kAllocationFlagMMap )
		return MMapMalloc( nSize );

TryAgain:
	nNormalizedSize = GetChunkSizeFromDataSize( nSize );

	if ( nNormalizedSize <= mnMaxFastBinChunkSize )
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

	const int bHigh = nAllocationFlags & kAllocationFlagHigh;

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

	Chunk *const pUnsortedBin = GetUnsortedBin();

	for ( ;; )
	{
		while ( ( pCurrentChunk = GetLastChunkInBin( pUnsortedBin ) ) != pUnsortedBin )
		{
			nFoundSize = GetChunkSize( pCurrentChunk );
			pPrevChunk = pCurrentChunk->mpPrevChunk;

			const bool bMatchesLowHigh = ChunkMatchesLowHigh( bHigh, pCurrentChunk, nFoundSize );

			if ( SizeIsWithinSmallBinRange( nNormalizedSize ) && ( pCurrentChunk == mpLastRemainderChunk ) && ( pPrevChunk == pUnsortedBin ) && ( nFoundSize > ( nNormalizedSize + kMinChunkSize ) ) && bMatchesLowHigh )
			{
				nRemainderChunkSize = nFoundSize - nNormalizedSize;
				pRemainder = GetChunkAtOffset( pCurrentChunk, nNormalizedSize );
				pUnsortedBin->mpNextChunk = pRemainder;
				pUnsortedBin->mpPrevChunk = pRemainder;
				mpLastRemainderChunk = pRemainder;
				pRemainder->mpNextChunk = pUnsortedBin;
				pRemainder->mpPrevChunk = pUnsortedBin;
				pCurrentChunk->mnSize = nNormalizedSize | kChunkFlagPrevInUse;
				pRemainder->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
				SetNextChunkPrevSize( pRemainder, nRemainderChunkSize );
				pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
				return pReturnValue;
			}

			pUnsortedBin->mpPrevChunk = pPrevChunk;
			pPrevChunk->mpNextChunk = pUnsortedBin;

			if ( ( nFoundSize == nNormalizedSize ) && bMatchesLowHigh )
			{
				SetChunkInUseOffset( pCurrentChunk, nFoundSize );
				pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
				return pReturnValue;
			}

			if ( SizeIsWithinSmallBinRange( nFoundSize ) )
			{
				nNewBinIndex = GetSmallBinIndexFromChunkSize( nFoundSize );
				pPrevChunk = GetBin( nNewBinIndex );
				pNextChunk = pPrevChunk->mpNextChunk;
			}
			else
			{
				nNewBinIndex = GetLargeBinIndexFromChunkSize( nFoundSize );
				pPrevChunk = GetBin( nNewBinIndex );
				pNextChunk = pPrevChunk->mpNextChunk;

				if ( pPrevChunk != pNextChunk )
				{
					if ( nFoundSize < pPrevChunk->mpPrevChunk->mnSize )
					{
						pNextChunk = pPrevChunk;
						pPrevChunk = pPrevChunk->mpPrevChunk;
					}
					else if ( nFoundSize >= kMinSortedBinChunkSize )
					{
						while ( nFoundSize < GetChunkSize( pNextChunk ) )
							pNextChunk = pNextChunk->mpNextChunk;
						pPrevChunk = pNextChunk->mpPrevChunk;
					}
				}
			}

			MarkBinBitmapBit( nNewBinIndex );
			pCurrentChunk->mpPrevChunk = pPrevChunk;
			pCurrentChunk->mpNextChunk = pNextChunk;
			pNextChunk->mpPrevChunk = pCurrentChunk;
			pPrevChunk->mpNextChunk = pCurrentChunk;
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

					nRemainderChunkSize = nFoundSize - nNormalizedSize;
					UnlinkChunk( pCurrentChunk );

					if ( nRemainderChunkSize < kMinChunkSize )
					{
						SetChunkInUseOffset( pCurrentChunk, nFoundSize );
						pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
						return pReturnValue;
					}

					pRemainder = GetChunkAtOffset( pCurrentChunk, nNormalizedSize );
					pUnsortedBin->mpNextChunk = pRemainder;
					pUnsortedBin->mpPrevChunk = pRemainder;
					pRemainder->mpNextChunk = pUnsortedBin;
					pRemainder->mpPrevChunk = pUnsortedBin;
					pCurrentChunk->mnSize = nNormalizedSize | kChunkFlagPrevInUse;
					pRemainder->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
					SetNextChunkPrevSize( pRemainder, nRemainderChunkSize );
					pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
					return pReturnValue;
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

				if ( mpHighFence )
				{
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
				}

				UnlinkChunk( pCurrentChunk );
				nRemainderChunkSize = nFoundSize - nNormalizedSize;

				if ( nRemainderChunkSize < kMinChunkSize )
				{
					SetChunkInUseOffset( pCurrentChunk, nFoundSize );
					pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
					return pReturnValue;
				}
				else
				{
					pRemainder = GetChunkAtOffset( pCurrentChunk, nNormalizedSize );
					pUnsortedBin->mpNextChunk = pRemainder;
					pUnsortedBin->mpPrevChunk = pRemainder;
					pRemainder->mpNextChunk = pUnsortedBin;
					pRemainder->mpPrevChunk = pUnsortedBin;

					if ( SizeIsWithinSmallBinRange( nNormalizedSize ) )
						mpLastRemainderChunk = pRemainder;

					pCurrentChunk->mnSize = nNormalizedSize | kChunkFlagPrevInUse;
					pRemainder->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
					SetNextChunkPrevSize( pRemainder, nRemainderChunkSize );
					pReturnValue = GetDataPtrFromChunkPtr( pCurrentChunk );
					return pReturnValue;
				}
			}
		}

	UseTop:
		pCurrentChunk = mpTopChunk;
		nFoundSize = GetChunkSize( mpTopChunk );

		if ( nFoundSize >= ( nNormalizedSize + kMinChunkSize ) )
		{
			if ( mpHighFence && bHigh )
			{
				pRemainder = pCurrentChunk;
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
			if ( mbSystemAllocEnabled && ( nNormalizedSize >= mnMMapThreshold ) && ( mnMMapCount < mnMMapMaxAllowed ) )
			{
				pReturnValue = MMapMalloc( nSize );

				if ( pReturnValue )
					return pReturnValue;
			}

			if ( mpHighFence && !( nAllocationFlags & kAllocationFlagRetry ) )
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
		const int nLockCount = PPMMutexGetLockCount( mpMutex );
		int i;

		for ( i = 0; i < nLockCount; i++ )
			PPMMutexUnlock( mpMutex );

		const bool bShouldRetry = mpMallocFailureFunction( this, nSize, nSize + 64, mpMallocFailureFunctionContext );

		for ( i = 0; i < nLockCount; i++ )
			PPMMutexLock( mpMutex );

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
				pUnsortedBin = GetUnsortedBin();
				LinkChunk( pChunk, pUnsortedBin, pUnsortedBin->mpNextChunk );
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

	if ( ( nAlignment <= kMinAlignment ) && ( nAlignmentOffset == 0 ) )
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

	if ( nAllocationFlags & kAllocationFlagBestFit )
	{
		Chunk *pUnsortedBin;
		Chunk *pBin;

		pUnsortedBin = pChunk = GetUnsortedBin();

		while ( ( pChunk = pChunk->mpNextChunk ) != pUnsortedBin )
		{
			if ( ( GetChunkSize( pChunk ) == nRequiredSize ) && ( !nAlignment || GetIsAligned( (char *)GetDataPtrFromChunkPtr( pChunk ) + nAlignmentOffset, nAlignment ) ) )
			{
				SetChunkInUseOffset( pChunk, nRequiredSize );
				UnlinkChunk( pChunk );
				pReturnValue = GetDataPtrFromChunkPtr( pChunk );
				return pReturnValue;
			}
		}

		// SDK bug: takes a link of mpBinArray for the bin's head, so the walk starts inside the bin instead of at GetBin.
		pBin = pChunk = mpBinArray[GetBinIndexFromChunkSize( nRequiredSize )];

		while ( ( pChunk = pChunk->mpNextChunk ) != pBin )
		{
			if ( ( GetChunkSize( pChunk ) == nRequiredSize ) && ( !nAlignment || GetIsAligned( (char *)GetDataPtrFromChunkPtr( pChunk ) + nAlignmentOffset, nAlignment ) ) )
			{
				SetChunkInUseOffset( pChunk, nRequiredSize );
				UnlinkChunk( pChunk );
				pReturnValue = GetDataPtrFromChunkPtr( pChunk );
				return pReturnValue;
			}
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

void *EA::Allocator::GeneralAllocator::Realloc( void *p, size_t nNewSize, int nAllocationFlags )
{
	void *pReturnValue;

	{
		PPMAutoMutex autoMutex( mpMutex );
		pReturnValue = ReallocInternal( p, nNewSize, nAllocationFlags );
	}

	return pReturnValue;
}

void *EA::Allocator::GeneralAllocator::ReallocInternal( void *p, size_t nNewSize, int nAllocationFlags )
{
	size_type nNewRequiredSize;
	void *pReturnValue = NULL;
	Chunk *pOldChunk;
	size_type nOldChunkSize;
	Chunk *pRemainder;
	Chunk *pNewChunk;
	size_type nNewChunkSize;
	Chunk *pNextChunk;
	size_type nRemainderChunkSize;

	if ( !p )
	{
		pReturnValue = MallocInternal( nNewSize, nAllocationFlags );
		return pReturnValue;
	}

	nNewRequiredSize = GetChunkSizeFromDataSize( nNewSize );
	pOldChunk = GetChunkPtrFromDataPtr( p );
	nOldChunkSize = GetChunkSize( pOldChunk );

	if ( !GetChunkIsMMapped( pOldChunk ) )
	{
		if ( nNewRequiredSize <= nOldChunkSize )
		{
			pNewChunk = pOldChunk;
			nNewChunkSize = nOldChunkSize;
		}
		else
		{
			pNextChunk = GetChunkAtOffset( pOldChunk, nOldChunkSize );

			if ( ( pNextChunk == mpTopChunk ) && ( ( nNewChunkSize = nOldChunkSize + GetChunkSize( pNextChunk ) ) >= ( nNewRequiredSize + kMinChunkSize ) ) )
			{
				SetChunkSizePreserveFlags( pOldChunk, nNewRequiredSize );
				mpTopChunk = GetChunkAtOffset( pOldChunk, nNewRequiredSize );
				AdjustTopChunk( mpTopChunk, nNewChunkSize - nNewRequiredSize );
				pReturnValue = GetDataPtrFromChunkPtr( pOldChunk );
				return pReturnValue;
			}
			else if ( ( pNextChunk != mpTopChunk ) && !GetChunkIsInUse( pNextChunk ) && ( ( nNewChunkSize = nOldChunkSize + GetChunkSize( pNextChunk ) ) >= nNewRequiredSize ) )
			{
				pNewChunk = pOldChunk;
				UnlinkChunk( pNextChunk );
			}
			else
			{
				pReturnValue = MallocInternal( nNewRequiredSize - kMinAlignmentMask, nAllocationFlags );

				if ( pReturnValue )
				{
					pNewChunk = GetChunkPtrFromDataPtr( pReturnValue );
					nNewChunkSize = GetChunkSize( pNewChunk );

					if ( pNewChunk == pNextChunk )
					{
						nNewChunkSize += nOldChunkSize;
						pNewChunk = pOldChunk;
					}
					else
					{
						if ( ( nOldChunkSize - kSizeTypeSize ) > 32 )
							memcpy( pReturnValue, p, nOldChunkSize - kSizeTypeSize );
						else
						{
							size_type *pTo = (size_type *)pReturnValue;
							const size_type *pFrom = (const size_type *)p;

							switch ( ( nOldChunkSize - kSizeTypeSize ) / kSizeTypeSize )
							{
								case 8: *pTo++ = *pFrom++;
								case 7: *pTo++ = *pFrom++;
								case 6: *pTo++ = *pFrom++;
								case 5: *pTo++ = *pFrom++;
								case 4: *pTo++ = *pFrom++;
								case 3: *pTo++ = *pFrom++;
								case 2: *pTo++ = *pFrom++;
								case 1: *pTo++ = *pFrom;
							}
						}

						FreeInternal( p );
						pReturnValue = GetDataPtrFromChunkPtr( pNewChunk );
						return pReturnValue;
					}
				}
				else
					return NULL;
			}
		}

		nRemainderChunkSize = nNewChunkSize - nNewRequiredSize;

		if ( nRemainderChunkSize < kMinChunkSize )
		{
			SetChunkSizePreserveFlags( pNewChunk, nNewChunkSize );
			SetChunkInUseOffset( pNewChunk, nNewChunkSize );
		}
		else
		{
			pRemainder = GetChunkAtOffset( pNewChunk, nNewRequiredSize );
			SetChunkSizePreserveFlags( pNewChunk, nNewRequiredSize );
			pRemainder->mnSize = nRemainderChunkSize | kChunkFlagPrevInUse;
			SetNextChunkPrevSize( pRemainder, nRemainderChunkSize );
			SetChunkInUseOffset( pRemainder, nRemainderChunkSize );

			const HeapValidationLevel savedHeapValidationLevel = mAutoHeapValidationLevel;
			mAutoHeapValidationLevel = kHeapValidationLevelNone;
			FreeInternal( GetDataPtrFromChunkPtr( pRemainder ) );
			mAutoHeapValidationLevel = savedHeapValidationLevel;
		}

		pReturnValue = GetDataPtrFromChunkPtr( pNewChunk );
	}
	else
	{
		if ( ( nNewRequiredSize + kSizeTypeSize ) <= nOldChunkSize )
			pReturnValue = p;
		else
		{
			pReturnValue = MallocInternal( nNewRequiredSize - kMinAlignmentMask, nAllocationFlags );

			if ( pReturnValue )
			{
				memcpy( pReturnValue, p, nOldChunkSize - ( 2 * kSizeTypeSize ) );
				FreeInternal( p );
			}
		}
	}

	return pReturnValue;
}

void *EA::Allocator::GeneralAllocator::Calloc( size_t nElementCount, size_t nElementSize, int nAllocationFlags )
{
	void *pReturnValue;

	{
		PPMAutoMutex autoMutex( mpMutex );
		pReturnValue = CallocInternal( nElementCount, nElementSize, nAllocationFlags );
	}

	return pReturnValue;
}

void *EA::Allocator::GeneralAllocator::CallocInternal( size_t nElementCount, size_t nElementSize, int nAllocationFlags )
{
	void *const pReturnValue = MallocInternal( nElementCount * nElementSize, nAllocationFlags );

	if ( pReturnValue )
	{
		const Chunk *const pChunk = GetChunkPtrFromDataPtr( pReturnValue );
		const size_type nChunkSize = GetChunkSize( pChunk );

		if ( !GetChunkIsMMapped( pChunk ) )
		{
			if ( ( nChunkSize - kSizeTypeSize ) > 32 )
				memset( pReturnValue, 0, nChunkSize - kSizeTypeSize );
			else
			{
				size_type *pTo = (size_type *)pReturnValue;

				switch ( ( nChunkSize - kSizeTypeSize ) / kSizeTypeSize )
				{
					case 8: *pTo++ = 0;
					case 7: *pTo++ = 0;
					case 6: *pTo++ = 0;
					case 5: *pTo++ = 0;
					case 4: *pTo++ = 0;
					case 3: *pTo++ = 0;
					case 2: *pTo++ = 0;
					case 1: *pTo = 0;
				}
			}
		}
	}

	return pReturnValue;
}

void **EA::Allocator::GeneralAllocator::MallocMultiple( size_t nElementCount, size_t nElementSize, void *pResultArray[], int nAllocationFlags )
{
	void **pReturnValue;

	{
		PPMAutoMutex autoMutex( mpMutex );
		pReturnValue = MallocMultipleInternal( nElementCount, 1, &nElementSize, pResultArray, nAllocationFlags );
	}

	return pReturnValue;
}

void **EA::Allocator::GeneralAllocator::MallocMultiple( size_t nElementCount, const size_t nElementSizes[], void *pResultArray[], int nAllocationFlags )
{
	void **pReturnValue;

	{
		PPMAutoMutex autoMutex( mpMutex );
		pReturnValue = MallocMultipleInternal( nElementCount, nElementCount, nElementSizes, pResultArray, nAllocationFlags );
	}

	return pReturnValue;
}

void **EA::Allocator::GeneralAllocator::MallocMultipleInternal( size_t nElementCount, size_t nElementSizeCount, const size_t nElementSizes[], void *pResultArray[], int nAllocationFlags )
{
	size_t i;
	Chunk *pThisChunk;
	size_type nRequestSize;
	size_type nTotalElementSize;
	size_type nPointerArrayChunkSize;
	void *pBlock;
	void **ppPointerArray;
	size_type nRemainingSize;

	if ( pResultArray )
	{
		if ( nElementCount == 0 )
			return pResultArray;

		ppPointerArray = pResultArray;
		nPointerArrayChunkSize = 0;
	}
	else
	{
		if ( nElementCount == 0 )
		{
			pResultArray = (void **)MallocInternal( 0, nAllocationFlags );
			return pResultArray;
		}

		ppPointerArray = NULL;
		nPointerArrayChunkSize = GetChunkSizeFromDataSize( nElementCount * sizeof( void * ) );
	}

	for ( i = 0, nTotalElementSize = 0; i < nElementSizeCount; i++ )
		nTotalElementSize += GetChunkSizeFromDataSize( nElementSizes[i] );

	nRequestSize = nTotalElementSize + nPointerArrayChunkSize - kMinAlignmentMask;

	if ( GetFastBinChunksExist() )
		ClearFastBins();

	const int nMMapMaxAllowedSaved = mnMMapMaxAllowed;
	mnMMapMaxAllowed = 0;
	pBlock = MallocInternal( nRequestSize, nAllocationFlags );
	mnMMapMaxAllowed = nMMapMaxAllowedSaved;

	if ( pBlock )
	{
		pThisChunk = GetChunkPtrFromDataPtr( pBlock );
		nRemainingSize = GetChunkSize( pThisChunk );

		if ( !ppPointerArray )
		{
			Chunk *const pArrayChunk = GetChunkAtOffset( pThisChunk, nTotalElementSize );

			ppPointerArray = (void **)GetDataPtrFromChunkPtr( pArrayChunk );
			pArrayChunk->mnSize = ( nRemainingSize - nTotalElementSize ) | kChunkFlagPrevInUse;
			nRemainingSize = nTotalElementSize;
		}

		for ( i = 0; ; i++ )
		{
			ppPointerArray[i] = GetDataPtrFromChunkPtr( pThisChunk );

			if ( i < ( nElementCount - 1 ) )
			{
				// SDK bug: reads a size for every element, past the one size that MallocMultiple passes with nElementSizeCount 1.
				nRequestSize = GetChunkSizeFromDataSize( nElementSizes[i] );
				nRemainingSize -= nRequestSize;
				pThisChunk->mnSize = nRequestSize | kChunkFlagPrevInUse;
				pThisChunk = GetChunkAtOffset( pThisChunk, nRequestSize );
			}
			else
			{
				pThisChunk->mnSize = nRemainingSize | kChunkFlagPrevInUse;
				break;
			}
		}
	}
	else
		ppPointerArray = NULL;

	return ppPointerArray;
}

void EA::Allocator::GeneralAllocator::ClearCache()
{
	PPMAutoMutex autoMutex( mpMutex );
	ClearFastBins();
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

size_t EA::Allocator::GeneralAllocator::GetUsableSize( const void *p ) const
{
	PPMAutoMutex autoMutex( mpMutex );

	if ( p )
	{
		const Chunk *const pChunk = GetChunkPtrFromDataPtr( p );
		const size_type nChunkSize = GetChunkSize( pChunk );

		if ( GetChunkIsMMapped( pChunk ) )
			return nChunkSize - ( 2 * kSizeTypeSize );
		else if ( GetChunkIsInUse( pChunk ) )
			return nChunkSize - kSizeTypeSize;
	}

	return 0;
}

size_t EA::Allocator::GeneralAllocator::GetBlockSize( const void *p, bool bNetSize ) const
{
	PPMAutoMutex autoMutex( mpMutex );
	const Chunk *const pChunk = GetChunkPtrFromDataPtr( p );
	const size_type nChunkSize = GetChunkSize( pChunk );

	return nChunkSize;
}

size_t EA::Allocator::GeneralAllocator::GetLargestFreeBlock( bool bClearCache )
{
	PPMAutoMutex autoMutex( mpMutex );
	size_type nLargestBlockSize = 0;

	if ( mpTopChunk )
	{
		if ( bClearCache )
			ClearFastBins();

		nLargestBlockSize = GetChunkSize( mpTopChunk );

		for ( size_t i = ( kBinCount * 2 ) - 2; i >= 2; i -= 2 )
		{
			const Chunk *const pChunk = mpBinArray[i];

			if ( pChunk->mpNextChunk != pChunk )
			{
				const size_type nChunkSize = GetChunkSize( pChunk );

				if ( nChunkSize > nLargestBlockSize )
					nLargestBlockSize = nChunkSize;
				break;
			}
		}

		Chunk *const pUnsortedBin = GetUnsortedBin();

		for ( const Chunk *pChunk = pUnsortedBin->mpNextChunk; pChunk != pUnsortedBin; pChunk = pChunk->mpNextChunk )
		{
			const size_type nChunkSize = GetChunkSize( pChunk );

			if ( nChunkSize > nLargestBlockSize )
				nLargestBlockSize = nChunkSize;
		}

		if ( !bClearCache && ( nLargestBlockSize < mnMaxFastBinChunkSize ) )
		{
			for ( int i = kFastBinCount - 1; i >= 0; i-- )
			{
				const Chunk *const pChunk = mpFastBinArray[i];

				if ( pChunk )
				{
					const size_type nChunkSize = GetChunkSize( pChunk );

					if ( nChunkSize > nLargestBlockSize )
						nLargestBlockSize = nChunkSize;
					break;
				}
			}
		}
	}

	return nLargestBlockSize;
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

		Chunk *const pChunk = AddCoreInternal( nSize );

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
			else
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
		pChunk = AddCoreInternal( nMinSize );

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

EA::Allocator::GeneralAllocator::Chunk *EA::Allocator::GeneralAllocator::AddCoreInternal( size_t nMinSize )
{
	int nFlags = kChunkFlagPrevInUse;

	nMinSize = AlignUp( nMinSize, mnPageSize );

	size_type nCoreSize = nMinSize;

	if ( nCoreSize < mnNewCoreSize )
		nCoreSize = AlignUp( mnNewCoreSize, mnPageSize );

	size_type nReservedSize = AlignUp( nCoreSize, 65536 );
	void *pCore = VirtualAlloc( NULL, nReservedSize, MEM_RESERVE, PAGE_READWRITE );

	if ( pCore )
	{
		size_type nCommitSize = nMinSize;

		if ( nCommitSize < mnCoreIncrementSize )
			nCommitSize = AlignUp( mnCoreIncrementSize, mnPageSize );

		if ( nCommitSize > nReservedSize )
			nCommitSize = nReservedSize;

		pCore = VirtualAlloc( pCore, nCommitSize, MEM_COMMIT, PAGE_READWRITE );
		nCoreSize = nCommitSize;
	}

	if ( !pCore )
	{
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

		if ( mpHighFence && !GetCoreIsContiguous() )
		{
			mpHighFence = NULL;
			mbHighFenceInternallyDisabled = true;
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
			// SDK bug: MEM_RELEASE takes a size of 0; with the reserved size VirtualFree fails and the core stays reserved.
			VirtualFree( pCoreBlock, pCoreBlock->mnReservedSize, MEM_RELEASE );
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
