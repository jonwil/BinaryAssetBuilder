#include "Stdafx.h"
#include "XmlNode.h"
#include <dxtlib/dxtlib.h>
#include "Marshaler.h"
#include "SageBinaryData.cpp"
#include "SageBinaryDataEnums.cpp"
#include "Marshaler.cpp"
#include "SageBinaryDataMarshal.cpp"
#pragma unmanaged
#include "Xenon/XenonBundler.h"
#include <d3d9.h>
#include <d3dx9.h>
#include <xgraphics.h>
#include "Xenon/SimpleBuffer.h"
#pragma managed
#include "../BinaryAssetBuilder.Utility/AssetStream.h"
#include "Xenon/LoadImage.h"

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

static Direct3D *g_pD3D;
static D3DDevice *g_pD3DDevice;
static XenonBundler *g_Bundler;
static SimpleBuffer *g_Buffer;

}
}

#include "TextureUtils.cpp"
#include "TexturePacker.cpp"

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

NV_ERROR_CODE nvDXTWriteCallback( const void *buffer, size_t count, const MIPMapData *mipMapData, void *userData )
{
	SimpleBuffer *simpleBuffer = (SimpleBuffer *)userData;
	simpleBuffer->Append( buffer, count );
	return NV_OK;
}

}
}

#include "Plugin.h"
