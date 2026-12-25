#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

public ref class FileSystemUtils
{
public:
	static System::String ^GetErrorString( DWORD code );
	static void FlushVolume( System::Char drive );
};

}
}
