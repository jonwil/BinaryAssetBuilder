#pragma once

#include "rw/audio/core/system.h"
#include "rw/audio/core/samplebuffer.h"

namespace rw
{
namespace audio
{
namespace core
{

class Decoder
{
public:
	typedef unsigned char RequestHandle;

	enum FeedType
	{
		FEEDTYPE_NEW,
		FEEDTYPE_CONTINUE
	};

	RequestHandle Feed( void *pSrc, int numSamples, FeedType feedType, int decoderSkip, void *pSeekData, int seekDataVersion );
	int Decode( SampleBuffer *pSampleBuffer, int numSamples );

	void Release()
	{
		if ( mpReleaseEvent )
		{
			mpReleaseEvent( this );
		}
		if ( mSampleBufferStorage )
		{
			System::GetInstance()->Free( mSampleBufferStorage );
		}
		System::GetInstance()->Delete( this );
	}

protected:
	struct RequestDesc
	{
		void *pSrc;
		void *pSeekData;
		int decoderSkip;
		int numSamples;
		unsigned char feedType;
		unsigned char seekDataVersion;
	};

	virtual void FeedEvent( RequestHandle requestHandle )
	{
	}

	virtual ~Decoder()
	{
	}

	System *GetSystem()
	{
		return mpSystemUseGetSystemAccessor;
	}

	unsigned int GetChannels()
	{
		return mNumChannels;
	}

	RequestDesc *GetCurrentRequestDesc()
	{
		RequestDesc *pRequestDesc = GetRequestDesc( mPrepareSlot );
		if ( !pRequestDesc->numSamples )
		{
			return 0;
		}
		AdvanceSlot( &mPrepareSlot );
		return pRequestDesc;
	}

	RequestDesc *GetDecodingRequestDesc()
	{
		RequestDesc *pRequestDesc = GetRequestDesc( mDecodeSlot );
		if ( !pRequestDesc->numSamples )
		{
			return 0;
		}
		return pRequestDesc;
	}

private:
	friend class DecoderExtended;
	friend class DecoderRegistry;

	void AdvanceDecodeState( int numSamples );

	void SetSystem( System *pSystem )
	{
		mpSystemUseGetSystemAccessor = pSystem;
	}

	RequestDesc *GetRequestDescArray()
	{
		return ( RequestDesc * )( ( char * )this + mRequestDescOffset );
	}

	RequestDesc *GetRequestDesc( unsigned int index )
	{
		RequestDesc *pRequestDescs = GetRequestDescArray();
		return &pRequestDescs[index];
	}

	void SetChannels( unsigned int numChannels )
	{
		mNumChannels = ( unsigned char )numChannels;
	}

	SampleBuffer *GetSampleBuffer()
	{
		return ( SampleBuffer * )( ( char * )this + mSampleBufferOffset );
	}

	RequestDesc *AdvanceSlot( unsigned char *pSlot )
	{
		( *pSlot )++;
		if ( *pSlot >= mMaxSlots )
		{
			*pSlot = 0;
		}
		return GetRequestDesc( *pSlot );
	}

	System *mpSystemUseGetSystemAccessor;
	void *mpDecoder;
	void ( *mpReleaseEvent )( Decoder *pDecoder );
	void *mSampleBufferStorage;
	int ( *mpDecodeEvent )( Decoder *pDecoder, SampleBuffer *pSampleBuffer, int numSamples );
	unsigned int mGuid;
	int mDecodeSlotSamplesDecoded;
	unsigned int mInstanceSize;
	unsigned int mRequestDescOffset;
	unsigned int mSampleBufferOffset;
	unsigned short mDecodedSamplesAvailable;
	unsigned char mNumChannels;
	unsigned char mFeedSlot;
	unsigned char mPrepareSlot;
	unsigned char mDecodeSlot;
	unsigned char mMaxSlots;
	unsigned char mIsBlockBased;
};

}
}
}
