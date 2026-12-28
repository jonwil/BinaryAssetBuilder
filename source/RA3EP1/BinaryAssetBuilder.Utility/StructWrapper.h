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
		// VC8 leaves fields of records containing AssetId uninitialized.
		memset( m_Data, 0, sizeof( T ) );
	}

	~StructWrapper()
	{
		this->!StructWrapper();
	}

	!StructWrapper()
	{
		delete m_Data;
		m_Data = NULL;
	}

	virtual void LoadFromBuffer( array<unsigned char> ^buffer, bool isBigEndian )
	{
		if ( buffer->Length < (int)sizeof( T ) )
			throw gcnew System::ArgumentException( "Incomplete asset header." );
		pin_ptr<unsigned char> data = &buffer[0];
		memcpy( m_Data, data, sizeof( T ) );
		if ( isBigEndian )
			Swap();
	}

	virtual void LoadFromStream( System::IO::Stream ^input, bool isBigEndian )
	{
		array<unsigned char> ^buffer = gcnew array<unsigned char>( sizeof( T ) );
		int offset = 0;
		while ( offset < buffer->Length )
		{
			int count = input->Read( buffer, offset, buffer->Length - offset );
			if ( count == 0 )
				throw gcnew System::IO::EndOfStreamException();
			offset += count;
		}
		LoadFromBuffer( buffer, isBigEndian );
	}

	virtual void SaveToStream( System::IO::Stream ^output, bool isBigEndian )
	{
		array<unsigned char> ^buffer = gcnew array<unsigned char>( sizeof( T ) );
		pin_ptr<unsigned char> data = &buffer[0];
		if ( isBigEndian )
			Swap();
		memcpy( data, m_Data, sizeof( T ) );
		if ( isBigEndian )
			Swap();
		output->Write( buffer, 0, buffer->Length );
	}
};

}
}
