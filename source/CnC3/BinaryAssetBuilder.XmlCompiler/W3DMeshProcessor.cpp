#include <windows.h>
#include <set>
#include <xboxmath.h>

#include "Tracker.h"
#include "W3DMeshProcessor.h"

using namespace BinaryAssetBuilder::Core;

// The vertex declaration of Direct3D 9 for Windows, as the DirectX SDK's d3d9types.h declares it; the
// Xbox 360's of the same names are the XDK's.
namespace D3DWin
{

typedef enum _D3DDECLUSAGE
{
	D3DDECLUSAGE_POSITION = 0,
	D3DDECLUSAGE_BLENDWEIGHT,
	D3DDECLUSAGE_BLENDINDICES,
	D3DDECLUSAGE_NORMAL,
	D3DDECLUSAGE_PSIZE,
	D3DDECLUSAGE_TEXCOORD,
	D3DDECLUSAGE_TANGENT,
	D3DDECLUSAGE_BINORMAL,
	D3DDECLUSAGE_TESSFACTOR,
	D3DDECLUSAGE_POSITIONT,
	D3DDECLUSAGE_COLOR,
	D3DDECLUSAGE_FOG,
	D3DDECLUSAGE_DEPTH,
	D3DDECLUSAGE_SAMPLE
} D3DDECLUSAGE;

typedef enum _D3DDECLTYPE
{
	D3DDECLTYPE_FLOAT1 = 0,
	D3DDECLTYPE_FLOAT2 = 1,
	D3DDECLTYPE_FLOAT3 = 2,
	D3DDECLTYPE_FLOAT4 = 3,
	D3DDECLTYPE_D3DCOLOR = 4,
	D3DDECLTYPE_UBYTE4 = 5,
	D3DDECLTYPE_SHORT2 = 6,
	D3DDECLTYPE_SHORT4 = 7,
	D3DDECLTYPE_UBYTE4N = 8,
	D3DDECLTYPE_SHORT2N = 9,
	D3DDECLTYPE_SHORT4N = 10,
	D3DDECLTYPE_USHORT2N = 11,
	D3DDECLTYPE_USHORT4N = 12,
	D3DDECLTYPE_UDEC3 = 13,
	D3DDECLTYPE_DEC3N = 14,
	D3DDECLTYPE_FLOAT16_2 = 15,
	D3DDECLTYPE_FLOAT16_4 = 16,
	D3DDECLTYPE_UNUSED = 17
} D3DDECLTYPE;

typedef struct _D3DVERTEXELEMENT9
{
	WORD Stream;
	WORD Offset;
	BYTE Type;
	BYTE Method;
	BYTE Usage;
	BYTE UsageIndex;
} D3DVERTEXELEMENT9;

}

namespace W3DMeshProcessor
{

struct ConverterData
{
	ConverterData( Relo::Tracker &tracker ) :
		m_Tracker( tracker )
	{
	}

	std::vector<unsigned short> m_InverseBoneMappingTable;
	Relo::Tracker &m_Tracker;
};

typedef void ( *Converter )( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData );

struct DataHandler
{
	int m_Size;
	Converter m_Converter;
};

void CopyTexCoord( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		Vector2 *dest = (Vector2 *)destData;
		const Vector2 *src = (const Vector2 *)srcData;
		dest->X = converterData.m_Tracker.ByteSwapped( src->X );
		dest->Y = converterData.m_Tracker.ByteSwapped( (float)( 1.0 - src->Y ) );
		srcData += srcPitch;
		destData += destPitch;
	}
}

void CompressTexCoord( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		XMHALF2 *dest = (XMHALF2 *)destData;
		const Vector2 *src = (const Vector2 *)srcData;
		XMHALF2 texCoord( src->X, (float)( 1.0 - src->Y ) );
		dest->x = converterData.m_Tracker.ByteSwapped( texCoord.x );
		dest->y = converterData.m_Tracker.ByteSwapped( texCoord.y );
		srcData += srcPitch;
		destData += destPitch;
	}
}

static unsigned int ColorToByte( float value )
{
	return (unsigned int)( ( value > 1.0f ? 1.0f : value > 0.0f ? value : 0.0f ) * 255.0 );
}

void Vector4_To_D3DCOLOR( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		unsigned int *dest = (unsigned int *)destData;
		const Vector4 *src = (const Vector4 *)srcData;
		unsigned int r = ColorToByte( src->X );
		unsigned int g = ColorToByte( src->Y );
		unsigned int b = ColorToByte( src->Z );
		unsigned int a = ColorToByte( src->W );
		*dest = converterData.m_Tracker.ByteSwapped( ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b );
		srcData += srcPitch;
		destData += destPitch;
	}
}

void Vector3_To_Half4( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		XMHALF4 *dest = (XMHALF4 *)destData;
		const Vector3 *src = (const Vector3 *)srcData;
		XMHALF4 position( src->X, src->Y, src->Z, 0.0f );
		dest->x = converterData.m_Tracker.ByteSwapped( position.x );
		dest->y = converterData.m_Tracker.ByteSwapped( position.y );
		dest->z = converterData.m_Tracker.ByteSwapped( position.z );
		dest->w = converterData.m_Tracker.ByteSwapped( position.w );
		srcData += srcPitch;
		destData += destPitch;
	}
}

void Float_To_Half( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		HALF *dest = (HALF *)destData;
		const float *src = (const float *)srcData;
		*dest = converterData.m_Tracker.ByteSwapped( XMConvertFloatToHalf( *src ) );
		srcData += srcPitch;
		destData += destPitch;
	}
}

template <class T>
void CopyDirect( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	ASSERT_THROW( !converterData.m_Tracker.IsBigEndian() );
	for ( ; numElements; --numElements )
	{
		*(T *)destData = *(const T *)srcData;
		srcData += srcPitch;
		destData += destPitch;
	}
}

void ConvertBlendIndex( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		unsigned short srcIndex = *(const unsigned short *)srcData;
		ASSERT_THROW( srcIndex < converterData.m_InverseBoneMappingTable.size() );
		*destData = converterData.m_InverseBoneMappingTable[srcIndex];
		srcData += srcPitch;
		destData += destPitch;
	}
}

void CompressNormalizedDirection( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		XMDECN4 *dest = (XMDECN4 *)destData;
		const Vector3 *src = (const Vector3 *)srcData;
		XMDECN4 direction( src->X, src->Y, src->Z, 0.0f );
		dest->v = converterData.m_Tracker.ByteSwapped( direction.v );
		srcData += srcPitch;
		destData += destPitch;
	}
}

const DataHandler DataHandlers_Windows[] =
{
	{ sizeof( Vector3 ), CopyDirect<Vector3> },
	{ sizeof( Vector3 ), CopyDirect<Vector3> },
	{ sizeof( Vector3 ), CopyDirect<Vector3> },
	{ sizeof( Vector3 ), CopyDirect<Vector3> },
	{ sizeof( Vector2 ), CopyTexCoord },
	{ sizeof( unsigned int ), Vector4_To_D3DCOLOR },
	{ sizeof( float ), CopyDirect<float> },
	{ sizeof( unsigned char ), ConvertBlendIndex }
};

const DataHandler DataHandlers_Xenon[] =
{
	{ sizeof( XMHALF4 ), Vector3_To_Half4 },
	{ sizeof( XMDECN4 ), CompressNormalizedDirection },
	{ sizeof( XMDECN4 ), CompressNormalizedDirection },
	{ sizeof( XMDECN4 ), CompressNormalizedDirection },
	{ sizeof( XMHALF2 ), CompressTexCoord },
	{ sizeof( unsigned int ), Vector4_To_D3DCOLOR },
	{ sizeof( HALF ), Float_To_Half },
	{ sizeof( unsigned char ), ConvertBlendIndex }
};

// Every channel is read for as many vertices as the first positions have.
static void CheckNumElements( unsigned int count, unsigned int numVertices, const char *channel )
{
	if ( count < numVertices )
		throw gcnew BinaryAssetBuilder::BinaryAssetBuilderException( BinaryAssetBuilder::ErrorCode::XmlFormattingError, "The mesh has {0} vertices but only {1} {2}.", numVertices, count, gcnew System::String( channel ) );
}

static void CheckVertexData( const SageBinaryData::W3DMeshPipelineVertexData &pipelineData )
{
	if ( !pipelineData.m_Vertices.m_count )
		throw gcnew BinaryAssetBuilder::BinaryAssetBuilderException( BinaryAssetBuilder::ErrorCode::XmlFormattingError, "The mesh has no vertices." );
	unsigned int numVertices = pipelineData.m_Vertices.m_items[0].m_V.m_count;
	for ( unsigned int i = 0; i < pipelineData.m_Vertices.m_count; ++i )
	{
		CheckNumElements( pipelineData.m_Vertices.m_items[i].m_V.m_count, numVertices, "positions for the second bone" );
	}
	for ( unsigned int i = 0; i < pipelineData.m_Normals.m_count; ++i )
	{
		CheckNumElements( pipelineData.m_Normals.m_items[i].m_N.m_count, numVertices, "normals" );
	}
	if ( pipelineData.m_VertexColors )
		CheckNumElements( pipelineData.m_VertexColors->m_C.m_count, numVertices, "colors" );
	if ( pipelineData.m_Tangents && pipelineData.m_Binormals )
	{
		CheckNumElements( pipelineData.m_Tangents->m_T.m_count, numVertices, "tangents" );
		CheckNumElements( pipelineData.m_Binormals->m_B.m_count, numVertices, "binormals" );
	}
	for ( unsigned int i = 0; i < pipelineData.m_TexCoords.m_count; ++i )
	{
		CheckNumElements( pipelineData.m_TexCoords.m_items[i].m_T.m_count, numVertices, "texture coordinates" );
	}
	for ( unsigned int i = 0; i < pipelineData.m_BoneInfluences.m_count; ++i )
	{
		CheckNumElements( pipelineData.m_BoneInfluences.m_items[i].m_I.m_count, numVertices, "bone influences" );
	}
	if ( pipelineData.m_BoneInfluences.m_count > pipelineData.m_Vertices.m_count )
		BinaryAssetBuilder::Core::Tracer::WriteLine( "Warning: The mesh has {0} bone influences for each vertex but only {1} positions. The other influences are left out.", pipelineData.m_BoneInfluences.m_count, pipelineData.m_Vertices.m_count );
}

void DetermineVertexDataContents( const SageBinaryData::W3DMeshPipelineVertexData &pipelineData, std::vector<DataMapping> &mappings )
{
	mappings.clear();
	for ( int i = 0; i < (int)pipelineData.m_Vertices.m_count; ++i )
	{
		mappings.push_back( DataMapping( UsageType_Position, i, pipelineData.m_Vertices.m_items[i].m_V.m_items, sizeof( Vector3 ) ) );
	}
	for ( int i = 0; i < (int)pipelineData.m_Normals.m_count; ++i )
	{
		mappings.push_back( DataMapping( UsageType_Normal, i, pipelineData.m_Normals.m_items[i].m_N.m_items, sizeof( Vector3 ) ) );
	}
	if ( pipelineData.m_VertexColors )
	{
		mappings.push_back( DataMapping( UsageType_Color, 0, pipelineData.m_VertexColors->m_C.m_items, sizeof( RGBAColor ) ) );
	}
	else
	{
		static Vector4 defaultColor = { 1.0f, 1.0f, 1.0f, 1.0f };
		mappings.push_back( DataMapping( UsageType_Color, 0, &defaultColor, 0 ) );
	}
	if ( pipelineData.m_Tangents && pipelineData.m_Binormals )
	{
		mappings.push_back( DataMapping( UsageType_Tangent, 0, pipelineData.m_Tangents->m_T.m_items, sizeof( Vector3 ) ) );
		mappings.push_back( DataMapping( UsageType_Binormal, 0, pipelineData.m_Binormals->m_B.m_items, sizeof( Vector3 ) ) );
	}
	for ( unsigned int i = 0; i < pipelineData.m_TexCoords.m_count; ++i )
	{
		mappings.push_back( DataMapping( UsageType_TexCoord, i, pipelineData.m_TexCoords.m_items[i].m_T.m_items, sizeof( Vector2 ) ) );
	}
	int numInfluences = min( pipelineData.m_Vertices.m_count, pipelineData.m_BoneInfluences.m_count );
	for ( int i = 0; i < numInfluences; ++i )
	{
		mappings.push_back( DataMapping( UsageType_BlendIndices, i, &pipelineData.m_BoneInfluences.m_items[i].m_I.m_items->m_Bone, sizeof( SageBinaryData::BoneInfluence ) ) );
	}
	if ( numInfluences > 1 )
	{
		for ( int i = 0; i < numInfluences; ++i )
		{
			mappings.push_back( DataMapping( UsageType_BlendWeight, i, &pipelineData.m_BoneInfluences.m_items[i].m_I.m_items->m_Weight, sizeof( SageBinaryData::BoneInfluence ) ) );
		}
	}
}

int DetermineVertexDataLayout( std::vector<DataMapping> &mappings, const DataHandler *dataHandlers, Relo::Tracker &tracker )
{
	int offset = 0;
	for ( std::vector<DataMapping>::iterator it = mappings.begin(); it != mappings.end(); ++it )
	{
		it->m_Offset = offset;
		if ( it->m_UsageType == UsageType_BlendIndices && tracker.IsBigEndian() )
			it->m_Offset = it->m_Offset - it->m_UsageIndex + ( 3 - it->m_UsageIndex );
		offset += dataHandlers[it->m_UsageType].m_Size;
		if ( it + 1 == mappings.end() || ( it + 1 )->m_UsageType != it->m_UsageType )
			offset = ( offset + 3 ) & ~3;
	}
	int vertexSize = offset;
	return vertexSize;
}

void ComputeBoneMappingTable( const SageBinaryData::W3DMeshPipelineVertexData &pipelineData, std::vector<unsigned short> &boneMappingTable, std::vector<unsigned short> &inverseBoneMappingTable )
{
	boneMappingTable.clear();
	inverseBoneMappingTable.clear();
	std::set<unsigned short> bones;
	for ( int i = 0; i < (int)pipelineData.m_BoneInfluences.m_count; ++i )
	{
		const Relo::List<SageBinaryData::BoneInfluence> &influences = pipelineData.m_BoneInfluences.m_items[i].m_I;
		for ( int j = 0; j < (int)influences.m_count; ++j )
		{
			bones.insert( influences.m_items[j].m_Bone );
		}
	}
	// The vertices hold the index into the table as one byte.
	if ( bones.size() > 256 )
		throw gcnew BinaryAssetBuilder::BinaryAssetBuilderException( BinaryAssetBuilder::ErrorCode::InvalidArgument, "The mesh uses {0} bones. The limit is 256.", (unsigned int)bones.size() );
	if ( !bones.empty() )
	{
		boneMappingTable.assign( bones.begin(), bones.end() );
		inverseBoneMappingTable.resize( *bones.rbegin() + 1, 0 );
		int index = 0;
		for ( std::set<unsigned short>::iterator bone = bones.begin(); bone != bones.end(); bone++, index++ )
		{
			ASSERT_THROW( *bone >= 0 && *bone < static_cast<int>(inverseBoneMappingTable.size()) );
			inverseBoneMappingTable[*bone] = index;
		}
	}
}

void BuildVertexDeclaration_Windows( const std::vector<DataMapping> &mappings, Relo::List<unsigned char> &declaration, Relo::Tracker &tracker )
{
	struct VertexDeclaration
	{
		D3DWin::D3DDECLUSAGE Usage;
		D3DWin::D3DDECLTYPE Type;
	};
	static const VertexDeclaration typeMapper[] =
	{
		{ D3DWin::D3DDECLUSAGE_POSITION, D3DWin::D3DDECLTYPE_FLOAT3 },
		{ D3DWin::D3DDECLUSAGE_NORMAL, D3DWin::D3DDECLTYPE_FLOAT3 },
		{ D3DWin::D3DDECLUSAGE_TANGENT, D3DWin::D3DDECLTYPE_FLOAT3 },
		{ D3DWin::D3DDECLUSAGE_BINORMAL, D3DWin::D3DDECLTYPE_FLOAT3 },
		{ D3DWin::D3DDECLUSAGE_TEXCOORD, D3DWin::D3DDECLTYPE_FLOAT2 },
		{ D3DWin::D3DDECLUSAGE_COLOR, D3DWin::D3DDECLTYPE_D3DCOLOR },
		{ D3DWin::D3DDECLUSAGE_BLENDWEIGHT, D3DWin::D3DDECLTYPE_FLOAT1 },
		{ D3DWin::D3DDECLUSAGE_BLENDINDICES, D3DWin::D3DDECLTYPE_D3DCOLOR }
	};

	std::vector<D3DWin::D3DVERTEXELEMENT9> elements;
	elements.reserve( 16 );
	D3DWin::D3DVERTEXELEMENT9 element = { 0, 0, 0, 0, 0, 0 };
	for ( std::vector<DataMapping>::const_iterator m = mappings.begin(); m != mappings.end(); ++m )
	{
		element.Usage = typeMapper[m->m_UsageType].Usage;
		element.UsageIndex = m->m_UsageIndex;
		element.Type = typeMapper[m->m_UsageType].Type;
		element.Offset = m->m_Offset;
		if ( m->m_UsageType == UsageType_BlendIndices || m->m_UsageType == UsageType_BlendWeight )
		{
			std::vector<DataMapping>::const_iterator m2;
			for ( m2 = m; m2 != mappings.end() && m2->m_UsageType == m->m_UsageType; m2++ );
			ASSERT_THROW( m2 - m <= 4 );
			if ( m->m_UsageType == UsageType_BlendWeight )
				element.Type = m2 - m - 1;
			m = m2 - 1;
		}
		elements.push_back( element );
	}
	D3DWin::D3DVERTEXELEMENT9 end = { 0xFF, 0, D3DWin::D3DDECLTYPE_UNUSED, 0, 0, 0 };
	elements.push_back( end );

	declaration.m_count = elements.size() * sizeof( D3DWin::D3DVERTEXELEMENT9 );
	tracker.Push( &declaration.m_items, declaration.m_count );
	memcpy( declaration.m_items, &elements.front(), declaration.m_count );
	tracker.Pop();
}

void BuildVertexData( const SageBinaryData::W3DMeshPipelineVertexData &pipelineData, W3DMeshVertexData &outputData, Relo::Tracker &tracker )
{
	TargetPlatform platform = TargetPlatform::Win32;
	if ( tracker.IsBigEndian() )
		platform = TargetPlatform::Xbox360;
	const DataHandler *dataHandlers = NULL;
	if ( platform == TargetPlatform::Win32 )
		dataHandlers = DataHandlers_Windows;
	else if ( platform == TargetPlatform::Xbox360 )
		dataHandlers = DataHandlers_Xenon;

	CheckVertexData( pipelineData );
	std::vector<DataMapping> mappings;
	DetermineVertexDataContents( pipelineData, mappings );
	int vertexSize = DetermineVertexDataLayout( mappings, dataHandlers, tracker );
	int numVertices = pipelineData.m_Vertices.m_items[0].m_V.m_count;
	ConverterData converterData( tracker );
	std::vector<unsigned short> boneMappingTable;
	ComputeBoneMappingTable( pipelineData, boneMappingTable, converterData.m_InverseBoneMappingTable );

	outputData.m_NumVertices = tracker.ByteSwapped( numVertices );
	outputData.m_SizeOfVertex = tracker.ByteSwapped( vertexSize );
	tracker.Push( &outputData.m_VertexBuffer, 1, numVertices * vertexSize );
	memset( outputData.m_VertexBuffer, 0, numVertices * vertexSize );
	for ( std::vector<DataMapping>::iterator it = mappings.begin(); it != mappings.end(); ++it )
	{
		dataHandlers[it->m_UsageType].m_Converter( numVertices, (const char *)it->m_SrcData, it->m_SrcDeltaToNextElement, (char *)outputData.m_VertexBuffer + it->m_Offset, vertexSize, converterData );
	}
	tracker.Pop();

	if ( platform == TargetPlatform::Win32 )
		BuildVertexDeclaration_Windows( mappings, outputData.m_VertexDeclaration, tracker );
	else if ( platform == TargetPlatform::Xbox360 )
		BuildVertexDeclaration_Xenon( mappings, outputData.m_VertexDeclaration, tracker );

	outputData.m_BoneMappingTable.m_count = tracker.ByteSwapped( boneMappingTable.size() );
	tracker.Push( &outputData.m_BoneMappingTable.m_items, boneMappingTable.size() );
	for ( unsigned int i = 0; i < boneMappingTable.size(); ++i )
	{
		outputData.m_BoneMappingTable.m_items[i] = tracker.ByteSwapped( boneMappingTable[i] );
	}
	tracker.Pop();
}

}
