#pragma once

#include <stddef.h>

typedef float Real;
typedef int Int;
typedef unsigned int UnsignedInt;
typedef unsigned int UInt;
typedef unsigned short UnsignedShort;
typedef short Short;
typedef unsigned char UnsignedByte;
typedef char Byte;
typedef char Char;
typedef bool Bool;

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
		UnsignedInt m_length;
		const T *m_text;
	};

	typedef String<char> AnsiString;

	struct AssetId
	{
		UnsignedInt m_length;
		const char *m_text;
	};

	inline bool operator==( const AssetId &left, const AssetId &right )
	{
		return left.m_length == right.m_length && !strcmp( left.m_text, right.m_text );
	}

	template <class T>
	struct List
	{
		UnsignedInt m_count;
		T *m_items;

		UnsignedInt Count() const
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
	struct SizedList
	{
		UnsignedInt m_count;
		T *m_items;
	};

	template <class T, class Comparer>
	struct SortedList
	{
		UnsignedInt m_count;
		T *m_items;
	};

	template <class T, class Wrapper>
	struct AssetReference
	{
		union
		{
			UnsignedInt m_import;
			Wrapper *m_asset;
		};
	};

	struct DataBlob
	{
		void *m_data;
		UnsignedInt m_size;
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
	UnsignedInt m_InstanceId;
};

template <unsigned N, class E>
struct BitFlags
{
	enum
	{
		BitsInSpan = 32,
		NumSpans = ( N + ( BitsInSpan - 1 ) ) / BitsInSpan
	};

	UnsignedInt m_Value[ NumSpans ];
};

struct SageTime { Real Value; };
struct SageAngle { Real Value; };
struct StringHash { UnsignedInt m_Value; };

struct Color
{
	enum { Id = 0x9E3E975B };
	struct Components
	{
		UnsignedByte b, g, r, a;
	};

	union
	{
		Components components;
		UnsignedInt intColor;
	};
};

struct RGBColor
{
	enum { Id = 0xAEE762A5 };
	Real R, G, B;
};

struct RGBAColor : public RGBColor
{
	enum { Id = 0xD6EFF252 };
	Real A;
};

struct Coord2D
{
	enum { Id = 0xBA5E002D };
	Real x, y;
};

struct ICoord2D
{
	enum { Id = 0x1052EEB7 };
	Int x, y;
};

struct Coord3D
{
	enum { Id = 0xBA5E003D };
	Real x, y, z;
};

struct Vector2 { Real X, Y; };
#ifndef EA_VIEWER_ORIGINAL
struct Vector3 { Real X, Y, Z; };
struct Vector4 { Real X, Y, Z, W; };
#endif
struct Quaternion { Real X, Y, Z, W; };

struct PercentageTag {};
struct AngleTag {};
struct DurationTag {};
struct VelocityTag {};
struct StickyStringTag {};
struct PositiveNonZeroRealTag {};

struct W3DMeshVertexData
{
	Int m_NumVertices;
	Int m_SizeOfVertex;
	void *m_VertexBuffer;
	Relo::List< UnsignedByte > m_VertexDeclaration;
	Relo::List< UnsignedShort > m_BoneMappingTable;
};
