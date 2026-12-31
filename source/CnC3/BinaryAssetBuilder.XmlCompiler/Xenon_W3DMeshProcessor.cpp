#include "Stdafx.h"

#include <windows.h>
#include <d3d9.h>

#include "Tracker.h"
#include "W3DMeshProcessor.h"

namespace W3DMeshProcessor
{

void BuildVertexDeclaration_Xenon( const std::vector<DataMapping> &mappings, Relo::List<unsigned char> &declaration, Relo::Tracker &tracker )
{
	struct VertexDeclaration
	{
		D3DDECLUSAGE Usage;
		D3DDECLTYPE Type;
	};
	static const VertexDeclaration typeMapper[] =
	{
		{ D3DDECLUSAGE_POSITION, D3DDECLTYPE_FLOAT16_4 },
		{ D3DDECLUSAGE_NORMAL, D3DDECLTYPE_DEC4N },
		{ D3DDECLUSAGE_TANGENT, D3DDECLTYPE_DEC4N },
		{ D3DDECLUSAGE_BINORMAL, D3DDECLTYPE_DEC4N },
		{ D3DDECLUSAGE_TEXCOORD, D3DDECLTYPE_FLOAT16_2 },
		{ D3DDECLUSAGE_COLOR, D3DDECLTYPE_D3DCOLOR },
		{ D3DDECLUSAGE_BLENDWEIGHT, D3DDECLTYPE_FLOAT16_2 },
		{ D3DDECLUSAGE_BLENDINDICES, D3DDECLTYPE_D3DCOLOR }
	};

	std::vector<D3DVERTEXELEMENT9> elements;
	elements.reserve( 16 );
	D3DVERTEXELEMENT9 element = { 0, 0, 0, 0, 0, 0 };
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
			if ( m->m_UsageType == UsageType_BlendIndices )
				element.Offset -= element.Offset % 4;
			if ( m->m_UsageType == UsageType_BlendWeight )
			{
				if ( m2 - m <= 2 )
					element.Type = D3DDECLTYPE_FLOAT16_2;
				else
					element.Type = D3DDECLTYPE_FLOAT16_4;
			}
			m = m2 - 1;
		}
		elements.push_back( element );
	}
	D3DVERTEXELEMENT9 end = D3DDECL_END();
	elements.push_back( end );

	for ( std::vector<D3DVERTEXELEMENT9>::iterator it = elements.begin(); it != elements.end(); ++it )
	{
		it->Stream = tracker.ByteSwapped( it->Stream );
		it->Offset = tracker.ByteSwapped( it->Offset );
		it->Type = tracker.ByteSwapped( (unsigned int)it->Type );
		// The padding byte after UsageIndex would keep whatever was in memory.
		( (unsigned char *)&*it )[offsetof( D3DVERTEXELEMENT9, UsageIndex ) + 1] = 0;
	}

	unsigned int size = elements.size() * sizeof( D3DVERTEXELEMENT9 );
	declaration.m_count = tracker.ByteSwapped( size );
	tracker.Push( &declaration.m_items, size );
	memcpy( declaration.m_items, &elements.front(), size );
	tracker.Pop();
}

}
