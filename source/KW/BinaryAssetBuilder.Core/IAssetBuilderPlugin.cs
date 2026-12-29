using System;
using System.Collections.Generic;
using BinaryAssetBuilder.Core;

namespace BinaryAssetBuilder.Core
{
	public enum TargetPlatform
	{
		Win32,
		Xbox360,
		PlayStation3
	}

	public class ExtendedTypeInformation
	{
		public string TypeName;

		public uint TypeId;

		public uint TypeHash;

		public uint ProcessingHash;

		public bool HasCustomData;
	}
}

namespace BinaryAssetBuilder
{
	public interface IAssetBuilderPluginBase
	{
		void Initialize(object configObject, TargetPlatform platform);
	}
}

namespace BinaryAssetBuilder.Core
{
	public interface IAssetBuilderPlugin : IAssetBuilderPluginBase
	{
		AssetBuffer ProcessInstance(InstanceDeclaration instance);

		uint GetAllTypesHash();

		ExtendedTypeInformation GetExtendedTypeInformation(uint typeId);
	}

	public class PluginRegistry
	{
		private class NullPlugin : IAssetBuilderPlugin
		{
			public void Initialize(object configSection, TargetPlatform platform)
			{
			}

			public AssetBuffer ProcessInstance(InstanceDeclaration instance)
			{
				_Tracer.TraceError("Couldn't process {0}. No matching plugin found.", instance.Handle);
				return null;
			}

			public ExtendedTypeInformation GetExtendedTypeInformation(uint typeId)
			{
				ExtendedTypeInformation info = new ExtendedTypeInformation();
				info.HasCustomData = false;
				info.TypeHash = 0;
				info.ProcessingHash = 0;
				info.TypeId = typeId;
				info.TypeName = "<Unknown>";
				return info;
			}

			public uint GetAllTypesHash()
			{
				return 0;
			}
		}

		private static Tracer _Tracer = Tracer.GetTracer("PluginRegistry", "Maps types to plugins");

		private IAssetBuilderPlugin _DefaultPlugin = new NullPlugin();

		private Dictionary<uint, IAssetBuilderPlugin> _PluginMap = new Dictionary<uint, IAssetBuilderPlugin>();

		private Dictionary<uint, ExtendedTypeInformation> _TypeInfoMap = new Dictionary<uint, ExtendedTypeInformation>();

		public PluginRegistry(PluginDescriptor[] plugins, TargetPlatform platform)
		{
			foreach (PluginDescriptor descriptor in plugins)
			{
				if (!descriptor.Enabled)
				{
					continue;
				}
				descriptor.Initialize(platform);
				IAssetBuilderPlugin plugin = descriptor.Plugin as IAssetBuilderPlugin;
				if (plugin == null)
				{
					throw new ApplicationException(string.Format("'{0}' does not implement IAssetBuilderPlugin", descriptor.QualifiedName));
				}
				if (descriptor.HandledTypes.Count > 0)
				{
					foreach (uint handledType in descriptor.HandledTypes)
					{
						AddPlugin(handledType, plugin);
					}
				}
				else
				{
					DefaultPlugin = plugin;
				}
			}
		}

		public IAssetBuilderPlugin DefaultPlugin
		{
			get
			{
				return _DefaultPlugin;
			}
			set
			{
				_DefaultPlugin = value;
			}
		}

		public void AddPlugin(uint typeId, IAssetBuilderPlugin plugin)
		{
			_PluginMap.Add(typeId, plugin);
		}

		public Dictionary<uint, IAssetBuilderPlugin>.ValueCollection AllPlugins
		{
			get
			{
				return _PluginMap.Values;
			}
		}

		public ExtendedTypeInformation GetExtendedTypeInformation(uint typeId)
		{
			ExtendedTypeInformation info = null;
			if (!_TypeInfoMap.TryGetValue(typeId, out info))
			{
				IAssetBuilderPlugin plugin = GetPlugin(typeId);
				if (plugin != null)
				{
					info = plugin.GetExtendedTypeInformation(typeId);
				}
				_TypeInfoMap.Add(typeId, info);
			}
			return info;
		}

		public IAssetBuilderPlugin GetPlugin(uint typeId)
		{
			IAssetBuilderPlugin plugin = null;
			if (!_PluginMap.TryGetValue(typeId, out plugin))
			{
				plugin = _DefaultPlugin;
			}
			return plugin;
		}
	}
}
