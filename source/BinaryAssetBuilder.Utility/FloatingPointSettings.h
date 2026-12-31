#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

// How the processor rounds in the thread that makes this. Direct3D changes it in the thread that creates a device,
// and what the libraries for textures and sounds compute depends on it.
public ref class FloatingPointSettings sealed
{
private:
	unsigned int m_X87;
	unsigned int m_Sse;

public:
	FloatingPointSettings();

	// Uses the same in another thread.
	void Apply();
};

}
}
