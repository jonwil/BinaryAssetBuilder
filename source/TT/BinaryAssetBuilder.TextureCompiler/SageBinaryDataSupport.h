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

struct SageTime { float_t Value; };

struct TimeTag {};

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

namespace SageMathOnly
{
	namespace Math
	{
		struct Vector2 { float_t x, y; };
		struct Vector3 { float_t x, y, z; };
		struct Vector4 { float_t x, y, z, w; };
		struct Quaternion { float_t x, y, z, w; };
	}
}

struct TextureFileData
{
	void *m_Data;
	size_t m_DataSize;
};
