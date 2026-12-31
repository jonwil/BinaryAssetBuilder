using System;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using System.Runtime.Loader;
using System.Security.Cryptography;
using System.Text;
using EALABuild;
using Microsoft.CodeAnalysis;
using Microsoft.CodeAnalysis.CSharp;
using Microsoft.CodeAnalysis.Text;

namespace EALAModStudio
{
	// Creates the class of a build script that implements EALABuildScript. Compiling takes longer than a small mod does to build.
	// So the default script is also a part of EALABuild.dll, and a script that was changed is kept as it was compiled last.
	static class ScriptLoader
	{
		private const string DefaultScript = "defaultscript.cs";

		public static EALABuildScript Load(string file)
		{
			if (!File.Exists(file))
			{
				throw new FileNotFoundException(string.Format("Build script {0} not found.", file) +
					(file == DefaultScript ? "\nEALAModStudio has to be in the folder of a Mod SDK, together with " + DefaultScript + " and the Tools folder." : ""));
			}
			byte[] script = File.ReadAllBytes(file);
			Assembly buildLibrary = typeof(EALABuildScript).Assembly;
			if (script.AsSpan().SequenceEqual(ReadDefaultScript(buildLibrary)))
			{
				return Create(buildLibrary, file);
			}
			string compiledFile = file + ".compiled";
			byte[] key = GetKey(script, buildLibrary);
			byte[] library = ReadCompiled(compiledFile, key);
			if (library == null)
			{
				library = Compile(script, Path.GetFullPath(file), buildLibrary.Location);
				WriteCompiled(compiledFile, key, library);
			}
			return Create(AssemblyLoadContext.Default.LoadFromStream(new MemoryStream(library)), file);
		}

		private static byte[] ReadDefaultScript(Assembly buildLibrary)
		{
			using (Stream stream = buildLibrary.GetManifestResourceStream(DefaultScript))
			using (MemoryStream script = new MemoryStream())
			{
				stream.CopyTo(script);
				return script.ToArray();
			}
		}

		// A compiled script fits the script, the library and the version of .NET it was compiled with.
		private static byte[] GetKey(byte[] script, Assembly buildLibrary)
		{
			using (IncrementalHash hash = IncrementalHash.CreateHash(HashAlgorithmName.SHA256))
			{
				hash.AppendData(script);
				hash.AppendData(File.ReadAllBytes(buildLibrary.Location));
				hash.AppendData(Encoding.UTF8.GetBytes(Environment.Version.ToString()));
				return hash.GetHashAndReset();
			}
		}

		// The file holds the key, the hash of the library and the library.
		private static byte[] ReadCompiled(string file, byte[] key)
		{
			try
			{
				if (!File.Exists(file))
				{
					return null;
				}
				byte[] content = File.ReadAllBytes(file);
				int start = key.Length + SHA256.HashSizeInBytes;
				if (content.Length <= start || !content.AsSpan(0, key.Length).SequenceEqual(key))
				{
					return null;
				}
				byte[] library = content.AsSpan(start).ToArray();
				return content.AsSpan(key.Length, SHA256.HashSizeInBytes).SequenceEqual(SHA256.HashData(library)) ? library : null;
			}
			catch (Exception e) when (e is IOException || e is UnauthorizedAccessException)
			{
				return null;
			}
		}

		private static void WriteCompiled(string file, byte[] key, byte[] library)
		{
			try
			{
				using (FileStream stream = File.Create(file))
				{
					stream.Write(key);
					stream.Write(SHA256.HashData(library));
					stream.Write(library);
				}
			}
			catch (Exception e) when (e is IOException || e is UnauthorizedAccessException)
			{
				// It is compiled again the next time.
			}
		}

		private static byte[] Compile(byte[] script, string path, string buildLibrary)
		{
			SourceText source = SourceText.From(new MemoryStream(script), Encoding.UTF8);
			List<MetadataReference> references = new List<MetadataReference>();
			foreach (string library in ((string)AppContext.GetData("TRUSTED_PLATFORM_ASSEMBLIES")).Split(Path.PathSeparator))
			{
				if (File.Exists(library))
				{
					references.Add(MetadataReference.CreateFromFile(library));
				}
			}
			if (!references.Exists(reference => string.Equals(Path.GetFileName(reference.Display), Path.GetFileName(buildLibrary), StringComparison.OrdinalIgnoreCase)))
			{
				references.Add(MetadataReference.CreateFromFile(buildLibrary));
			}
			CSharpCompilation compilation = CSharpCompilation.Create("BuildScript", new SyntaxTree[] { CSharpSyntaxTree.ParseText(source, path: path) }, references,
				new CSharpCompilationOptions(OutputKind.DynamicallyLinkedLibrary, optimizationLevel: OptimizationLevel.Release));
			using (MemoryStream library = new MemoryStream())
			{
				List<string> errors = new List<string>();
				foreach (Diagnostic diagnostic in compilation.Emit(library).Diagnostics)
				{
					if (diagnostic.Severity == DiagnosticSeverity.Error)
					{
						errors.Add(diagnostic.ToString());
					}
				}
				if (errors.Count > 0)
				{
					throw new InvalidOperationException(string.Join(Environment.NewLine, errors));
				}
				return library.ToArray();
			}
		}

		private static EALABuildScript Create(Assembly assembly, string file)
		{
			foreach (Type type in assembly.GetTypes())
			{
				if (typeof(EALABuildScript).IsAssignableFrom(type) && type.IsClass && !type.IsAbstract)
				{
					return (EALABuildScript)Activator.CreateInstance(type);
				}
			}
			throw new InvalidOperationException(string.Format("No class in {0} implements EALABuildScript.", file));
		}
	}
}
