#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

public ref class ReferencedFileBuffer
{
private:
	System::Collections::Generic::List<unsigned char> ^m_Data;
	System::Collections::Generic::Dictionary<System::String ^, int> ^m_Positions;
	System::Collections::Generic::Dictionary<System::String ^, int> ^m_Patches;

public:
	ReferencedFileBuffer();

	~ReferencedFileBuffer()
	{
	}

	int AddReference( System::String ^name, bool isPatch );

	property int Length
	{
		int get();
	}

	void SaveToStream( System::IO::Stream ^output );
};

}
}
