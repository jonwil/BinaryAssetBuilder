#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

public ref class NameBuffer
{
private:
	System::Collections::Generic::List<unsigned char> ^m_Data;
	System::Collections::Generic::Dictionary<System::String ^, int> ^m_Positions;

public:
	NameBuffer();

	~NameBuffer()
	{
	}

	int AddName( System::String ^name );

	property int Length
	{
		int get();
	}

	void SaveToStream( System::IO::Stream ^output );
};

}
}
