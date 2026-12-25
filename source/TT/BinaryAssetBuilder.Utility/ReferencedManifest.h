#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

public ref class ReferencedManifest
{
private:
	bool m_IsPatch;
	System::String ^m_Path;

public:
	property bool IsPatch
	{
		bool get()
		{
			return m_IsPatch;
		}
	}

	property System::String ^Path
	{
		System::String ^get()
		{
			return m_Path;
		}
	}

	ReferencedManifest( System::String ^path, bool isPatch )
	{
		m_Path = path;
		m_IsPatch = isPatch;
	}
};

}
}
