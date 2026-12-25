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

	template <class T, int N>
	struct SizedList : public List<T>
	{
	};

	template <class T, class Comparer>
	struct SortedList : public List<T>
	{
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

	struct DataBlob
	{
		void *m_data;
		uint32_t m_size;
	};
}

struct TextureFileData
{
	void *m_Data;
	size_t m_DataSize;
};

template <class T>
struct TypedAssetId
{
	uint32_t m_InstanceId;
};

template <unsigned int N, class E>
struct BitFlags
{
	enum
	{
		BitsInSpan = 32,
		NumSpans = ( N + ( BitsInSpan - 1 ) ) / BitsInSpan
	};

	uint32_t m_Value[NumSpans];
};

typedef float_t SageTime;
typedef float_t SageAngle;
typedef uint32_t Color;
typedef uint32_t StringHash;

struct TimeTag {};
struct AngleTag {};
struct PercentageTag {};
struct VelocityTag {};
struct ColorTag {};
struct StringHashTag {};
struct DurationTag {};
struct PositiveNonZeroRealTag {};
struct VectorHack {};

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
		struct Vector2
		{
			float_t x, y;

			float_t &operator[]( int index )
			{
				return ( &x )[index];
			}
		};

		struct Vector3
		{
			float_t x, y, z;

			float_t &operator[]( int index )
			{
				return ( &x )[index];
			}
		};

		struct Vector4
		{
			float_t x, y, z, w;

			float_t &operator[]( int index )
			{
				return ( &x )[index];
			}
		};

		struct Quaternion
		{
			float_t x, y, z, w;

			float_t &operator[]( int index )
			{
				return ( &x )[index];
			}
		};
	}
}

struct W3DMeshVertexData
{
	int32_t m_NumVertices;
	int32_t m_SizeOfVertex;
	void *m_VertexBuffer;
	Relo::String<char> m_VertexDeclaration;
	Relo::List<uint16_t> m_BoneMappingTable;
};
