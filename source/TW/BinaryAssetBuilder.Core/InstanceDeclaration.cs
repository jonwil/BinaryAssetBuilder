using System;
using System.Collections.Generic;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;
using BinaryAssetBuilder.Utility;

namespace BinaryAssetBuilder.Core
{
	[Serializable]
	public class InstanceDeclaration : IXmlSerializable
	{
		[Serializable]
		private class LastState
		{
			public LastState(CurrentState current)
			{
			}

			public LastState(XmlReader reader)
			{
			}

			public void WriteXml(XmlWriter writer)
			{
			}
		}

		private class CurrentState
		{
			public AssetDeclarationDocument Document;

			public InstanceHandle Handle;

			public uint ProcessingHash;

			public XmlNode XmlNode;

			public List<InstanceHandle> ReferencedInstances;

			public List<InstanceHandle> WeakReferencedInstances;

			public List<string> ReferencedFiles;

			public bool IsInheritable;

			public bool HasCustomData;

			public string CustomDataPath;

			public InstanceHandle InheritFromHandle;

			public uint InheritFromXmlHash;

			public uint PrevalidationXmlHash;

			public List<InstanceHandle> ValidatedReferencedInstances;

			public InstanceHandleSet AllDependentInstances;

			public CurrentState(AssetDeclarationDocument document)
			{
				Document = document;
			}

			public void FromLast(LastState last)
			{
			}

			public void FromScratch()
			{
				ReferencedInstances = new List<InstanceHandle>();
				WeakReferencedInstances = new List<InstanceHandle>();
				ReferencedFiles = new List<string>();
			}
		}

		private LastState _Last;

		[NonSerialized]
		private CurrentState _Current;

		public XmlSchema GetSchema()
		{
			return null;
		}

		public void WriteXml(XmlWriter writer)
		{
			_Last.WriteXml(writer);
		}

		public void ReadXml(XmlReader reader)
		{
			_Last = new LastState(reader);
		}

		public List<InstanceHandle> ValidatedReferencedInstances
		{
			get
			{
				return _Current.ValidatedReferencedInstances;
			}
			set
			{
				_Current.ValidatedReferencedInstances = value;
			}
		}

		public InstanceHandleSet AllDependentInstances
		{
			get
			{
				return _Current.AllDependentInstances;
			}
			set
			{
				_Current.AllDependentInstances = value;
			}
		}

		public List<InstanceHandle> ReferencedInstances
		{
			get
			{
				return _Current.ReferencedInstances;
			}
		}

		public List<InstanceHandle> WeakReferencedInstances
		{
			get
			{
				return _Current.WeakReferencedInstances;
			}
		}

		public List<string> ReferencedFiles
		{
			get
			{
				return _Current.ReferencedFiles;
			}
		}

		public AssetDeclarationDocument Document
		{
			get
			{
				return _Current.Document;
			}
		}

		public InstanceHandle Handle
		{
			get
			{
				return _Current.Handle;
			}
		}

		public uint ProcessingHash
		{
			get
			{
				return _Current.ProcessingHash;
			}
			set
			{
				_Current.ProcessingHash = value;
			}
		}

		public XmlNode Node
		{
			get
			{
				return _Current.XmlNode;
			}
		}

		public XmlNode XmlNode
		{
			get
			{
				return _Current.XmlNode;
			}
			set
			{
				_Current.XmlNode = value;
				if (value == null)
				{
					return;
				}
				XmlAttribute attribute = value.Attributes["id"];
				if (attribute != null)
				{
					_Current.Handle = new InstanceHandle(value.Name, attribute.Value);
				}
				else
				{
					throw new BinaryAssetBuilderException(ErrorCode.NoIdAttributeForAsset, "Node of type {0} in file://{1} has no id attribute", value.Name, _Current.Document.SourcePath);
				}
				attribute = value.Attributes["inheritFrom"];
				if (attribute != null && attribute.Value != "")
				{
					if (!attribute.Value.Contains(":"))
					{
						_Current.InheritFromHandle = new InstanceHandle(value.Name, attribute.Value);
					}
					else
					{
						_Current.InheritFromHandle = new InstanceHandle(attribute.Value);
					}
				}
				value.Attributes.Remove(attribute);
			}
		}

		public bool IsInheritable
		{
			get
			{
				return _Current.IsInheritable;
			}
			set
			{
				_Current.IsInheritable = value;
			}
		}

		public bool HasCustomData
		{
			get
			{
				return _Current.HasCustomData;
			}
			set
			{
				_Current.HasCustomData = value;
			}
		}

		public string CustomDataPath
		{
			get
			{
				return _Current.CustomDataPath;
			}
			set
			{
				_Current.CustomDataPath = value;
			}
		}

		public InstanceHandle InheritFromHandle
		{
			get
			{
				return _Current.InheritFromHandle;
			}
		}

		public uint InheritFromXmlHash
		{
			set
			{
				_Current.InheritFromXmlHash = value;
			}
			get
			{
				return _Current.InheritFromXmlHash;
			}
		}

		public uint PrevalidationXmlHash
		{
			get
			{
				return _Current.PrevalidationXmlHash;
			}
			set
			{
				_Current.PrevalidationXmlHash = value;
			}
		}

		public InstanceDeclaration()
		{
		}

		public InstanceDeclaration(AssetDeclarationDocument document)
		{
			Initialize(document);
		}

		public void Initialize(AssetDeclarationDocument document)
		{
			if (_Current == null)
			{
				_Current = new CurrentState(document);
				if (_Last != null)
				{
					_Current.FromLast(_Last);
				}
				else
				{
					_Current.FromScratch();
				}
			}
		}

		public void InitializePrecompiled(Asset asset)
		{
			_Current = new CurrentState(null);
			_Current.FromScratch();
			_Current.Handle = new InstanceHandle(asset.TypeName, asset.InstanceName);
			_Current.Handle.TypeHash = asset.TypeHash;
			_Current.Handle.InstanceHash = asset.InstanceHash;
			_Current.IsInheritable = false;
			_Current.HasCustomData = false;
		}

		public void MakeComplete()
		{
			_Last = null;
		}

		public void MakeCacheable()
		{
			if (_Last == null)
			{
				_Last = new LastState(_Current);
			}
			_Current = null;
		}

		public override bool Equals(object obj)
		{
			return ((InstanceDeclaration)obj).Handle == Handle;
		}

		public override int GetHashCode()
		{
			return _Current.Handle.GetHashCode();
		}

		public override string ToString()
		{
			return _Current.Handle.ToString();
		}
	}
}
