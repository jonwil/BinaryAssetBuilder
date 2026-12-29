using System;
using System.Collections.Generic;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Xml;

namespace BinaryAssetBuilder.Core
{
	public class FileNameXmlResolver : XmlUrlResolver
	{
		private string _BaseDirectory;

		private IList<PathMapItem> _Paths = new List2<PathMapItem>();

		public IList<PathMapItem> Paths
		{
			get
			{
				return _Paths;
			}
		}

		public FileNameXmlResolver(string baseDirectory)
		{
			_BaseDirectory = baseDirectory;
		}

		[DllImport("shlwapi.dll")]
		private static extern bool PathRelativePathTo(StringBuilder result, string from, uint typeFrom, string to, uint typeTo);

		public override object GetEntity(Uri absoluteUri, string role, Type ofObjectToReturn)
		{
			string path = string.Empty;
			string sourceUri = absoluteUri.OriginalString;
			if (absoluteUri.Scheme == "data" || absoluteUri.Scheme == "art" || absoluteUri.Scheme == "audio")
			{
				path = FileNameResolver.ResolvePath(_BaseDirectory, absoluteUri.OriginalString);
				absoluteUri = new Uri(path);
			}
			else if (absoluteUri.Scheme == "file")
			{
				StringBuilder relativePath = new StringBuilder(260);
				if (PathRelativePathTo(relativePath, _BaseDirectory, 16, absoluteUri.LocalPath, 128))
				{
					sourceUri = relativePath.ToString();
					path = absoluteUri.LocalPath;
				}
				else
				{
					throw new BinaryAssetBuilderException(ErrorCode.IllegalPath, "Illegal absolute path used in XInclude statement: {0}", absoluteUri.AbsolutePath);
				}
			}
			else
			{
				throw new BinaryAssetBuilderException(ErrorCode.IllegalPath, "Illegal URI scheme used in XInclude statement: {0}", absoluteUri.OriginalString);
			}
			_Paths.Add(new PathMapItem(sourceUri, path));
			return base.GetEntity(absoluteUri, role, ofObjectToReturn);
		}
	}

	public class FileNameResolver
	{
		private static Tracer _Tracer = Tracer.GetTracer("FileNameResolver", "Resolves aliased path names specified in documents");

		private static char[] SplitCharacters = new char[] { ':' };

		public static FileNameXmlResolver GetXmlResolver(string baseDirectory)
		{
			return new FileNameXmlResolver(baseDirectory);
		}

		private static string BuildPathProbe(string baseDirectory, string templatePath)
		{
			if (templatePath == "*")
			{
				return baseDirectory;
			}
			return Path.GetFullPath(Path.Combine(Settings.Current.DataRoot, templatePath));
		}

		public static string ResolvePath(string baseDirectory, string targetPath)
		{
			string result = null;
			if (!Path.IsPathRooted(baseDirectory))
			{
				throw new BinaryAssetBuilderException(ErrorCode.InternalError, "An illegal relative path {0} is used as base directory. This is a bug in the code and needs to be fixed.", baseDirectory);
			}
			if (Path.IsPathRooted(targetPath))
			{
				result = targetPath;
			}
			else
			{
				string[] parts = targetPath.Split(SplitCharacters);
				if (parts.Length == 1)
				{
					result = Path.GetFullPath(Path.Combine(baseDirectory, targetPath));
				}
				else
				{
					if (parts.Length > 2)
					{
						throw new BinaryAssetBuilderException(ErrorCode.IllegalPath, "An illegal path {0} is used as a reference to another asset or document.", targetPath);
					}
					string relativePath = parts[1].Replace('/', '\\');
					string alias = parts[0].ToLower();
					if (alias == "art")
					{
						if (string.IsNullOrEmpty(ShPath.RemoveFileSpec(relativePath)))
						{
							foreach (string artPath in Settings.Current.ArtPaths)
							{
								string directory = (artPath == "*") ? baseDirectory : Path.Combine(artPath, relativePath.Substring(0, Math.Min(2, relativePath.Length)));
								if (!string.IsNullOrEmpty(Settings.Current.Postfix))
								{
									string postfixedName = string.Format("{0}_{1}{2}", Path.GetFileNameWithoutExtension(relativePath), Settings.Current.Postfix, Path.GetExtension(relativePath));
									result = Path.GetFullPath(Path.Combine(directory, postfixedName));
									if (File.Exists(result))
									{
										break;
									}
								}
								result = Path.GetFullPath(Path.Combine(directory, relativePath));
								if (File.Exists(result))
								{
									break;
								}
							}
						}
						else
						{
							result = SearchPaths(baseDirectory, relativePath, Settings.Current.ArtPaths);
						}
					}
					else if (alias == "data")
					{
						result = SearchPaths(baseDirectory, relativePath, Settings.Current.DataPaths);
					}
					else if (alias == "audio")
					{
						result = SearchPaths(baseDirectory, relativePath, Settings.Current.AudioPaths);
					}
					else if (alias == "root")
					{
						result = Path.GetFullPath(Path.Combine(Settings.Current.DataRoot, relativePath));
					}
					else
					{
						throw new BinaryAssetBuilderException(ErrorCode.IllegalPathAlias, "An illegal alias {0} is used in path {1}.", alias, targetPath);
					}
				}
			}
			_Tracer.TraceData("Result: {0}", result);
			return result;
		}

		// The path of a file relative to a folder, or null if the file is not in it.
		private static string GetPathBelow(string directory, string filename)
		{
			if (string.IsNullOrEmpty(directory))
			{
				return null;
			}
			string prefix = directory.TrimEnd('\\', '/') + "\\";
			return filename.StartsWith(prefix, StringComparison.OrdinalIgnoreCase) ? filename.Substring(prefix.Length) : null;
		}

		// The path of a file relative to the first data path that holds it, or null if none does.
		public static string GetPathFromRoot(string filename)
		{
			foreach (string dataPath in Settings.Current.DataPaths)
			{
				string pathFromRoot = GetPathBelow(dataPath, filename);
				if (pathFromRoot != null)
				{
					return pathFromRoot;
				}
			}
			return null;
		}

		private static string SearchPaths(string baseDirectory, string path, string[] includePaths)
		{
			string result = null;
			if (includePaths.Length > 1)
			{
				foreach (string includePath in includePaths)
				{
					result = ShPath.Canonicalize(Path.Combine((includePath == "*") ? baseDirectory : includePath, path));
					if (File.Exists(result))
					{
						return result;
					}
				}
			}
			else if (includePaths.Length > 0)
			{
				result = ShPath.Canonicalize(Path.Combine((includePaths[0] == "*") ? baseDirectory : includePaths[0], path));
			}
			return result;
		}
	}
}
