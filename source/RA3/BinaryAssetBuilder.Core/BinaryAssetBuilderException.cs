using System;
using System.Runtime.Serialization;
using System.Xml;
using System.Xml.Schema;
using BinaryAssetBuilder.Core;

namespace BinaryAssetBuilder
{
	public enum ErrorCode
	{
		InternalError = 1,
		ReadingSchema,
		IllegalPath,
		SchemaValidation,
		DuplicateInstance,
		UnknownReference,
		ReferencingError,
		CircularDependency,
		MissingReference,
		InheritFromError,
		InputXmlFileNotFound,
		NoDataRootSpecified,
		TextureAssetDependency,
		IllegalPathAlias,
		DuplicateDefine,
		HashCollision,
		BadTextureFile,
		ExpressionEvaluationError,
		DependencyCacheFailure,
		OverridingSameNameInSameFile,
		FileNotFound,
		InvalidArgument,
		XmlFormattingError,
		LockedFile,
		UnexpectedSize,
		NetworkCacheFailure,
		NoIdAttributeForAsset,
		InvalidCustomDataFilePath,
		ErrorContactingBabClient,
		PathMonitor,
		GameDataVerification
	}

	[Serializable]
	public class BinaryAssetBuilderException : ApplicationException
	{
		private ErrorCode _ErrorCode;

		public BinaryAssetBuilderException(SerializationInfo info, StreamingContext context)
			: base(info, context)
		{
			_ErrorCode = (ErrorCode)info.GetValue("_ErrorCode", typeof(ErrorCode));
		}

		public override void GetObjectData(SerializationInfo info, StreamingContext context)
		{
			info.AddValue("_ErrorCode", _ErrorCode);
			base.GetObjectData(info, context);
		}

		public BinaryAssetBuilderException(ErrorCode e, string message, params object[] args)
			: base(FormatMessage(message, args))
		{
			_ErrorCode = e;
		}

		public BinaryAssetBuilderException(Exception innerException, ErrorCode e, string message, params object[] args)
			: base(FormatMessage(message, args), innerException)
		{
			_ErrorCode = e;
		}

		public BinaryAssetBuilderException(Exception innerException, ErrorCode e)
			: base(e.ToString(), innerException)
		{
			_ErrorCode = e;
		}

		// Text without arguments can hold braces of its own.
		private static string FormatMessage(string message, object[] args)
		{
			return (args == null || args.Length == 0) ? message : string.Format(message, args);
		}

		public ErrorCode ErrorCode
		{
			get
			{
				return _ErrorCode;
			}
		}

		public void Trace(Tracer tracer)
		{
			if (tracer == null)
			{
				tracer = Tracer.GetTracer("Default Tracer", string.Empty);
			}
			if (InnerException != null)
			{
				if (InnerException is XmlSchemaValidationException)
				{
					XmlSchemaValidationException validationException = InnerException as XmlSchemaValidationException;
					tracer.TraceException("{4}:\n   XML validation error encountered in {0} (line {1}, position {2}):\n      {3}", validationException.SourceUri, validationException.LineNumber, validationException.LinePosition, validationException.Message, Message);
				}
				else if (InnerException is XmlException)
				{
					XmlException xmlError = InnerException as XmlException;
					tracer.TraceException("{4}:\n   XML formatting error encountered in {0} (line {1}, position {2}):\n      {3}", xmlError.SourceUri, xmlError.LineNumber, xmlError.LinePosition, xmlError.Message, Message);
				}
				else if (InnerException is XmlSchemaException)
				{
					XmlSchemaException schemaException = InnerException as XmlSchemaException;
					string objectName = "<Name Not Available>";
					if (schemaException.SourceSchemaObject != null)
					{
						XmlSchemaAttribute attribute = schemaException.SourceSchemaObject as XmlSchemaAttribute;
						XmlSchemaElement element = schemaException.SourceSchemaObject as XmlSchemaElement;
						if (attribute != null)
						{
							objectName = attribute.Name;
						}
						else if (element != null)
						{
							objectName = element.Name;
						}
					}
					tracer.TraceException("{5}:\n   Schema error encountered in {0} (object: {4}, line {1}, position {2}):\n      {3}", schemaException.SourceUri, schemaException.LineNumber, schemaException.LinePosition, schemaException.Message, objectName, Message);
				}
				else
				{
					tracer.TraceException(string.Format("{0}:\n   {1}", Message, InnerException.Message));
				}
			}
			else
			{
				tracer.TraceException(Message);
			}
		}
	}
}
