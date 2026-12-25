#pragma once

#include <EABase/eabase.h>

namespace AssetStream
{
	struct AssetIdInfo;
}

namespace SageBinaryData
{
	struct BaseAssetType
	{
		const AssetStream::AssetIdInfo *m_IdInfo;
	};

	struct BaseInheritableAsset : public BaseAssetType
	{
	};
}

namespace Relo
{
	struct DataBlob
	{
		void *m_data;
		uint32_t m_size;
	};

	template <class T>
	struct String
	{
		uint32_t m_length;
		const T *m_text;
	};

	typedef String<char> AnsiString;

	struct AssetId : public String<char>
	{
	};

	template <class T>
	struct List
	{
		uint32_t m_count;
		T *m_items;

		uint32_t Count() const
		{
			return m_count;
		}

		T *begin()
		{
			return m_items;
		}

		T *end()
		{
			return m_items + m_count;
		}
	};

	template <class T, class Wrapper>
	struct AssetReference
	{
		union
		{
			uint32_t m_import;
			Wrapper *m_asset;
		};
	};
}

template <class T>
struct TypedAssetId
{
	uint32_t m_InstanceId;
};

template <unsigned N, class E>
struct BitFlags
{
	enum
	{
		BitsInSpan = 32,
		NumSpans = ( N + ( BitsInSpan - 1 ) ) / BitsInSpan
	};

	uint32_t m_Value[ NumSpans ];
};

struct SageTime { float_t Value; };

typedef uint32_t StringHash;

struct TimeTag {};
struct DurationTag {};
struct PercentageTag {};
struct StringHashTag {};

struct RGBColor
{
	float_t red, green, blue;
};

struct RGBAColor
{
	float_t red, green, blue, alpha;
};

struct ICoord2D
{
	int32_t x, y;
};
