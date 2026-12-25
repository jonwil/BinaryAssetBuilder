#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

public ref class ReferencedFileBuffer
{
private:
	System::Collections::Generic::List<unsigned char> ^m_Data;
	std::map<int, int> *m_Positions;

public:
	ReferencedFileBuffer();

	// SDK bug: the map of positions is never deleted.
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
