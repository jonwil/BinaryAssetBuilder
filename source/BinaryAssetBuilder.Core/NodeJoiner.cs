using System;
using System.Collections.Generic;
using System.Xml;
using System.Xml.Schema;

namespace BinaryAssetBuilder.Core
{
	public class NodeJoiner
	{
		private enum JoinAction
		{
			Append = 0,
			Overwrite = 1,
			Remove = 2,
			Replace = 1
		}

		private enum InsertPosition
		{
			Top,
			Bottom
		}

		private static Tracer _Tracer = Tracer.GetTracer("NodeJoiner", "Joins XML Nodes, for inheritance and overriding");

		private readonly XmlDocument m_document;

		private readonly XmlSchemaSet m_schema;

		// The elements that got text from the node being joined. More of its text is added to them, inherited text is replaced.
		private readonly Dictionary<XmlNode, bool> m_joinedText = new Dictionary<XmlNode, bool>();

		public static XmlNode Override(XmlSchemaSet docSchema, XmlDocument document, XmlNode baseNode, XmlNode overrideNode)
		{
			XmlNode result = document.CreateNode(baseNode.NodeType, baseNode.Name, baseNode.NamespaceURI);
			NodeJoiner joiner = new NodeJoiner(docSchema, document);
			JoinAction joinAction = JoinAction.Append;
			joiner.GetJoinAction(overrideNode, ref joinAction);
			if (joinAction == JoinAction.Append)
			{
				joiner.ReplaceXmlNode(result, baseNode, null, false, JoinAction.Append);
				joiner.m_joinedText.Clear();
			}
			else if (joinAction == JoinAction.Remove)
			{
				XmlAttribute idAttribute = overrideNode.Attributes.GetNamedItem("id") as XmlAttribute;
				string id = (idAttribute != null) ? idAttribute.Value : "<Unknown id>";
				string message = string.Format("Removal of top-level asset is not supported, in {0}:{1} ({2})", overrideNode.Name, id, overrideNode.OwnerDocument.BaseURI);
				if (Game.Current.StopsAtDataErrors)
				{
					throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, message);
				}
				_Tracer.TraceError(message);
			}
			joiner.ReplaceXmlNode(result, overrideNode, null, false, joinAction);
			return result;
		}

		private XmlNode SelectSame(XmlNode destParent, XmlNode srcChild, bool idMatchRequired, bool replaceAny)
		{
			if (destParent.ChildNodes == null)
			{
				return null;
			}
			if (idMatchRequired)
			{
				foreach (XmlNode childNode in destParent.ChildNodes)
				{
					XmlNode match = SelectMatchingKey(childNode, srcChild);
					if (match != null)
					{
						return match;
					}
				}
			}
			else
			{
				if (replaceAny && destParent.ChildNodes.Count == 1)
				{
					return destParent.ChildNodes[0];
				}
				foreach (XmlNode childNode in destParent.ChildNodes)
				{
					if (childNode.Name == srcChild.Name)
					{
						return childNode;
					}
				}
			}
			return null;
		}

		public NodeJoiner(XmlSchemaSet docSchema, XmlDocument document)
		{
			m_schema = docSchema;
			m_document = document;
		}

		private XmlNode SelectMatchingKey(XmlNode destNode, XmlNode srcNode)
		{
			if (destNode.Attributes != null && srcNode.Attributes != null)
			{
				XmlAttribute srcId = srcNode.Attributes.GetNamedItem("id") as XmlAttribute;
				XmlAttribute destId = destNode.Attributes.GetNamedItem("id") as XmlAttribute;
				if (srcId != null && destId != null && srcId.Value == destId.Value)
				{
					return destNode;
				}
			}
			return null;
		}

		protected XmlSchemaObject GetObjectType(XmlNode node, XmlSchemaParticle parent)
		{
			if (node.SchemaInfo != null && node.SchemaInfo.SchemaType != null)
			{
				return node.SchemaInfo.SchemaType;
			}
			XmlQualifiedName qualName = new XmlQualifiedName(node.Name, node.NamespaceURI);
			if (parent != null)
			{
				XmlSchemaSequence sequence = parent as XmlSchemaSequence;
				XmlSchemaObjectCollection items = null;
				if (sequence != null)
				{
					items = sequence.Items;
				}
				XmlSchemaChoice choice = parent as XmlSchemaChoice;
				if (choice != null)
				{
					items = choice.Items;
				}
				if (items != null)
				{
					foreach (XmlSchemaParticle particle in items)
					{
						if (particle is XmlSchemaElement)
						{
							XmlSchemaElement itemElement = (XmlSchemaElement)particle;
							if (itemElement.QualifiedName == qualName)
							{
								return itemElement.ElementSchemaType;
							}
						}
					}
				}
			}
			else if (m_schema.GlobalTypes.Contains(qualName))
			{
				return m_schema.GlobalTypes[qualName];
			}
			return null;
		}

		private bool FindPrevNode(XmlSchemaComplexType complexType, XmlNode n, XmlSchemaElement element)
		{
			if (complexType.BaseXmlSchemaType != null)
			{
				XmlSchemaComplexType baseType = complexType.BaseXmlSchemaType as XmlSchemaComplexType;
				if (baseType != null && FindPrevNode(baseType, n, element))
				{
					return true;
				}
			}
			XmlSchemaSequence sequence = complexType.ContentTypeParticle as XmlSchemaSequence;
			if (sequence == null || sequence.Items == null)
			{
				return false;
			}
			foreach (XmlSchemaParticle particle in sequence.Items)
			{
				XmlSchemaElement itemElement = particle as XmlSchemaElement;
				if (itemElement != null && n.Name == itemElement.Name)
				{
					return true;
				}
				if (element == particle)
				{
					return false;
				}
			}
			return false;
		}

		private XmlSchemaElement FindInBase(XmlSchemaComplexType complexType, XmlQualifiedName childQualName)
		{
			if (complexType.BaseXmlSchemaType != null)
			{
				XmlSchemaComplexType baseType = complexType.BaseXmlSchemaType as XmlSchemaComplexType;
				if (baseType != null)
				{
					XmlSchemaElement found = FindInBase(baseType, childQualName);
					if (found != null)
					{
						return found;
					}
				}
			}
			XmlSchemaSequence sequence = complexType.ContentTypeParticle as XmlSchemaSequence;
			if (sequence == null || sequence.Items == null)
			{
				return null;
			}
			foreach (XmlSchemaParticle particle in sequence.Items)
			{
				XmlSchemaElement itemElement = particle as XmlSchemaElement;
				if (itemElement != null && itemElement.QualifiedName == childQualName)
				{
					return itemElement;
				}
			}
			return null;
		}

		private XmlNode AppendCorrespondedXmlNode(XmlNode XmlParentNode, XmlNode srcChild, XmlSchemaElement element, XmlSchemaComplexType parentType, InsertPosition insertPos)
		{
			XmlNode newNode = m_document.CreateNode(srcChild.NodeType, srcChild.Name, srcChild.NamespaceURI);
			if (element != null && element.Parent is XmlSchemaSequence && XmlParentNode.HasChildNodes)
			{
				XmlSchemaSequence sequence = (XmlSchemaSequence)element.Parent;
				XmlNode refChild = null;
				bool foundSame = false;
				foreach (XmlNode childNode in XmlParentNode.ChildNodes)
				{
					if (childNode.LocalName == element.Name)
					{
						if (insertPos == InsertPosition.Bottom)
						{
							refChild = childNode;
							foundSame = true;
						}
						else
						{
							return XmlParentNode.InsertBefore(newNode, childNode);
						}
					}
					else
					{
						if (foundSame)
						{
							break;
						}
						if (parentType != null && FindPrevNode(parentType, childNode, element))
						{
							refChild = childNode;
						}
					}
				}
				XmlParentNode.InsertAfter(newNode, refChild);
			}
			else if (insertPos == InsertPosition.Bottom)
			{
				XmlParentNode.AppendChild(newNode);
			}
			else
			{
				XmlParentNode.InsertAfter(newNode, null);
			}
			return newNode;
		}

		private void GetJoinAction(XmlNode theNode, ref JoinAction joinAction)
		{
			XmlAttribute attribute = theNode.Attributes["joinAction", "uri:ea.com:eala:asset:instance"];
			if (attribute != null)
			{
				try
				{
					joinAction = (JoinAction)Enum.Parse(typeof(JoinAction), attribute.Value, true);
				}
				catch (Exception innerException)
				{
					throw new BinaryAssetBuilderException(innerException, ErrorCode.SchemaValidation, "{0} not valid for joinAction, in {1}.  Valid values: Append, Replace, Remove", attribute.Value, theNode.Name);
				}
			}
		}

		private void GetInsertPosition(XmlNode theNode, ref InsertPosition insertPos)
		{
			XmlAttribute attribute = theNode.Attributes["insertPosition", "uri:ea.com:eala:asset:instance"];
			if (attribute != null)
			{
				try
				{
					insertPos = (InsertPosition)Enum.Parse(typeof(InsertPosition), attribute.Value, true);
				}
				catch (Exception innerException)
				{
					throw new BinaryAssetBuilderException(innerException, ErrorCode.SchemaValidation, "{0} not valid for insertPosition, in {1}.  Valid values: Top, Bottom", attribute.Value, theNode.Name);
				}
			}
		}

		private static void RemoveText(XmlNode node)
		{
			XmlNode child = node.FirstChild;
			while (child != null)
			{
				XmlNode next = child.NextSibling;
				if (child is XmlText || child is XmlCDataSection)
				{
					node.RemoveChild(child);
				}
				child = next;
			}
		}

		private void ReplaceXmlNode(XmlNode dest, XmlNode src, XmlSchemaParticle parent, bool parentsMatch, JoinAction parentAction)
		{
			XmlSchemaObject objectType = GetObjectType(src, parent);
			XmlSchemaComplexType complexType = objectType as XmlSchemaComplexType;
			if (src.ChildNodes != null && src.ChildNodes.Count != 0)
			{
				if (objectType == null)
				{
					throw new BinaryAssetBuilderException(ErrorCode.SchemaValidation, string.Format("The element {0} is not expected in {1}", src.Name, src.ParentNode.Name));
				}
				foreach (XmlNode childNode in src.ChildNodes)
				{
					XmlQualifiedName childQualName = new XmlQualifiedName(childNode.Name, childNode.NamespaceURI);
					if (childNode is XmlDeclaration || childNode is XmlComment || childNode is XmlProcessingInstruction)
					{
						continue;
					}
					if (childNode is XmlText || childNode is XmlCDataSection)
					{
						if (!m_joinedText.ContainsKey(dest))
						{
							RemoveText(dest);
							m_joinedText.Add(dest, true);
						}
						XmlNode textNode = m_document.CreateNode(childNode.NodeType, childNode.Name, childNode.NamespaceURI);
						textNode.Value = childNode.Value;
						dest.AppendChild(textNode);
						continue;
					}
					if (complexType == null)
					{
						throw new BinaryAssetBuilderException(ErrorCode.SchemaValidation, string.Format("The element {0} is not expected in {1}", src.Name, src.ParentNode.Name));
					}
					XmlSchemaElement element = FindInBase(complexType, childQualName);
					bool isSequence = complexType.ContentTypeParticle is XmlSchemaSequence;
					bool isChoice = complexType.ContentTypeParticle is XmlSchemaChoice;
					if (element == null && isSequence)
					{
						throw new BinaryAssetBuilderException(ErrorCode.XmlFormattingError, "Bad XML: unexpected {0} in {1}", childNode.Name, complexType.Name);
					}
					XmlNode destChild = null;
					bool replaceAny = isChoice && complexType.ContentTypeParticle.MaxOccurs <= 1m;
					bool idMatchRequired = (isSequence && element.MaxOccurs > 1m) || (isChoice && complexType.ContentTypeParticle.MaxOccurs > 1m);
					destChild = SelectSame(dest, childNode, idMatchRequired, replaceAny);
					bool childrenMatch = parentsMatch || destChild != null;
					JoinAction joinAction = parentAction;
					GetJoinAction(childNode, ref joinAction);
					InsertPosition insertPos = InsertPosition.Bottom;
					GetInsertPosition(childNode, ref insertPos);
					XmlAttribute srcIdAttribute = src.Attributes.GetNamedItem("id") as XmlAttribute;
					string srcId = (srcIdAttribute != null) ? srcIdAttribute.Value : "<Unknown id>";
					XmlAttribute childIdAttribute = childNode.Attributes.GetNamedItem("id") as XmlAttribute;
					string childId = (childIdAttribute != null) ? childIdAttribute.Value : "<Unknown id>";
					if (destChild != null)
					{
						XmlQualifiedName destQualName = new XmlQualifiedName(destChild.Name, destChild.NamespaceURI);
						if (destQualName != childQualName || joinAction == JoinAction.Remove || joinAction == JoinAction.Overwrite)
						{
							dest.RemoveChild(destChild);
							destChild = null;
						}
					}
					else if (joinAction == JoinAction.Remove)
					{
						string message = string.Format("{0}:{1} in {2}:{3} attempts to remove non-existent node", childNode.Name, childId, src.Name, srcId);
						if (Game.Current.StopsAtDataErrors)
						{
							throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, message);
						}
						_Tracer.TraceWarning(message);
					}
					if (joinAction != JoinAction.Remove)
					{
						if (destChild == null)
						{
							destChild = AppendCorrespondedXmlNode(dest, childNode, element, complexType, insertPos);
						}
						ReplaceXmlNode(destChild, childNode, complexType.ContentTypeParticle, childrenMatch, joinAction);
					}
				}
			}
			if (src.Value != null)
			{
				dest.Value = src.Value;
			}
			if (src.Attributes != null)
			{
				foreach (XmlAttribute attribute in src.Attributes)
				{
					if (!(attribute.NamespaceURI == "xmlns" || attribute.LocalName == "xmlns" || attribute.LocalName == "TypeId" || (attribute.NamespaceURI == "uri:ea.com:eala:asset:instance" && (attribute.LocalName == "insertPosition" || attribute.LocalName == "joinAction"))))
					{
						XmlAttribute destAttribute = dest.Attributes[attribute.LocalName];
						if (destAttribute == null)
						{
							destAttribute = m_document.CreateAttribute(attribute.Name, attribute.NamespaceURI);
							dest.Attributes.Append(destAttribute);
						}
						ReplaceNodeAttributes(attribute, complexType, ref destAttribute, ref dest);
					}
				}
			}
		}

		private static bool IsFlagModifier(string value)
		{
			return value[0] == '+' || value[0] == '-';
		}

		private void ReplaceNodeAttributes(XmlAttribute srcAttrib, XmlSchemaComplexType complexType, ref XmlAttribute destAttrib, ref XmlNode dest)
		{
			bool replaceValue = true;
			XmlQualifiedName name = new XmlQualifiedName(srcAttrib.Name);
			if (complexType != null && complexType.AttributeUses != null && complexType.AttributeUses.Contains(name))
			{
				XmlSchemaAttribute attribute = complexType.AttributeUses[name] as XmlSchemaAttribute;
				if (attribute != null)
				{
					XmlSchemaSimpleTypeList listType = attribute.AttributeSchemaType.Content as XmlSchemaSimpleTypeList;
					if (listType != null)
					{
						XmlSchemaSimpleTypeRestriction restriction = listType.BaseItemType.Content as XmlSchemaSimpleTypeRestriction;
						if (restriction != null)
						{
							XmlSchemaObjectEnumerator facets = restriction.Facets.GetEnumerator();
							bool isEnumeration = restriction.Facets.Count > 0;
							while (facets.MoveNext())
							{
								object facet = facets.Current;
								if (!(facet is XmlSchemaEnumerationFacet))
								{
									isEnumeration = false;
									break;
								}
							}
							// Any white space separates them.
							string[] values = srcAttrib.Value.Split((char[])null, StringSplitOptions.RemoveEmptyEntries);
							if (isEnumeration && Array.Exists(values, IsFlagModifier))
							{
								replaceValue = false;
								foreach (string value in values)
								{
									string modifier = value[0].ToString();
									string flagName = value.Substring(1);
									// The empty entries stay, so that extra spaces of the list, and with them the asset's hash, are unchanged.
									string[] flags = destAttrib.Value.Split(' ', '\t', '\r', '\n');
									switch (modifier)
									{
									case "+":
										if (Array.IndexOf(flags, flagName) < 0)
										{
											destAttrib.Value += " " + flagName;
										}
										break;
									case "-":
									{
										if (Array.IndexOf(flags, flagName) >= 0)
										{
											for (int i = 0; i < flags.Length; i++)
											{
												if (flags[i] == flagName)
												{
													flags[i] = "";
												}
											}
											destAttrib.Value = string.Join(" ", flags);
											break;
										}
										string message = string.Format("Invalid removal of bitflag {0} from attribute {1} in node {2} in document {3}", flagName, destAttrib.Name, dest.Name, m_document.BaseURI);
										throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, message);
									}
									default:
									{
										string message = string.Format("Illegal form for +/- override.  Modifier {0} either missing or not recognized. Attribute {1} in node {2} in document {3}", modifier + "" + flagName, destAttrib.Name, dest.Name, m_document.BaseURI);
										throw new BinaryAssetBuilderException(ErrorCode.InheritFromError, message);
									}
									}
								}
							}
						}
					}
				}
			}
			if (replaceValue)
			{
				destAttrib.Value = srcAttrib.Value;
			}
		}
	}
}
