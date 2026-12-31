using System;
using System.Collections.Generic;
using System.Reflection;
using System.Xml;

namespace BinaryAssetBuilder.Core
{
	public interface IExpressionEvaluator
	{
		void EvaluateDefinition(Definition definition);

		string Evaluate(string expression);
	}

	public class XIncludingReaderWrapper
	{
		private static Tracer _Tracer = Tracer.GetTracer("XIncludingReader", "Provides xi:include reading functionality");

		// The library remembers the files it has included with weak references. Another thread could make the garbage collector take
		// one at the moment it is used.
		private class IncludedFiles : Dictionary<string, WeakReference>, IDictionary<string, WeakReference>
		{
			private readonly List<object> _Files = new List<object>();

			void IDictionary<string, WeakReference>.Add(string path, WeakReference file)
			{
				_Files.Add(file.Target);
				Add(path, file);
			}
		}

		// The library is not made for more than one thread, so this is to be locked for a document that includes something.
		public static readonly object Lock = new object();

		private static Assembly _Lib = null;

		// Also makes the library forget the files that were included in the last build.
		public static void LoadAssembly()
		{
			try
			{
				_Lib = Assembly.Load("Mvp.Xml");
				foreach (string typeName in new string[] { "Mvp.Xml.XInclude.XIncludingReader", "Mvp.Xml.XPointer.XPointerReader" })
				{
					_Lib.GetType(typeName).GetField("_cache", BindingFlags.Static | BindingFlags.NonPublic).SetValue(null, new IncludedFiles());
				}
			}
			catch (Exception)
			{
				_Lib = null;
				_Tracer.TraceError("Could not load XIncludingReader from Mvp.Xml.Dll. xi:include is disabled");
			}
		}

		public static XmlReader GetReader(XmlReader reader, FileNameXmlResolver resolver)
		{
			try
			{
				if (_Lib != null)
				{
					Type type = _Lib.GetType("Mvp.Xml.XInclude.XIncludingReader");
					object[] args = new object[] { reader };
					object xincludeReader = _Lib.CreateInstance("Mvp.Xml.XInclude.XIncludingReader", false, BindingFlags.CreateInstance, null, args, null, null);
					object[] resolverArgs = new object[] { resolver };
					type.InvokeMember("XmlResolver", BindingFlags.SetProperty, null, xincludeReader, resolverArgs);
					return (XmlReader)xincludeReader;
				}
			}
			catch (Exception)
			{
				_Tracer.TraceError("Could not load XIncludingReader from Mvp.Xml.Dll. xi:include is disabled");
			}
			return null;
		}
	}

	public class ExpressionEvaluatorWrapper
	{
		private static Tracer _Tracer = Tracer.GetTracer("XIncludingReader", "Provides xi:include reading functionality");

		private static Assembly _Lib = null;

		public static void LoadAssembly()
		{
			try
			{
				_Lib = Assembly.Load("BinaryAssetBuilder.ExpressionEval");
				_Lib.GetType("BinaryAssetBuilder.ExpressionEval.ExpressionEvaluator");
			}
			catch (Exception)
			{
				_Lib = null;
				_Tracer.TraceError("Could not load ExpressionEvaluator from BinaryAssetBuilder.ExpressionEval.dll. Expressions are disabled");
			}
		}

		public static IExpressionEvaluator GetEvaluator(AssetDeclarationDocument document)
		{
			try
			{
				if (_Lib != null)
				{
					object[] args = new object[] { document };
					return (IExpressionEvaluator)_Lib.CreateInstance("BinaryAssetBuilder.ExpressionEval.ExpressionEvaluator", false, BindingFlags.CreateInstance, null, args, null, null);
				}
			}
			catch (Exception)
			{
				_Tracer.TraceError("Could not load ExpressionEvaluator from BinaryAssetBuilder.ExpressionEval.dll. Expressions are disabled");
			}
			return null;
		}
	}
}
