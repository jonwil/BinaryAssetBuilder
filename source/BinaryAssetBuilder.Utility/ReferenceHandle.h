#pragma once

namespace BinaryAssetBuilder
{
namespace Utility
{

// An asset another asset refers to.
public ref class ReferenceHandle
{
public:
	System::String ^InstanceName;
	System::String ^TypeName;
	System::String ^QualifiedName;
	unsigned int InstanceId;
	unsigned int TypeId;
};

}
}
