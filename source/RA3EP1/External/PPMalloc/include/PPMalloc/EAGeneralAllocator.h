#pragma once

#include <stddef.h>

void *PPMMutexCreate( void *pData );
void PPMMutexDestroy( void *pMutex );
int PPMMutexLock( void *pMutex );
int PPMMutexUnlock( void *pMutex );
int PPMMutexGetLockCount( const void *pMutex );

namespace EA
{
namespace Allocator
{

void PPM_DebugBreak();
void TraceFunctionDefault( const char *pTraceText, void *pContext );
size_t GetPageSize();

class GeneralAllocator
{
public:
	typedef size_t size_type;

	static const int kTypeId = 0x34ab224b;

	enum AllocationFlags
	{
		kAllocationFlagNone = 0x00000000,
		kAllocationFlagLow = 0x00000000,
		kAllocationFlagHigh = 0x00000001,
		kAllocationFlagPerm = 0x00000001,
		kAllocationFlagEndFit = 0x00000002,
		kAllocationFlagBestFit = 0x00000004,
		kAllocationFlagMMap = 0x00000008,
		kAllocationFlagUseLow = 0x00000100,
		kAllocationFlagUseTop = 0x00000200,
		kAllocationFlagForceAlignment = 0x00000400,
		kAllocationFlagReserved = 0xff000000,
		kAllocationFlagRetry = 0x40000000,
		kAllocationFlagInternal = 0x80000000
	};

	enum Alignment
	{
		kAlignmentMin = 8,
		kAlignmentMax = 65536,
		kAlignmentOffsetMin = 8,
		kAlignmentOffsetMax = 65536
	};

	typedef size_t ( *CoreFreeFunction )( GeneralAllocator *pGeneralAllocator, void *pCore, size_t nSize, void *pContext );

	GeneralAllocator( void *pInitialCore = NULL, size_t nInitialCoreSize = 0, bool bShouldFreeInitialCore = true, bool bShouldTrimInitialCore = false, CoreFreeFunction pInitialCoreFreeFunction = NULL, void *pInitialCoreFreeFunctionContext = NULL );
	~GeneralAllocator();

	bool Init( void *pInitialCore = NULL, size_t nInitialCoreSize = 0, bool bShouldFreeInitialCore = true, bool bShouldTrimInitialCore = false, CoreFreeFunction pInitialCoreFreeFunction = NULL, void *pInitialCoreFreeFunctionContext = NULL );
	bool Shutdown();

	void *Malloc( size_t nSize, int nAllocationFlags = 0 );
	void Free( void *p );
	void *MallocAligned( size_t nSize, size_t nAlignment, size_t nAlignmentOffset = 0, int nAllocationFlags = 0 );

	bool AddCore( void *pCore, size_t nSize, bool bShouldFreeCore = false, bool bShouldTrimCore = false, CoreFreeFunction pCoreFreeFunction = NULL, void *pCoreFreeFunctionContext = NULL );
	size_t TrimCore( size_t nPadding );

	typedef bool ( *MallocFailureFunction )( GeneralAllocator *pGeneralAllocator, size_t nMallocRequestedSize, size_t nAllocatorRequestedSize, void *pContext );

	struct AssertionFailureInfo
	{
		const GeneralAllocator *mpGeneralAllocator;
		const char *mpExpression;
		int mnErrorId;
		const char *mpDescription;
		const void *mpData;
		const void *mpExtra;
	};

	typedef void ( *AssertionFailureInfoFunction )( const AssertionFailureInfo *pInfo, void *pContext );

	enum HookType
	{
		kHookTypeMalloc,
		kHookTypeFree,
		kHookTypeCoreAlloc,
		kHookTypeCoreFree
	};

	enum HookSubType
	{
		kHookSubTypeNone,
		kHookSubTypeMalloc,
		kHookSubTypeCalloc,
		kHookSubTypeRealloc,
		kHookSubTypeMallocAligned,
		kHookSubTypeMallocMultiple1,
		kHookSubTypeMallocMultiple2
	};

	struct HookInfo
	{
		GeneralAllocator *mpGeneralAllocator;
		bool mbEntry;
		HookType mHookType;
		HookSubType mHookSubType;
		size_t mnSizeInputTotal;
		const void *mpDataInput;
		size_t mnCountInput;
		size_t mnSizeInput;
		const size_t *mpSizeInputArray;
		size_t mnAlignmentInput;
		int mnAllocationFlags;
		void *mpDataOutput;
		void **mpArrayOutput;
		size_t mnSizeOutput;
	};

	typedef void ( *HookFunction )( const HookInfo *pHookInfo, void *pContext );

	enum Option
	{
		kOptionNone = 0,
		kOptionEnableThreadSafety = 1,
		kOptionEnableHighAllocation = 2,
		kOptionEnableSystemAlloc = 3,
		kOptionNewCoreSize = 4,
		kOptionCoreIncrementSize = 5,
		kOptionMaxFastBinRequestSize = 6,
		kOptionTrimThreshold = 7,
		kOptionTopPad = 8,
		kOptionMMapThreshold = 9,
		kOptionMMapMaxAllowed = 10,
		kOptionMMapTopDown = 11,
		kOptionTraceInternalMemory = 12,
		kOptionMaxMallocFailureCount = 13
	};

	void SetOption( int option, int nValue );

	typedef void ( *InitCallbackFunction )( GeneralAllocator *pGeneralAllocator, bool bInit, void *pContext );

	struct InitCallbackNode
	{
		InitCallbackFunction mpInitCallbackFunction;
		void *mpContext;
		InitCallbackNode *mpNext;
	};

	typedef void ( *TraceFunction )( const char *pTraceText, void *pContext );

	enum HeapValidationLevel
	{
		kHeapValidationLevelNone,
		kHeapValidationLevelBasic,
		kHeapValidationLevelDetail,
		kHeapValidationLevelFull
	};

	enum AddressType
	{
		kAddressTypeOwned = -1,
		kAddressTypeAllocated = 0,
		kAddressTypeSpecific = 1
	};

	enum BlockType
	{
		kBlockTypeNone = 0,
		kBlockTypeInvalid = 1,
		kBlockTypeAllocated = 2,
		kBlockTypeFree = 4,
		kBlockTypeCore = 8,
		kBlockTypeInternal = 16,
		kBlockTypeAll = kBlockTypeInvalid | kBlockTypeAllocated | kBlockTypeFree | kBlockTypeCore | kBlockTypeInternal
	};

	struct BlockInfo
	{
		const void *mpCore;
		const void *mpBlock;
		size_t mnBlockSize;
		const void *mpData;
		size_t mnDataSize;
		char mBlockType;
		bool mbMemoryMapped;
	};

	struct SnapshotImage
	{
		unsigned __int64 mData[32];
	};

	typedef bool ( *HeapReportFunction )( const BlockInfo *pBlockInfo, void *pContext );

protected:
	struct Chunk
	{
		size_type mnPriorSize;
		size_type mnSize;
		Chunk *mpPrevChunk;
		Chunk *mpNextChunk;
	};

	struct CoreBlock
	{
		char *mpCore;
		size_type mnSize;
		size_type mnReservedSize;
		bool mbMMappedMemory;
		bool mbShouldFree;
		bool mbShouldFreeOnShutdown;
		bool mbShouldTrim;
		CoreFreeFunction mpCoreFreeFunction;
		void *mpCoreFreeFunctionContext;
		CoreBlock *mpPrevCoreBlock;
		CoreBlock *mpNextCoreBlock;
	};

	struct Snapshot
	{
		enum
		{
			kSnapshotMagicNumber = 0x534e4150
		};

		int mnMagicNumber;
		size_t mnSizeOfThis;
		int mnBlockTypeFlags;
		bool mbUserAllocated;
		bool mbReport;
		bool mbDynamic;
		const CoreBlock *mpCurrentCoreBlock;
		const Chunk *mpCurrentChunk;
		const Chunk *mpCurrentMChunk;
		size_t mnBlockInfoCount;
		size_t mnBlockInfoIndex;
		BlockInfo mBlockInfo[1];

	};

	enum Constants
	{
		kSizeTypeSize = sizeof( size_type ),
		kChunkInternalHeaderSize = 2 * kSizeTypeSize,
		kFenceChunkSize = 2 * kSizeTypeSize,
		kDoubleFenceChunkSize = 2 * kFenceChunkSize,
		kMinAlignment = 2 * kSizeTypeSize,
		kMinAlignmentMask = kMinAlignment - 1,
		kMinChunkSize = 16,
		kMinAllocSize = ( kMinChunkSize + kMinAlignmentMask ) & ~kMinAlignmentMask,
		kMaxAllocSize = 239,
		kChunkListPointersSize = 2 * sizeof( Chunk * ),
		kFastBinConsolidationThreshold = 65536,
		kFastBinDefaultMaxDataSize = 64,
		kFastBinMaxDataSize = 80,
		kFastBinChunkSizeMax = kFastBinMaxDataSize + kSizeTypeSize + kMinAlignmentMask & ~kMinAlignmentMask,
		kFastBinChunkSizeMin = kMinChunkSize,
		kFastBinChunkSizeIncrement = 8,
		kFastBinChunkSizeShift = 3,
		kFastBinIndexMin = 2,
		kFastBinCount = ( kFastBinChunkSizeMax >> kFastBinChunkSizeShift ) - kFastBinIndexMin + 1,
		kFlagFastBinChunksExist = 1,
		kBinCount = 128,
		kSmallBinCount = 64,
		kSmallBinSizeIncrement = kMinAlignment,
		kLargeBinMinChunkSize = kSmallBinCount * kSmallBinSizeIncrement,
		kMinSortedBinChunkSize = kLargeBinMinChunkSize,
		kBinBitmapShift = 5,
		kBitsPerBinBitmapWord = 1 << kBinBitmapShift,
		kBinBitmapWordCount = kBinCount / kBitsPerBinBitmapWord,
		kDefaultTrimThreshold = 256 * 1024,
		kDefaultTopPad = 64 * 1024,
		kDefaultMMapThreshold = 128 * 1024,
		kDefaultMMapMaxCount = 65536,
		kDefaultMMapAsCoreSize = 1024 * 1024,
		kChunkFlagPrevInUse = 0x1,
		kChunkFlagMMapped = 0x2,
		kChunkFlagInternal = 0x4,
		kChunkFlagFastBin = 0x80000000,
		kChunkFlagAll = kChunkFlagPrevInUse | kChunkFlagMMapped | kChunkFlagInternal | kChunkFlagFastBin,
		kChunkSizeMask = ~kChunkFlagAll
	};

	enum DataType
	{
		kDataTypeBinary,
		kDataTypeChar,
		kDataTypeWChar
	};

	enum BinType
	{
		kBinTypeNone,
		kBinTypeFast,
		kBinTypeNormal,
		kBinTypeTop
	};

	enum NotifyInitState
	{
		kNotifyInitStateInit,
		kNotifyInitStateShutdown
	};

	struct PPMAutoMutex
	{
		PPMAutoMutex( void *pMutex ) : mpMutex( pMutex )
		{
			if ( mpMutex )
				PPMMutexLock( mpMutex );
		}

		~PPMAutoMutex()
		{
			if ( mpMutex )
				PPMMutexUnlock( mpMutex );
		}

		void *mpMutex;
	};

	void *MallocInternal( size_t nSize, int nAllocationFlags );
	void FreeInternal( void *p );
	void *MallocAlignedInternal( size_t nSize, size_t nAlignment, size_t nAlignmentOffset, int nAllocationFlags );

	Chunk *ExtendCoreInternal( size_t nMinSize );
	Chunk *AddCoreInternal( size_t nMinSize, bool bCommitAll );
	void *AllocateChunk( Chunk *pChunk, size_type nChunkSize, size_type nRequiredSize );
	void InsertChunkInBin( Chunk *pChunk, size_type nChunkSize, bool bUnlink );
	Chunk *GetAlignedChunk( Chunk *pChunk, size_type nSize, size_type nAlignment, size_type nAlignmentOffset, Chunk **ppHighChunk );
	Chunk *SplitAlignedChunk( Chunk *pChunk, size_type nChunkSize, Chunk *pAlignedChunk, size_type nSize );
	bool FreeCore( CoreBlock *pCoreBlock, bool bInShutdown );
	void *MMapMalloc( size_type nSize );
	void *MMapAllocInternal( size_type nSize, size_type *pSizeAllocated );
	void MMapFreeInternal( void *pAddress, size_type nSize );
	void ClearFastBins();

	static int GetLargeBinIndexFromChunkSize( size_type nSize );
	bool GetChunkIsFenceChunk( const Chunk *pChunk ) const;
	void AdjustHighFence();
	void SetNewTopChunk( Chunk *pChunk, bool bFreeOldTopChunk );
	void AdjustTopChunk( Chunk *pChunk, size_type nChunkSize );
	bool ChunkMatchesLowHigh( int bHigh, const Chunk *pChunk, size_type nChunkSize ) const;
	static void SetFencepostAfterChunk( const Chunk *pChunk, size_type nChunkSize );
	static void AddDoubleFencepost( Chunk *pChunk, int nPrevChunkFlags );
	static Chunk *MakeChunkFromCore( void *pCore, size_t nCoreSize, int nFlags );

	void LinkCoreBlock( CoreBlock *pCoreBlock, CoreBlock *pNext );
	void UnlinkCoreBlock( CoreBlock *pCoreBlock );
	CoreBlock *FindCoreBlockForAddress( const void *pAddress ) const;

	static void AssertionFailureFunctionDefault( const AssertionFailureInfo *pInfo, void *pContext );

	static size_type AlignUp( size_type n, size_type nAlignment )
	{
		return ( n + ( nAlignment - 1 ) ) & ~( nAlignment - 1 );
	}

	static void *GetDataPtrFromChunkPtr( const Chunk *pChunk )
	{
		return (char *)pChunk + kChunkInternalHeaderSize;
	}

	static Chunk *GetChunkPtrFromDataPtr( const void *pData )
	{
		return (Chunk *)( (char *)pData - kChunkInternalHeaderSize );
	}

	static Chunk *GetMMapChunkFromMMapListChunk( const Chunk *pChunk )
	{
		return (Chunk *)( (char *)pChunk - pChunk->mnPriorSize );
	}

	int GetFastBinChunksExist() const
	{
		return (int)( mnMaxFastBinChunkSize & kFlagFastBinChunksExist );
	}

	void SetFastBinChunksExist( bool bExist )
	{
		if ( bExist )
			mnMaxFastBinChunkSize |= kFlagFastBinChunksExist;
		else
			mnMaxFastBinChunkSize &= ~kFlagFastBinChunksExist;
	}

	Chunk *GetBin( int nIndex ) const
	{
		return (Chunk *)( (char *)&mpBinArray[nIndex << 1] - kChunkListPointersSize );
	}

	Chunk *GetUnsortedBin()
	{
		return GetBin( 1 );
	}

	Chunk *GetInitialTopChunk()
	{
		return GetUnsortedBin();
	}

	static size_type GetChunkSize( const Chunk *pChunk )
	{
		return pChunk->mnSize & kChunkSizeMask;
	}

	static Chunk *GetChunkAtOffset( const Chunk *pChunk, int nOffset )
	{
		return (Chunk *)( (char *)pChunk + nOffset );
	}

	static Chunk *GetNextChunk( const Chunk *pChunk )
	{
		return (Chunk *)( (char *)pChunk + GetChunkSize( pChunk ) );
	}

	static int GetPrevChunkIsInUse( const Chunk *pChunk )
	{
		return pChunk->mnSize & kChunkFlagPrevInUse;
	}

	static int GetChunkIsInUse( const Chunk *pChunk )
	{
		return GetPrevChunkIsInUse( GetNextChunk( pChunk ) );
	}

	static int GetChunkInUseOffset( const Chunk *pChunk, int nOffset )
	{
		return ( (const Chunk *)( (const char *)pChunk + nOffset ) )->mnSize & kChunkFlagPrevInUse;
	}

	static void SetChunkInUseOffset( Chunk *pChunk, int nOffset )
	{
		( (Chunk *)( (char *)pChunk + nOffset ) )->mnSize |= kChunkFlagPrevInUse;
	}

	static void ClearChunkInUseOffset( Chunk *pChunk, int nOffset )
	{
		( (Chunk *)( (char *)pChunk + nOffset ) )->mnSize &= ~kChunkFlagPrevInUse;
	}

	static int GetChunkIsMMapped( const Chunk *pChunk )
	{
		return pChunk->mnSize & kChunkFlagMMapped;
	}

	static int GetChunkIsInternal( const Chunk *pChunk )
	{
		return pChunk->mnSize & kChunkFlagInternal;
	}

	static void SetChunkIsInternal( Chunk *pChunk )
	{
		pChunk->mnSize |= kChunkFlagInternal;
	}

	static int GetChunkIsFastBin( const Chunk *pChunk )
	{
		return pChunk->mnSize & kChunkFlagFastBin;
	}

	static Chunk *GetPrevChunk( const Chunk *pChunk )
	{
		return (Chunk *)( (char *)pChunk - pChunk->mnPriorSize );
	}

	static bool GetIsMinAligned( const void *p )
	{
		return ( (size_t)p & kMinAlignmentMask ) == 0;
	}

	static bool GetIsAligned( const void *p, size_t nAlignment )
	{
		return ( (size_t)p & ( nAlignment - 1 ) ) == 0;
	}

	bool GetCoreIsContiguous() const
	{
		return mHeadCoreBlock.mpNextCoreBlock == mHeadCoreBlock.mpPrevCoreBlock;
	}

	static void SetChunkSize( Chunk *pChunk, size_type nSize )
	{
		pChunk->mnSize = nSize;
	}

	static void SetChunkSizePreserveFlags( Chunk *pChunk, size_type nSize )
	{
		pChunk->mnSize = ( pChunk->mnSize & kChunkFlagAll ) | nSize;
	}

	static void SetNextChunkPrevSize( Chunk *pChunk, size_type nSize )
	{
		( (Chunk *)( (char *)pChunk + nSize ) )->mnPriorSize = nSize;
	}

	static void *GetPostHeaderPtrFromChunkPtr( const Chunk *pChunk )
	{
		return (char *)pChunk + kChunkInternalHeaderSize + kChunkListPointersSize;
	}

	static Chunk *GetLastChunkInBin( const Chunk *pBin )
	{
		return pBin->mpPrevChunk;
	}

	static Chunk *GetNextBin( const Chunk *pBin )
	{
		return (Chunk *)( (char *)pBin + kChunkListPointersSize );
	}

	static int GetBinBitmapWordFromBinIndex( int nIndex )
	{
		return nIndex >> kBinBitmapShift;
	}

	static int GetBinBitmapBitFromBinIndex( int nIndex )
	{
		return 1 << ( nIndex & ( kBitsPerBinBitmapWord - 1 ) );
	}

	int GetBinBitmapBit( int nIndex ) const
	{
		const int nWord = GetBinBitmapWordFromBinIndex( nIndex );
		const int nBit = GetBinBitmapBitFromBinIndex( nIndex );
		return mBinBitmap[nWord] & nBit;
	}

	static Chunk *GetFenceChunk( const CoreBlock *pCoreBlock )
	{
		return (Chunk *)( (char *)pCoreBlock + pCoreBlock->mnSize - kDoubleFenceChunkSize );
	}

	static void LinkChunk( Chunk *pChunk, Chunk *pPrevChunk, Chunk *pNextChunk )
	{
		pChunk->mpPrevChunk = pPrevChunk;
		pChunk->mpNextChunk = pNextChunk;
		pPrevChunk->mpNextChunk = pChunk;
		pNextChunk->mpPrevChunk = pChunk;
	}

	static void UnlinkChunk( Chunk *pChunk )
	{
		pChunk->mpPrevChunk->mpNextChunk = pChunk->mpNextChunk;
		pChunk->mpNextChunk->mpPrevChunk = pChunk->mpPrevChunk;
	}

	static bool SizeIsWithinSmallBinRange( size_type nSize )
	{
		return nSize < kLargeBinMinChunkSize;
	}

	static int GetSmallBinIndexFromChunkSize( size_type nSize )
	{
		return (int)( nSize >> 3 );
	}

	static int GetBinIndexFromChunkSize( size_type nSize )
	{
		if ( SizeIsWithinSmallBinRange( nSize ) )
			return GetSmallBinIndexFromChunkSize( nSize );
		return GetLargeBinIndexFromChunkSize( nSize );
	}

	static size_type GetFastBinIndexFromChunkSize( size_type nSize )
	{
		return ( nSize >> kFastBinChunkSizeShift ) - kFastBinIndexMin;
	}

	static size_type GetChunkSizeFromDataSize( size_type nDataSize )
	{
		const size_type nChunkSize = nDataSize + kSizeTypeSize + kMinAlignmentMask;
		if ( nChunkSize > kMinChunkSize )
			return nChunkSize & ~kMinAlignmentMask;
		return kMinChunkSize;
	}

	size_type GetMMapChunkSizeFromDataSize( size_type nDataSize ) const
	{
		const size_type nPageSizeMask = mnMMapPageSize - 1;
		return ( nDataSize + kChunkInternalHeaderSize + kMinAlignmentMask + sizeof( Chunk ) + nPageSizeMask ) & ~nPageSizeMask;
	}

	void SetMaxFastBinDataSize( size_type nSize );
	static void SetChunkIsInUse( Chunk *pChunk );
	void MarkBinBitmapBit( int nBinIndex );

protected:
	bool mbInitialized;
	size_type mnMaxFastBinChunkSize;
	Chunk *mpFastBinArray[kFastBinCount];
	Chunk *mpBinArray[kBinCount * 2];
	unsigned int mBinBitmap[kBinBitmapWordCount];
	Chunk *mpTopChunk;
	Chunk *mpLastRemainderChunk;
	CoreBlock mHeadCoreBlock;
	void *mpHighFence;
	bool mbHighFenceInternallyDisabled;
	bool mbSystemAllocEnabled;
	bool mbUseUnsortedBin;
	int mnCheckChunkReentrancyCount;
	unsigned char mcTraceFieldDelimiter;
	unsigned char mcTraceRecordDelimiter;
	HeapValidationLevel mAutoHeapValidationLevel;
	size_type mnAutoHeapValidationFrequency;
	size_type mnAutoHeapValidationEventCount;
	bool mbHeapValidationActive;
	int mnMMapCount;
	size_type mnMMapMallocTotal;
	int mnMMapMaxAllowed;
	size_type mnMMapThreshold;
	bool mbMMapTopDown;
	Chunk mHeadMMapChunk;
	MallocFailureFunction mpMallocFailureFunction;
	void *mpMallocFailureFunctionContext;
	size_type mnMaxMallocFailureCount;
	AssertionFailureInfoFunction mpAssertionFailureFunction;
	void *mpAssertionFailureFunctionContext;
	TraceFunction mpTraceFunction;
	void *mpTraceFunctionContext;
	size_type mnTrimThreshold;
	size_type mnTopPad;
	char *mpInitialTopChunk;
	size_type mnPageSize;
	size_type mnMMapPageSize;
	size_type mnNewCoreSize;
	size_type mnCoreIncrementSize;
	bool mbTraceInternalMemory;
	void *mpMutex;
	unsigned __int64 mpMutexData[4];
	unsigned char mnFillFree;
	unsigned char mnFillDelayedFree;
	unsigned char mnFillNew;
	unsigned char mnFillGuard;
	unsigned char mnFillUnusedCore;
	const char *mpName;
	char mNotifyInitState;

	static volatile InitCallbackNode *volatile mpInitCallbackNode;
};

}
}
