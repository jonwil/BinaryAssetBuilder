using System;
using System.Collections.Generic;
using System.Xml;
using System.Xml.Schema;
using System.Xml.Serialization;
using BinaryAssetBuilder.Utility;

namespace BinaryAssetBuilder.Core
{
	public class InstanceDeclaration : IXmlSerializable
	{
		private class LastState
		{
			public InstanceHandle Handle;

			public uint ProcessingHash;

			public List<InstanceHandle> ReferencedInstances;

			public List<InstanceHandle> WeakReferencedInstances;

			public List<string> ReferencedFiles;

			public InstanceHandle InheritFromHandle;

			public uint InheritFromXmlHash;

			public uint PrevalidationXmlHash;

			public bool IsInheritable;

			public bool HasCustomData;

			public LastState(CurrentState current)
			{
				Handle = current.Handle;
				ProcessingHash = current.ProcessingHash;
				ReferencedInstances = (current.ReferencedInstances.Count > 0) ? new List<InstanceHandle>(current.ReferencedInstances) : null;
				WeakReferencedInstances = (current.WeakReferencedInstances.Count > 0) ? new List<InstanceHandle>(current.WeakReferencedInstances) : null;
				ReferencedFiles = (current.ReferencedFiles.Count > 0) ? new List<string>(current.ReferencedFiles) : null;
				IsInheritable = current.IsInheritable;
				HasCustomData = current.HasCustomData;
				InheritFromHandle = current.InheritFromHandle;
				InheritFromXmlHash = current.InheritFromXmlHash;
				PrevalidationXmlHash = current.PrevalidationXmlHash;
			}

			public LastState(XmlReader reader)
			{
				reader.MoveToAttribute("d");
				string[] fields = reader.Value.Split(';');
				ProcessingHash = Convert.ToUInt32(fields[0]);
				InheritFromXmlHash = Convert.ToUInt32(fields[1]);
				PrevalidationXmlHash = Convert.ToUInt32(fields[2]);
				IsInheritable = Convert.ToBoolean(fields[3]);
				HasCustomData = Convert.ToBoolean(fields[4]);
				reader.MoveToElement();
				reader.Read();
				Handle = new InstanceHandle();
				Handle.ReadXml(reader);
				if (reader.Name == "ih")
				{
					InheritFromHandle = new InstanceHandle();
					InheritFromHandle.ReadXml(reader);
				}
				ReferencedFiles = XmlHelper.ReadStrings(reader, "rf");
				object element = XmlHelper.ReadCollection(reader, "ri", typeof(InstanceHandle));
				ReferencedInstances = (element == null) ? null : new List<InstanceHandle>(element as InstanceHandle[]);
				element = XmlHelper.ReadCollection(reader, "wri", typeof(InstanceHandle));
				WeakReferencedInstances = (element == null) ? null : new List<InstanceHandle>(element as InstanceHandle[]);
				reader.Read();
			}

			public void WriteXml(XmlWriter writer)
			{
				writer.WriteStartElement("id");
				writer.WriteAttributeString("d", string.Format("{0};{1};{2};{3};{4}", ProcessingHash, InheritFromXmlHash, PrevalidationXmlHash, IsInheritable, HasCustomData));
				Handle.WriteXml(writer);
				if (InheritFromHandle != null)
				{
					InheritFromHandle.WriteXml(writer);
				}
				XmlHelper.WriteStrings(writer, "rf", ReferencedFiles);
				XmlHelper.WriteCollection(writer, "ri", ReferencedInstances);
				XmlHelper.WriteCollection(writer, "wri", WeakReferencedInstances);
				writer.WriteEndElement();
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

			public CurrentState Copy()
			{
				return (CurrentState)MemberwiseClone();
			}

			public void FromLast(LastState last)
			{
				Handle = last.Handle;
				ProcessingHash = last.ProcessingHash;
				ReferencedInstances = (last.ReferencedInstances != null) ? new List<InstanceHandle>(last.ReferencedInstances) : new List<InstanceHandle>();
				WeakReferencedInstances = (last.WeakReferencedInstances != null) ? new List<InstanceHandle>(last.WeakReferencedInstances) : new List<InstanceHandle>();
				ReferencedFiles = (last.ReferencedFiles != null) ? new List<string>(last.ReferencedFiles) : new List<string>();
				IsInheritable = last.IsInheritable;
				HasCustomData = last.HasCustomData;
				InheritFromHandle = last.InheritFromHandle;
				InheritFromXmlHash = last.InheritFromXmlHash;
				PrevalidationXmlHash = last.PrevalidationXmlHash;
			}

			public void FromScratch()
			{
				ReferencedInstances = new List<InstanceHandle>();
				WeakReferencedInstances = new List<InstanceHandle>();
				ReferencedFiles = new List<string>();
			}
		}

		private LastState _Last;

		private CurrentState _Current;

		public XmlSchema GetSchema()
		{
			return null;
		}

		public void WriteXml(XmlWriter writer)
		{
			if (_Last == null)
			{
				MakeCacheable();
			}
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

		// The instance as it is now, for a plugin that works on it while the build goes on and drops the XML of this one.
		public InstanceDeclaration Copy()
		{
			InstanceDeclaration copy = new InstanceDeclaration();
			copy._Current = _Current.Copy();
			return copy;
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

		public void CacheFromInstance(InstanceDeclaration current)
		{
			_Last = new LastState(current._Current);
		}
	}
}
