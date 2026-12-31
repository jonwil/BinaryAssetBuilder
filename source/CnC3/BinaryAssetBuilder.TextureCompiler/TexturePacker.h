#pragma once

namespace BinaryAssetBuilder
{
namespace TextureCompiler
{

public class TexturePacker
{
public:
	struct Texture
	{
		nvImage<rgba_t> *BaseImage;
		nvImage<rgba_t> *NormalImage;
		unsigned int Id;
		unsigned short UpperLeftX;
		unsigned short UpperLeftY;
		unsigned short BottomRightX;
		unsigned short BottomRightY;

		Texture()
		{
			BaseImage = NULL;
			NormalImage = NULL;
			Id = 0;
			UpperLeftX = 0;
			UpperLeftY = 0;
			BottomRightX = 0;
			BottomRightY = 0;
		}

		~Texture()
		{
			DeleteSourceTextures();
			Id = 0;
			UpperLeftX = 0;
			UpperLeftY = 0;
			BottomRightX = 0;
			BottomRightY = 0;
		}

		void DeleteSourceTextures()
		{
			if ( BaseImage )
			{
				delete BaseImage;
				BaseImage = NULL;
			}
			if ( NormalImage )
			{
				delete NormalImage;
				NormalImage = NULL;
			}
		}
	};

	nvImage<rgba_t> *BaseImage;
	nvImage<rgba_t> *NormalImage;
	std::vector<Texture *> Textures;

	TexturePacker();
	TexturePacker( SageBinaryData::TerrainTextureAtlas *atlas, System::Xml::XmlNode ^node );
	~TexturePacker();

	void Reset();
	void AddTexture( System::String ^baseFile, System::String ^normalFile, unsigned int Id );
	bool PackTextures();

	std::vector<Texture *> &GetTextures()
	{
		return Textures;
	}

private:
	void ComputeWidthHeight( unsigned short &width, unsigned short &height, unsigned int texCount );
	static bool TextureSort( Texture *texA, Texture *texB );
	void CopyTexture( nvImage<rgba_t> *dstImage, nvImage<rgba_t> *srcImage, unsigned short offsetX, unsigned int offsetY );
	void MergeTextures( unsigned short width, unsigned short height );

	bool Packed;
	bool HasNormalMaps;
};

}
}
