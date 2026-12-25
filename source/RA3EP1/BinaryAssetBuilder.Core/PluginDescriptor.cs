using System;
using System.Collections.Generic;
using System.Xml.Serialization;
using BinaryAssetBuilder.Core;

namespace BinaryAssetBuilder
{
	[XmlType("plugin")]
	public class PluginDescriptor
	{
		private IAssetBuilderPluginBase _Plugin;

		private List<uint> _HandledTypes = new List<uint>();

		private string _AssetTypes;

		private bool _Enabled;

		private string _TargetType;

		private bool _UseBuildCache;

		private string _ConfigSection;

		public PluginDescriptor()
		{
		}

		public void Initialize(TargetPlatform platform)
		{
			if (!Enabled)
			{
				return;
			}
			Type type = Type.GetType(_TargetType);
			if (type == null)
			{
				throw new ApplicationException(string.Format("'{0}' not found", _TargetType));
			}
			_Plugin = Activator.CreateInstance(type) as IAssetBuilderPluginBase;
			if (_Plugin == null)
			{
				throw new ApplicationException(string.Format("'{0}' does not implement IAssetBuilderPluginBase", _TargetType));
			}
			if (!string.IsNullOrEmpty(_AssetTypes) && !_AssetTypes.Equals("#all"))
			{
				string[] assetTypes = _AssetTypes.Split(new char[] { ',' }, StringSplitOptions.RemoveEmptyEntries);
				foreach (string assetType in assetTypes)
				{
					_HandledTypes.Add(InstanceHandle.GetTypeId(assetType.Trim()));
				}
			}
			object configObject = null;
			_Plugin.Initialize(configObject, platform);
		}

		public void ReInitialize(TargetPlatform platform)
		{
			if (!Enabled)
			{
				return;
			}
			if (_Plugin == null)
			{
				Initialize(platform);
				return;
			}
			object configObject = null;
			_Plugin.ReInitialize(configObject, platform);
		}

		[XmlIgnore]
		public IAssetBuilderPluginBase Plugin
		{
			get
			{
				return _Plugin;
			}
		}

		[XmlIgnore]
		public List<uint> HandledTypes
		{
			get
			{
				return _HandledTypes;
			}
		}

		[XmlAttribute("assetTypes")]
		public string AssetTypes
		{
			get
			{
				return _AssetTypes;
			}
			set
			{
				_AssetTypes = value;
			}
		}

		[XmlAttribute("enabled")]
		public bool Enabled
		{
			get
			{
				return _Enabled;
			}
			set
			{
				_Enabled = value;
			}
		}

		[XmlAttribute("targetType")]
		public string QualifiedName
		{
			get
			{
				return _TargetType;
			}
			set
			{
				_TargetType = value;
			}
		}

		[XmlAttribute("useBuildCache")]
		public bool UseBuildCache
		{
			get
			{
				return _UseBuildCache;
			}
			set
			{
				_UseBuildCache = value;
			}
		}

		[XmlAttribute("configSection")]
		public string ConfigSection
		{
			get
			{
				return _ConfigSection;
			}
			set
			{
				_ConfigSection = value;
			}
		}
	}
}
