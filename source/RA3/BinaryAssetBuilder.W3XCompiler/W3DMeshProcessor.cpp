#include "Stdafx.h"

#include <windows.h>
#include <EASTL/set.h>
#include "RNA.h"
#include <xboxmath.h>

#include "Tracker.h"
#include "W3DMeshProcessor.h"

using namespace BinaryAssetBuilder::Core;
using namespace SageMathOnly::Math;

namespace W3DMeshProcessor
{

enum UsageType
{
	UsageType_Position,
	UsageType_Normal,
	UsageType_Tangent,
	UsageType_Binormal,
	UsageType_TexCoord,
	UsageType_Color,
	UsageType_BlendWeight,
	UsageType_BlendIndices
};

struct DataMapping
{
	DataMapping( UsageType usageType, int usageIndex, void *srcData, int srcDeltaToNextElement ) :
		m_UsageType( usageType ),
		m_UsageIndex( usageIndex ),
		m_SrcData( srcData ),
		m_SrcDeltaToNextElement( srcDeltaToNextElement ),
		m_Offset( 0 )
	{
	}

	UsageType m_UsageType;
	int m_UsageIndex;
	void *m_SrcData;
	int m_SrcDeltaToNextElement;
	int m_Offset;
};

struct ConverterData
{
	ConverterData( Relo::Tracker &tracker, Endian::EndianHelper &endian ) :
		m_Tracker( tracker ),
		m_Endian( endian )
	{
	}

	eastl::vector<unsigned short> m_InverseBoneMappingTable;
	Relo::Tracker &m_Tracker;
	Endian::EndianHelper &m_Endian;
};

typedef void ( *Converter )( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData );

struct DataHandler
{
	RNA::ElementNameE m_ElementName;
	RNA::ElementFormatE m_ElementFormat;
	int m_Size;
	Converter m_Converter;
};

void CopyTexCoord( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		Vector2 *dest = (Vector2 *)destData;
		const Vector2 *src = (const Vector2 *)srcData;
		dest->x = converterData.m_Endian.EndianToPlatform( src->x );
		dest->y = converterData.m_Endian.EndianToPlatform( (float)( 1.0 - src->y ) );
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
		XMHALF2 texCoord( src->x, (float)( 1.0 - src->y ) );
		dest->x = converterData.m_Endian.EndianToPlatform( texCoord.x );
		dest->y = converterData.m_Endian.EndianToPlatform( texCoord.y );
		srcData += srcPitch;
		destData += destPitch;
	}
}

void Vector4_To_UByte4N( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		XMUBYTEN4 *dest = (XMUBYTEN4 *)destData;
		const Vector4 *src = (const Vector4 *)srcData;
		XMUBYTEN4 color( src->x, src->y, src->z, src->w );
		*dest = XMUBYTEN4( converterData.m_Endian.EndianToPlatform( color.v ) );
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
		XMHALF4 position( src->x, src->y, src->z, 0.0f );
		dest->x = converterData.m_Endian.EndianToPlatform( position.x );
		dest->y = converterData.m_Endian.EndianToPlatform( position.y );
		dest->z = converterData.m_Endian.EndianToPlatform( position.z );
		dest->w = converterData.m_Endian.EndianToPlatform( position.w );
		srcData += srcPitch;
		destData += destPitch;
	}
}

template <class T>
void CopyDirect( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	ASSERT_THROW( !converterData.m_Endian.IsBigEndian() );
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

void ConvertBlendWeight( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		float weight = *(const float *)srcData;
		*(unsigned char *)destData = (unsigned char)( weight * 255.0 + 0.5 );
		srcData += srcPitch;
		destData += destPitch;
	}
}

void CompressNormalizedDirection( int numElements, const char *srcData, int srcPitch, char *destData, int destPitch, const ConverterData &converterData )
{
	for ( ; numElements; --numElements )
	{
		XMHENDN3 *dest = (XMHENDN3 *)destData;
		const Vector3 *src = (const Vector3 *)srcData;
		XMHENDN3 direction( src->x, src->y, src->z );
		dest->v = converterData.m_Endian.EndianToPlatform( direction.v );
		srcData += srcPitch;
		destData += destPitch;
	}
}

const DataHandler DataHandlers_Windows[] =
{
	{ RNA::ELEMENTNAME_POSITION, RNA::ELEMENTFORMAT_3F32, sizeof( Vector3 ), CopyDirect<Vector3> },
	{ RNA::ELEMENTNAME_NORMAL, RNA::ELEMENTFORMAT_3F32, sizeof( Vector3 ), CopyDirect<Vector3> },
	{ RNA::ELEMENTNAME_TANGENT, RNA::ELEMENTFORMAT_3F32, sizeof( Vector3 ), CopyDirect<Vector3> },
	{ RNA::ELEMENTNAME_BINORMAL, RNA::ELEMENTFORMAT_3F32, sizeof( Vector3 ), CopyDirect<Vector3> },
	{ RNA::ELEMENTNAME_TEXCOORD, RNA::ELEMENTFORMAT_2F32, sizeof( Vector2 ), CopyTexCoord },
	{ RNA::ELEMENTNAME_COLOR, RNA::ELEMENTFORMAT_4U8N, sizeof( XMUBYTEN4 ), Vector4_To_UByte4N },
	{ RNA::ELEMENTNAME_BLENDWEIGHT, RNA::ELEMENTFORMAT_4U8N, sizeof( unsigned char ), ConvertBlendWeight },
	{ RNA::ELEMENTNAME_BLENDINDICES, RNA::ELEMENTFORMAT_4U8, sizeof( unsigned char ), ConvertBlendIndex }
};

const DataHandler DataHandlers_Xenon[] =
{
	{ RNA::ELEMENTNAME_POSITION, RNA::ELEMENTFORMAT_4F16, sizeof( XMHALF4 ), Vector3_To_Half4 },
	{ RNA::ELEMENTNAME_NORMAL, RNA::ELEMENTFORMAT_3S11N, sizeof( XMHENDN3 ), CompressNormalizedDirection },
	{ RNA::ELEMENTNAME_TANGENT, RNA::ELEMENTFORMAT_3S11N, sizeof( XMHENDN3 ), CompressNormalizedDirection },
	{ RNA::ELEMENTNAME_BINORMAL, RNA::ELEMENTFORMAT_3S11N, sizeof( XMHENDN3 ), CompressNormalizedDirection },
	{ RNA::ELEMENTNAME_TEXCOORD, RNA::ELEMENTFORMAT_2F16, sizeof( XMHALF2 ), CompressTexCoord },
	{ RNA::ELEMENTNAME_COLOR, RNA::ELEMENTFORMAT_4U8N, sizeof( XMUBYTEN4 ), Vector4_To_UByte4N },
	{ RNA::ELEMENTNAME_BLENDWEIGHT, RNA::ELEMENTFORMAT_4U8N, sizeof( unsigned char ), ConvertBlendWeight },
	{ RNA::ELEMENTNAME_BLENDINDICES, RNA::ELEMENTFORMAT_4U8, sizeof( unsigned char ), ConvertBlendIndex }
};

const DataHandler DataHandlers_PS3[] =
{
	{ RNA::ELEMENTNAME_POSITION, RNA::ELEMENTFORMAT_4F16, sizeof( XMHALF4 ), Vector3_To_Half4 },
	{ RNA::ELEMENTNAME_NORMAL, RNA::ELEMENTFORMAT_3S11N, sizeof( XMHENDN3 ), CompressNormalizedDirection },
	{ RNA::ELEMENTNAME_TANGENT, RNA::ELEMENTFORMAT_3S11N, sizeof( XMHENDN3 ), CompressNormalizedDirection },
	{ RNA::ELEMENTNAME_BINORMAL, RNA::ELEMENTFORMAT_3S11N, sizeof( XMHENDN3 ), CompressNormalizedDirection },
	{ RNA::ELEMENTNAME_TEXCOORD, RNA::ELEMENTFORMAT_2F16, sizeof( XMHALF2 ), CompressTexCoord },
	{ RNA::ELEMENTNAME_COLOR, RNA::ELEMENTFORMAT_4U8N, sizeof( XMUBYTEN4 ), Vector4_To_UByte4N },
	{ RNA::ELEMENTNAME_BLENDWEIGHT, RNA::ELEMENTFORMAT_4U8N, sizeof( unsigned char ), ConvertBlendWeight },
	{ RNA::ELEMENTNAME_BLENDINDICES, RNA::ELEMENTFORMAT_4U8, sizeof( unsigned char ), ConvertBlendIndex }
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

void DetermineVertexDataContents( const SageBinaryData::W3DMeshPipelineVertexData &pipelineData, eastl::vector<DataMapping> &mappings )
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
	int numInfluences = eastl::min( pipelineData.m_Vertices.m_count, pipelineData.m_BoneInfluences.m_count );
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

int DetermineVertexDataLayout( eastl::vector<DataMapping> &mappings, const DataHandler *dataHandlers, Relo::Tracker &tracker, Endian::EndianHelper &endian, TargetPlatform platform )
{
	int offset = 0;
	for ( eastl::vector<DataMapping>::iterator it = mappings.begin(); it != mappings.end(); ++it )
	{
		it->m_Offset = offset;
		if ( ( it->m_UsageType == UsageType_BlendIndices || it->m_UsageType == UsageType_BlendWeight ) && endian.IsBigEndian() && platform != TargetPlatform::PlayStation3 )
			it->m_Offset = it->m_Offset - it->m_UsageIndex + ( 3 - it->m_UsageIndex );
		offset += dataHandlers[it->m_UsageType].m_Size;
		if ( it + 1 == mappings.end() || ( it + 1 )->m_UsageType != it->m_UsageType )
			offset = ( offset + 3 ) & ~3;
	}
	int vertexSize = offset;
	return vertexSize;
}

void ComputeBoneMappingTable( const SageBinaryData::W3DMeshPipelineVertexData &pipelineData, eastl::vector<unsigned short> &boneMappingTable, eastl::vector<unsigned short> &inverseBoneMappingTable )
{
	boneMappingTable.clear();
	inverseBoneMappingTable.clear();
	eastl::set<unsigned short> bones;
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
		boneMappingTable.clear();
		boneMappingTable.insert( boneMappingTable.begin(), bones.begin(), bones.end() );
		inverseBoneMappingTable.resize( *bones.rbegin() + 1, 0 );
		int index = 0;
		for ( eastl::set<unsigned short>::iterator bone = bones.begin(); bone != bones.end(); bone++, index++ )
		{
			ASSERT_THROW( *bone >= 0 && *bone < static_cast<int>(inverseBoneMappingTable.size()) );
			inverseBoneMappingTable[*bone] = index;
		}
	}
}

void BuildVertexDeclaration( const eastl::vector<DataMapping> &mappings, Relo::String<char> &declaration, const DataHandler *dataHandlers, Relo::Tracker &tracker, TargetPlatform platform )
{
	char buffer[512];
	ASSERT_THROW( mappings.size() <= 32 );
	char *text = buffer;
	for ( eastl::vector<DataMapping>::const_iterator m = mappings.begin(); m != mappings.end(); ++m )
	{
		if ( m != mappings.begin() )
			*text++ = ' ';
		UsageType usageType = m->m_UsageType;
		int usageIndex = m->m_UsageIndex;
		int offset = m->m_Offset;
		if ( usageType == UsageType_BlendIndices || usageType == UsageType_BlendWeight )
		{
			eastl::vector<DataMapping>::const_iterator m2;
			for ( m2 = m; m2 != mappings.end() && m2->m_UsageType == m->m_UsageType; ++m2 );
			ASSERT_THROW( m2 - m <= 4 );
			if ( platform == TargetPlatform::Xbox360 )
				offset -= offset % 4;
			m = m2 - 1;
		}
		char name = '?';
		RNA::ElementNameToCharCode( dataHandlers[usageType].m_ElementName, name );
		text += sprintf( text, "%c%X:%02X:%s", name, usageIndex, offset, RNA::ElementFormatGetName( dataHandlers[usageType].m_ElementFormat ) );
	}
	*text = 0;
	const char *src = buffer;
	unsigned int length = strlen( src );
	declaration.m_length = length;
	tracker.Push( &declaration.m_text, length + 1 );
	char *dest = (char *)declaration.m_text;
	do
	{
		*dest = *src++;
	} while ( *dest++ );
	tracker.Pop();
}

void BuildVertexData( const SageBinaryData::W3DMeshPipelineVertexData &pipelineData, W3DMeshVertexData &outputData, Relo::Tracker &tracker, Endian::EndianHelper &endian, TargetPlatform platform )
{
	const DataHandler *dataHandlers = NULL;
	if ( platform == TargetPlatform::Win32 )
		dataHandlers = DataHandlers_Windows;
	else if ( platform == TargetPlatform::Xbox360 )
		dataHandlers = DataHandlers_Xenon;
	else if ( platform == TargetPlatform::PlayStation3 )
		dataHandlers = DataHandlers_PS3;

	CheckVertexData( pipelineData );
	eastl::vector<DataMapping> mappings;
	DetermineVertexDataContents( pipelineData, mappings );
	int vertexSize = DetermineVertexDataLayout( mappings, dataHandlers, tracker, endian, platform );
	int numVertices = pipelineData.m_Vertices.m_items[0].m_V.m_count;
	ConverterData converterData( tracker, endian );
	eastl::vector<unsigned short> boneMappingTable;
	ComputeBoneMappingTable( pipelineData, boneMappingTable, converterData.m_InverseBoneMappingTable );

	outputData.m_NumVertices = endian.EndianToPlatform( numVertices );
	outputData.m_SizeOfVertex = endian.EndianToPlatform( vertexSize );
	tracker.Push( &outputData.m_VertexBuffer, 1, numVertices * vertexSize );
	memset( outputData.m_VertexBuffer, 0, numVertices * vertexSize );
	for ( eastl::vector<DataMapping>::iterator it = mappings.begin(); it != mappings.end(); ++it )
	{
		dataHandlers[it->m_UsageType].m_Converter( numVertices, (const char *)it->m_SrcData, it->m_SrcDeltaToNextElement, (char *)outputData.m_VertexBuffer + it->m_Offset, vertexSize, converterData );
	}
	for ( eastl::vector<DataMapping>::iterator m = mappings.begin(); m != mappings.end(); ++m )
	{
		if ( m->m_UsageType == UsageType_BlendWeight )
		{
			eastl::vector<DataMapping>::const_iterator m2;
			for ( m2 = m; m2 != mappings.end() && m2->m_UsageType == m->m_UsageType; ++m2 );
			ASSERT_THROW( m2 - m == 2 );
			unsigned char *dest = (unsigned char *)outputData.m_VertexBuffer + ( m + 1 )->m_Offset;
			unsigned char *src = (unsigned char *)outputData.m_VertexBuffer + m->m_Offset;
			for ( int i = numVertices; i; --i )
			{
				*dest = 255 - *src;
				src += vertexSize;
				dest += vertexSize;
			}
			break;
		}
	}
	tracker.Pop();

	BuildVertexDeclaration( mappings, outputData.m_VertexDeclaration, dataHandlers, tracker, platform );
	outputData.m_VertexDeclaration.m_length = endian.EndianToPlatform( outputData.m_VertexDeclaration.m_length );

	outputData.m_BoneMappingTable.m_count = endian.EndianToPlatform( boneMappingTable.size() );
	tracker.Push( &outputData.m_BoneMappingTable.m_items, boneMappingTable.size() );
	for ( unsigned int i = 0; i < boneMappingTable.size(); ++i )
	{
		outputData.m_BoneMappingTable.m_items[i] = endian.EndianToPlatform( boneMappingTable[i] );
	}
	tracker.Pop();
}

}
