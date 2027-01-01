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
		private readonly Settings _Settings;

		private string _BaseDirectory;

		private IList<PathMapItem> _Paths = new List<PathMapItem>();

		public IList<PathMapItem> Paths
		{
			get
			{
				return _Paths;
			}
		}

		public FileNameXmlResolver(Settings settings, string baseDirectory)
		{
			_Settings = settings;
			_BaseDirectory = baseDirectory;
		}

		[DllImport("shlwapi.dll", CharSet = CharSet.Unicode)]
		private static extern bool PathRelativePathTo(StringBuilder result, string from, uint typeFrom, string to, uint typeTo);

		public override object GetEntity(Uri absoluteUri, string role, Type ofObjectToReturn)
		{
			string path = string.Empty;
			string sourceUri = absoluteUri.OriginalString;
			if (absoluteUri.Scheme == "data" || absoluteUri.Scheme == "art" || absoluteUri.Scheme == "audio")
			{
				path = FileNameResolver.ResolvePath(_Settings, _BaseDirectory, absoluteUri.OriginalString);
				absoluteUri = new Uri(FileNameResolver.GetAddress(path));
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

		// What the XML classes find a file by. In a path with "%41" and a letter that is not in ASCII, they would take the first for an "A".
		public static string GetAddress(string path)
		{
			if (!path.Contains('%'))
			{
				return path;
			}
			string address = Uri.EscapeDataString(path.Replace('\\', '/')).Replace("%2F", "/").Replace("%3A", ":");
			return (address.StartsWith("//") ? "file:" : "file:///") + address;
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
			return ResolvePath(Settings.Current, baseDirectory, targetPath);
		}

		public static string ResolvePath(Settings settings, string baseDirectory, string targetPath)
		{
			return Trace(FindPath(settings, baseDirectory, targetPath));
		}

		// The same without a message
		public static string FindPath(Settings settings, string baseDirectory, string targetPath)
		{
			return FindPath(settings, baseDirectory, targetPath, null, false);
		}

		// The path of a document that another one includes
		public static string ResolveInclude(Settings settings, string includingFile, string targetPath, InclusionType type)
		{
			return Trace(FindInclude(settings, includingFile, targetPath, type));
		}

		public static string FindInclude(Settings settings, string includingFile, string targetPath, InclusionType type)
		{
			return FindPath(settings, Path.GetDirectoryName(includingFile), targetPath, includingFile, type == InclusionType.All);
		}

		private static string Trace(string result)
		{
			_Tracer.TraceData("Result: {0}", result);
			return result;
		}

		private static string FindPath(Settings settings, string baseDirectory, string targetPath, string includingFile, bool isPartOfMod)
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
						if (string.IsNullOrEmpty(Path.GetDirectoryName(relativePath)))
						{
							foreach (string artPath in settings.ArtPaths)
							{
								string directory = (artPath == "*") ? baseDirectory : Path.Combine(artPath, relativePath.Substring(0, Math.Min(2, relativePath.Length)));
								if (!string.IsNullOrEmpty(settings.Postfix))
								{
									string postfixedName = string.Format("{0}_{1}{2}", Path.GetFileNameWithoutExtension(relativePath), settings.Postfix, Path.GetExtension(relativePath));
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
							SearchPaths(baseDirectory, relativePath, settings.ArtPaths, out result);
						}
					}
					else if (alias == "data")
					{
						// The game's files come first, so that a mod can have files with the same names and still refer to the game's.
						// What a mod includes as a part of itself is its own file, if it has one.
						bool isFound = SearchPaths(baseDirectory, relativePath, settings.DataPaths, out result);
						string modFile;
						if ((isPartOfMod || !isFound) && SearchPaths(baseDirectory, relativePath, settings.ModDataPaths, out modFile) && !modFile.Equals(includingFile, StringComparison.OrdinalIgnoreCase))
						{
							result = modFile;
						}
					}
					else if (alias == "audio")
					{
						SearchPaths(baseDirectory, relativePath, settings.AudioPaths, out result);
					}
					else if (alias == "root")
					{
						result = Path.GetFullPath(Path.Combine(settings.DataRoot, relativePath));
					}
					else
					{
						throw new BinaryAssetBuilderException(ErrorCode.IllegalPathAlias, "An illegal alias {0} is used in path {1}.", alias, targetPath);
					}
				}
			}
			return result;
		}

		// The path of a file relative to a folder, or null if the file is not in it.
		public static string GetPathBelow(string directory, string filename)
		{
			if (string.IsNullOrEmpty(directory))
			{
				return null;
			}
			string prefix = directory.TrimEnd('\\', '/') + "\\";
			return filename.StartsWith(prefix, StringComparison.OrdinalIgnoreCase) ? filename.Substring(prefix.Length) : null;
		}

		// The path of a file relative to the data root, or to the first data path that holds it, or null if none does.
		public static string GetPathFromRoot(string filename)
		{
			if (Game.Current.HasPathsFromDataRoot)
			{
				return GetPathBelow(Settings.Current.DataRoot, filename);
			}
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

		// Returns whether one of the folders has the file. If none has it, the result is the path in the last one.
		private static bool SearchPaths(string baseDirectory, string path, string[] includePaths, out string result)
		{
			result = null;
			foreach (string includePath in includePaths)
			{
				result = Path.GetFullPath(Path.Combine((includePath == "*") ? baseDirectory : includePath, path));
				if (File.Exists(result))
				{
					return true;
				}
			}
			return false;
		}
	}
}
