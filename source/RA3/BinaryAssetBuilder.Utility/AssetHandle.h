#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

// The key of an asset: its type and instance.
ref class AssetHandle : System::IComparable<AssetHandle ^>
{
private:
	unsigned int _InstanceId;
	unsigned int _TypeId;

public:
	AssetHandle()
	{
	}

	AssetHandle( AssetHandle ^src )
	{
		_InstanceId = src->_InstanceId;
		_TypeId = src->_TypeId;
	}

	AssetHandle( unsigned int typeId, unsigned int instanceId )
	{
		_TypeId = typeId;
		_InstanceId = instanceId;
	}

	property unsigned int InstanceId
	{
		unsigned int get()
		{
			return _InstanceId;
		}
	}

	property unsigned int TypeId
	{
		unsigned int get()
		{
			return _TypeId;
		}
	}

	virtual int GetHashCode() override
	{
		return _InstanceId ^ _TypeId;
	}

	virtual bool Equals( System::Object ^obj ) override
	{
		if ( obj == nullptr )
			return false;
		AssetHandle ^other = (AssetHandle ^)obj;
		return _InstanceId == other->_InstanceId && _TypeId == other->_TypeId;
	}

	virtual int CompareTo( AssetHandle ^other )
	{
		if ( TypeId != other->TypeId )
			return TypeId > other->TypeId ? 1 : -1;
		if ( InstanceId != other->InstanceId )
			return InstanceId > other->InstanceId ? 1 : -1;
		return 0;
	}
};

}
}
