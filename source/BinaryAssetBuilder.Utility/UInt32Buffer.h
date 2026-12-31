#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

public ref class UInt32Buffer
{
private:
	System::Collections::Generic::List<unsigned int> ^m_Data;

public:
	UInt32Buffer();

	~UInt32Buffer()
	{
	}

	int AddValue( unsigned int value );

	property int Length
	{
		int get();
	}

	void SaveToStream( System::IO::Stream ^output, bool isBigEndian );
};

}
}
