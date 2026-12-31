#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

// The form of the manifests and linked streams of one group of games.
public ref class ManifestFormat sealed
{
private:
	unsigned short m_Version;

	ManifestFormat( unsigned short version )
		: m_Version( version )
	{
	}

	static ManifestFormat ^s_Current;

public:
	// Tiberium Wars and Kane's Wrath
	static initonly ManifestFormat ^CnC3 = gcnew ManifestFormat( 5 );

	// Red Alert 3
	static initonly ManifestFormat ^RedAlert3 = gcnew ManifestFormat( 6 );

	// Uprising and Tiberian Twilight
	static initonly ManifestFormat ^Uprising = gcnew ManifestFormat( 7 );

	// The one manifests are written in. Every one of them can be read.
	static property ManifestFormat ^Current
	{
		ManifestFormat ^get()
		{
			return s_Current != nullptr ? s_Current : Uprising;
		}

		void set( ManifestFormat ^value )
		{
			s_Current = value;
		}
	}

	static ManifestFormat ^FromVersion( int version )
	{
		switch ( version )
		{
		case 4:
		case 5:
			return CnC3;
		case 6:
			return RedAlert3;
		case 7:
			return Uprising;
		default:
			return nullptr;
		}
	}

	property unsigned short Version
	{
		unsigned short get()
		{
			return m_Version;
		}
	}

	// The manifest and each linked file start with a number that tells what they are.
	property bool HasMarkers
	{
		bool get()
		{
			return m_Version >= 7;
		}
	}

	// The entry of an asset says whether it is tokenized.
	property bool HasTokenized
	{
		bool get()
		{
			return m_Version >= 6;
		}
	}

	// The bytes of a linked file before its first asset.
	property int LinkedHeaderSize
	{
		int get()
		{
			return HasMarkers ? 8 : 4;
		}
	}
};

}
}
