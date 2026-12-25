#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

// Holds one native structure of the asset stream and reads and writes it in either byte order.
template< typename T >
public ref class StructWrapper abstract
{
protected:
	T *m_Data;

	virtual void Swap() abstract;

public:
	StructWrapper()
		: m_Data( new T() )
	{
	}

	~StructWrapper()
	{
		if ( m_Data != NULL )
			delete m_Data;
	}

	virtual void LoadFromBuffer( array<unsigned char> ^buffer, bool isBigEndian )
	{
		pin_ptr<unsigned char> data = &buffer[0];
		memcpy( m_Data, data, sizeof( T ) );
		if ( isBigEndian )
			Swap();
	}

	virtual void LoadFromStream( System::IO::Stream ^input, bool isBigEndian )
	{
		array<unsigned char> ^buffer = gcnew array<unsigned char>( sizeof( T ) );
		input->Read( buffer, 0, sizeof( T ) );
		LoadFromBuffer( buffer, isBigEndian );
	}

	virtual void SaveToStream( System::IO::Stream ^output, bool isBigEndian )
	{
		if ( isBigEndian )
			Swap();
		array<unsigned char> ^buffer = gcnew array<unsigned char>( sizeof( T ) );
		System::IO::UnmanagedMemoryStream ^stream = gcnew System::IO::UnmanagedMemoryStream( (unsigned char *)m_Data, sizeof( T ) );
		stream->Read( buffer, 0, sizeof( T ) );
		output->Write( buffer, 0, sizeof( T ) );
		if ( isBigEndian )
			Swap();
	}
};

}
}
