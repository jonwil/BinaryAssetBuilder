using System;
using System.Collections.Generic;

namespace BinaryAssetBuilder.Core
{
	public interface IAssetBuilderVerifierPlugin : IAssetBuilderPluginBase
	{
		bool VerifyInstance(InstanceDeclaration instance);
	}

	public class VerifierPluginRegistry
	{
		private class NullVerifierPlugin : IAssetBuilderVerifierPlugin
		{
			public void Initialize(object configSection, TargetPlatform platform)
			{
			}

			public void ReInitialize(object configSection, TargetPlatform platform)
			{
			}

			public bool VerifyInstance(InstanceDeclaration instance)
			{
				return true;
			}
		}

		private static Tracer _Tracer = Tracer.GetTracer("VerifierPluginRegistry", "Maps types to verifier plugins");

		private IAssetBuilderVerifierPlugin _DefaultPlugin = new NullVerifierPlugin();

		private Dictionary<uint, IAssetBuilderVerifierPlugin> _PluginMap = new Dictionary<uint, IAssetBuilderVerifierPlugin>();

		public VerifierPluginRegistry(PluginDescriptor[] plugins, TargetPlatform platform)
		{
			foreach (PluginDescriptor descriptor in plugins)
			{
				if (!descriptor.Enabled)
				{
					continue;
				}
				descriptor.Initialize(platform);
				IAssetBuilderVerifierPlugin plugin = descriptor.Plugin as IAssetBuilderVerifierPlugin;
				if (plugin == null)
				{
					throw new ApplicationException(string.Format("'{0}' does not implement IAssetBuilderVerifierPlugin", descriptor.QualifiedName));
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

		public void ReInitialize(PluginDescriptor[] plugins, TargetPlatform platform)
		{
			foreach (PluginDescriptor descriptor in plugins)
			{
				descriptor.ReInitialize(platform);
			}
		}

		public IAssetBuilderVerifierPlugin DefaultPlugin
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

		public void AddPlugin(uint typeId, IAssetBuilderVerifierPlugin plugin)
		{
			_PluginMap.Add(typeId, plugin);
		}

		public IAssetBuilderVerifierPlugin GetPlugin(uint typeId)
		{
			IAssetBuilderVerifierPlugin plugin = null;
			if (!_PluginMap.TryGetValue(typeId, out plugin))
			{
				plugin = _DefaultPlugin;
			}
			return plugin;
		}
	}
}
