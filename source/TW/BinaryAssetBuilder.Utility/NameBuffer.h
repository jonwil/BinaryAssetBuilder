#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

public ref class NameBuffer
{
private:
	System::Collections::Generic::List<unsigned char> ^m_Data;
	std::map<int, int> *m_Positions;

public:
	NameBuffer();

	// SDK bug: the map of positions is never deleted.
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
