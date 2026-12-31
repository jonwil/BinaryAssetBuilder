#include "Stdafx.h"
#include "ManifestHeader.h"

using namespace System;
using namespace System::IO;

namespace AssetStream
{

// The fields after the version and the flags, which every version has in the same order.
const int FirstField = offsetof( ManifestHeader, StreamChecksum );
const int OldHeaderSize = 4 + sizeof( ManifestHeader ) - FirstField;

static void SwapFields( ManifestHeader &header )
{
	unsigned int *fields = &header.StreamChecksum;
	for ( int i = 0; i < ( sizeof( ManifestHeader ) - FirstField ) / sizeof( unsigned int ); i++ )
	{
		fields[i] = EA::Endian::big_endian( fields[i] );
	}
}

int ReadManifestHeader( const char *data, int size, ManifestHeader &header )
{
	if ( size < OldHeaderSize )
		return 0;
	if ( *(const unsigned int *)data == 0 )
	{
		if ( size < sizeof( ManifestHeader ) )
			return 0;
		memcpy( &header, data, sizeof( ManifestHeader ) );
		size = sizeof( ManifestHeader );
	}
	else
	{
		header.Header = 0;
		header.IsBigEndian = data[0] != 0;
		header.IsLinked = data[1] != 0;
		memcpy( &header.Version, data + 2, sizeof( header.Version ) );
		memcpy( &header.StreamChecksum, data + 4, sizeof( ManifestHeader ) - FirstField );
		size = OldHeaderSize;
	}
	if ( header.IsBigEndian )
	{
		header.Version = EA::Endian::big_endian( header.Version );
		SwapFields( header );
	}
	return size;
}

int WriteManifestHeader( char *data, const ManifestHeader &source )
{
	ManifestHeader header = source;
	bool hasMarker = header.Version >= 7;
	if ( header.IsBigEndian )
	{
		header.Version = EA::Endian::big_endian( header.Version );
		SwapFields( header );
	}
	if ( hasMarker )
	{
		memcpy( data, &header, sizeof( ManifestHeader ) );
		return sizeof( ManifestHeader );
	}
	data[0] = header.IsBigEndian;
	data[1] = header.IsLinked;
	memcpy( data + 2, &header.Version, sizeof( header.Version ) );
	memcpy( data + 4, &header.StreamChecksum, sizeof( ManifestHeader ) - FirstField );
	return OldHeaderSize;
}

}

namespace BinaryAssetBuilder
{
namespace Utility
{

void ManifestHeader::SaveToStream( Stream ^output, bool isBigEndian )
{
	m_Data->IsBigEndian = isBigEndian;
	array<unsigned char> ^buffer = gcnew array<unsigned char>( sizeof( AssetStream::ManifestHeader ) );
	pin_ptr<unsigned char> data = &buffer[0];
	int size = AssetStream::WriteManifestHeader( (char *)data, *m_Data );
	output->Write( buffer, 0, size );
}

}
}
