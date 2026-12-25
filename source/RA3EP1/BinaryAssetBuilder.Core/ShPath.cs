using System;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Windows.Forms;

namespace BinaryAssetBuilder.Core
{
	[Flags]
	public enum PathCharType
	{
		Invalid = 0,
		ValidLongFileNameChar = 1,
		ValidShortFileNameChar = 2,
		Wildcard = 4,
		Separator = 8
	}

	[Flags]
	public enum AutoComplete : uint
	{
		Default = 0,
		Filesystem = 1,
		UrlHistory = 2,
		UrlMru = 4,
		UrlAll = 6,
		UseTab = 8,
		FileSystemOnly = 0x10,
		FileSystemDirectories = 0x20,
		AutoSuggestForceOn = 0x10000000,
		AutoSuggestForceOff = 0x20000000,
		AutoAppendForceOn = 0x40000000,
		AutoAppendForceOff = 0x80000000
	}

	public static class ShPath
	{
		private static class User32
		{
			[DllImport("user32.dll")]
			public static extern IntPtr GetDC(IntPtr hwnd);

			[DllImport("user32.dll")]
			public static extern int ReleaseDC(IntPtr hwnd, IntPtr hdc);
		}

		private static class Gdi32
		{
			[DllImport("gdi32.dll")]
			public static extern bool DeleteDC(IntPtr hdc);

			[DllImport("gdi32.dll")]
			public static extern IntPtr CreateCompatibleDC(IntPtr hdc);

			[DllImport("gdi32.dll")]
			public static extern IntPtr SelectObject(IntPtr hdc, IntPtr hobject);
		}

		private static class Shlwapi
		{
			[DllImport("shlwapi.dll")]
			public static extern IntPtr PathAddBackslash(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathAddExtension(StringBuilder path, string extension);

			[DllImport("shlwapi.dll")]
			public static extern bool PathAppend(StringBuilder path, string more);

			[DllImport("shlwapi.dll")]
			public static extern string PathBuildRoot(StringBuilder result, int drive);

			[DllImport("shlwapi.dll")]
			public static extern bool PathCanonicalize(StringBuilder result, string path);

			[DllImport("shlwapi.dll")]
			public static extern IntPtr PathCombine(StringBuilder result, string directory, string file);

			[DllImport("shlwapi.dll")]
			public static extern bool PathCompactPath(IntPtr dc, StringBuilder result, uint width);

			[DllImport("shlwapi.dll")]
			public static extern bool PathCompactPathEx(StringBuilder result, string path, uint maxLength, uint flags);

			[DllImport("shlwapi.dll")]
			public static extern int PathCommonPrefix(string path1, string path2, StringBuilder result);

			[DllImport("shlwapi.dll")]
			public static extern bool PathFileExists(string path);

			[DllImport("shlwapi.dll")]
			public static extern string PathFindExtension(string path);

			[DllImport("shlwapi.dll")]
			public static extern string PathFindFileName(string path);

			[DllImport("shlwapi.dll")]
			public static extern string PathFindNextComponent(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathFindOnPath(StringBuilder file, string[] otherDirectories);

			[DllImport("shlwapi.dll")]
			public static extern string PathGetArgs(string path);

			[DllImport("shlwapi.dll")]
			public static extern string PathFindSuffixArray(string path, string[] suffixes, int arraySize);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsLFNFileSpec(string path);

			[DllImport("shlwapi.dll")]
			public static extern PathCharType PathGetCharType(char ch);

			[DllImport("shlwapi.dll")]
			public static extern int PathGetDriveNumber(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsDirectory(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsDirectoryEmpty(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsFileSpec(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsPrefix(string prefix, string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsRelative(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsRoot(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsSameRoot(string path1, string path2);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsUNC(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsNetworkPath(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsUNCServer(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsUNCServerShare(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsContentType(string path, string contentType);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsURL(string path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathMakePretty(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathMatchSpec(string file, string pszSpec);

			[DllImport("shlwapi.dll")]
			public static extern int PathParseIconLocation(StringBuilder pszIconFile);

			[DllImport("shlwapi.dll")]
			public static extern void PathQuoteSpaces(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathRelativePathTo(StringBuilder result, string from, FileAttributes fromAttributes, string to, FileAttributes toAttributes);

			[DllImport("shlwapi.dll")]
			public static extern void PathRemoveArgs(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern string PathRemoveBackslash(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern void PathRemoveBlanks(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern void PathRemoveExtension(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathRemoveFileSpec(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathRenameExtension(StringBuilder path, string extension);

			[DllImport("shlwapi.dll")]
			public static extern bool PathSearchAndQualify(string path, StringBuilder result, uint bufferSize);

			[DllImport("shlwapi.dll")]
			public static extern string PathSkipRoot(string path);

			[DllImport("shlwapi.dll")]
			public static extern void PathStripPath(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathStripToRoot(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern void PathUnquoteSpaces(StringBuilder lpsz);

			[DllImport("shlwapi.dll")]
			public static extern bool PathMakeSystemFolder(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathUnmakeSystemFolder(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathIsSystemFolder(string path, FileAttributes dwAttrb);

			[DllImport("shlwapi.dll")]
			public static extern void PathUndecorate(StringBuilder path);

			[DllImport("shlwapi.dll")]
			public static extern bool PathUnExpandEnvStrings(string path, StringBuilder result, uint cchBuf);
		}

		private const int MaxPath = 260;

		public static string AddBackslash(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			if (!(Shlwapi.PathAddBackslash(buffer) != IntPtr.Zero))
			{
				return null;
			}
			return buffer.ToString();
		}

		public static bool AddBackslash(StringBuilder path)
		{
			return Shlwapi.PathAddBackslash(path) != IntPtr.Zero;
		}

		public static string PathAddExtension(string path, string extension)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			if (!Shlwapi.PathAddExtension(buffer, extension))
			{
				return null;
			}
			return buffer.ToString();
		}

		public static bool AddExtension(StringBuilder path, string extension)
		{
			return Shlwapi.PathAddExtension(path, extension);
		}

		public static string BuildRoot(int drive)
		{
			string root = Shlwapi.PathBuildRoot(new StringBuilder(MaxPath), drive);
			if (!string.IsNullOrEmpty(root))
			{
				return root;
			}
			return null;
		}

		public static string Canonicalize(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			if (!Shlwapi.PathCanonicalize(buffer, path))
			{
				return null;
			}
			return buffer.ToString();
		}

		public static string Combine(string path, string more)
		{
			StringBuilder buffer = new StringBuilder(MaxPath);
			if (!(Shlwapi.PathCombine(buffer, path, more) != IntPtr.Zero))
			{
				return null;
			}
			return buffer.ToString();
		}

		public static bool Append(StringBuilder path, string more)
		{
			return Shlwapi.PathAppend(path, more);
		}

		public static bool SetControlText(Control control, string path)
		{
			IWin32Window window = control;
			StringBuilder compactPath = new StringBuilder(path, MaxPath);
			IntPtr windowDC = User32.GetDC(window.Handle);
			IntPtr memoryDC = Gdi32.CreateCompatibleDC(windowDC);
			User32.ReleaseDC(window.Handle, windowDC);
			Gdi32.SelectObject(memoryDC, control.Font.ToHfont());
			bool result = Shlwapi.PathCompactPath(memoryDC, compactPath, (uint)(control.ClientSize.Width - 10));
			Gdi32.DeleteDC(memoryDC);
			if (result)
			{
				control.Text = compactPath.ToString();
			}
			return result;
		}

		public static string CompactPath(string path, uint maxLength)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			if (!Shlwapi.PathCompactPathEx(buffer, path, maxLength, 0))
			{
				return null;
			}
			return buffer.ToString();
		}

		public static string GetCommonPrefix(string path1, string path2)
		{
			StringBuilder buffer = new StringBuilder(MaxPath);
			if (Shlwapi.PathCommonPrefix(path1, path2, buffer) <= 0)
			{
				return string.Empty;
			}
			return buffer.ToString();
		}

		public static bool FileExists(string path)
		{
			return Shlwapi.PathFileExists(path);
		}

		public static string FindExtension(string path)
		{
			return Shlwapi.PathFindExtension(path);
		}

		public static string FindFileName(string path)
		{
			return Shlwapi.PathFindFileName(path);
		}

		public static string FindNextComponent(string path)
		{
			return Shlwapi.PathFindNextComponent(path);
		}

		public static string FindOnPath(string file)
		{
			return FindOnPath(file, null);
		}

		public static string FindOnPath(string file, string[] otherDirectories)
		{
			string[] directories = null;
			if (otherDirectories != null)
			{
				if (otherDirectories.Length > 0 && otherDirectories[otherDirectories.Length - 1] == null)
				{
					directories = otherDirectories;
				}
				else
				{
					directories = new string[otherDirectories.Length + 1];
					Array.Copy(otherDirectories, directories, otherDirectories.Length);
					directories[otherDirectories.Length] = null;
				}
			}
			StringBuilder buffer = new StringBuilder(file, MaxPath);
			if (Shlwapi.PathFindOnPath(buffer, directories))
			{
				return buffer.ToString();
			}
			return null;
		}

		public static string GetArgs(string path)
		{
			return Shlwapi.PathGetArgs(path);
		}

		public static string FindSuffixArray(string path, string[] suffixes)
		{
			if (suffixes == null)
			{
				return null;
			}
			return Shlwapi.PathFindSuffixArray(path, suffixes, suffixes.Length);
		}

		public static bool IsLongFileNameFileSpec(string path)
		{
			return Shlwapi.PathIsLFNFileSpec(path);
		}

		public static PathCharType GetCharType(char c)
		{
			return Shlwapi.PathGetCharType(c);
		}

		public static int GetDriveNumber(string path)
		{
			return Shlwapi.PathGetDriveNumber(path);
		}

		public static bool IsDirectory(string path)
		{
			return Shlwapi.PathIsDirectory(path);
		}

		public static bool IsDirectoryEmpty(string path)
		{
			return Shlwapi.PathIsDirectoryEmpty(path);
		}

		public static bool IsFileSpec(string path)
		{
			return Shlwapi.PathIsFileSpec(path);
		}

		public static bool IsPrefix(string prefix, string path)
		{
			// SDK bug: this asks whether path is a file spec, not whether prefix begins it.
			return Shlwapi.PathIsFileSpec(path);
		}

		public static bool IsRelative(string path)
		{
			return Shlwapi.PathIsRelative(path);
		}

		public static bool IsRoot(string path)
		{
			return Shlwapi.PathIsRoot(path);
		}

		public static bool IsSameRoot(string path1, string path2)
		{
			return Shlwapi.PathIsSameRoot(path1, path2);
		}

		public static bool IsUNC(string path)
		{
			return Shlwapi.PathIsUNC(path);
		}

		public static bool IsNetworkPath(string path)
		{
			return Shlwapi.PathIsNetworkPath(path);
		}

		public static bool IsUNCServer(string path)
		{
			return Shlwapi.PathIsUNCServer(path);
		}

		public static bool IsUNCServerShare(string path)
		{
			return Shlwapi.PathIsUNCServerShare(path);
		}

		public static bool IsContentType(string path, string contentType)
		{
			return Shlwapi.PathIsContentType(path, contentType);
		}

		public static bool IsURL(string path)
		{
			return Shlwapi.PathIsURL(path);
		}

		public static string MakePretty(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			Shlwapi.PathMakePretty(buffer);
			return buffer.ToString();
		}

		public static bool MatchSpec(string file, string spec)
		{
			return Shlwapi.PathMatchSpec(file, spec);
		}

		public static int ParseIconLocation(string path, out string parsedPath)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			int result = Shlwapi.PathParseIconLocation(buffer);
			parsedPath = buffer.ToString();
			return result;
		}

		public static string QuoteSpaces(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			Shlwapi.PathQuoteSpaces(buffer);
			return buffer.ToString();
		}

		public static string RelativePathTo(string pathFrom, bool fromPathIsDirectory, string pathTo, bool toPathIsDirectory)
		{
			StringBuilder buffer = new StringBuilder(MaxPath);
			if (!Shlwapi.PathRelativePathTo(buffer, pathFrom, fromPathIsDirectory ? FileAttributes.Directory : FileAttributes.Normal, pathTo, toPathIsDirectory ? FileAttributes.Directory : FileAttributes.Normal))
			{
				return null;
			}
			return buffer.ToString();
		}

		public static string RemoveArgs(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			Shlwapi.PathRemoveArgs(buffer);
			return buffer.ToString();
		}

		public static string RemoveBackslash(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			Shlwapi.PathRemoveBackslash(buffer);
			return buffer.ToString();
		}

		public static string RemoveBlanks(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			Shlwapi.PathRemoveBlanks(buffer);
			return buffer.ToString();
		}

		public static string RemoveExtension(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			Shlwapi.PathRemoveExtension(buffer);
			return buffer.ToString();
		}

		public static string RemoveFileSpec(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			Shlwapi.PathRemoveFileSpec(buffer);
			return buffer.ToString();
		}

		public static string RenameExtension(string path, string newExtension)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			if (Shlwapi.PathRenameExtension(buffer, newExtension))
			{
				return buffer.ToString();
			}
			return null;
		}

		public static string SearchAndQualify(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			if (!Shlwapi.PathSearchAndQualify(path, buffer, MaxPath))
			{
				return null;
			}
			return buffer.ToString();
		}

		public static string SkipRoot(string path)
		{
			return Shlwapi.PathSkipRoot(path);
		}

		public static string StripPath(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			Shlwapi.PathStripPath(buffer);
			return buffer.ToString();
		}

		public static string StripToRoot(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			if (!Shlwapi.PathStripToRoot(buffer))
			{
				return null;
			}
			return buffer.ToString();
		}

		public static string UnquoteSpaces(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			Shlwapi.PathUnquoteSpaces(buffer);
			return buffer.ToString();
		}

		public static string MakeSystemFolder(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			if (!Shlwapi.PathMakeSystemFolder(buffer))
			{
				return null;
			}
			return buffer.ToString();
		}

		public static string UnmakeSystemFolder(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			if (!Shlwapi.PathUnmakeSystemFolder(buffer))
			{
				return null;
			}
			return buffer.ToString();
		}

		public static bool IsSystemFolder(string path, FileAttributes attributes)
		{
			return Shlwapi.PathIsSystemFolder(path, attributes);
		}

		public static string Undecorate(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			Shlwapi.PathUndecorate(buffer);
			return buffer.ToString();
		}

		public static string UnExpandEnvironmentStrings(string path)
		{
			StringBuilder buffer = new StringBuilder(path, MaxPath);
			if (!Shlwapi.PathUnExpandEnvStrings(path, buffer, MaxPath))
			{
				return null;
			}
			return buffer.ToString();
		}
	}

	public static class ShMisc
	{
		private static class Shlwapi
		{
			[DllImport("shlwapi.dll")]
			public static extern int HashData(byte[] data, uint dataSize, [MarshalAs(UnmanagedType.LPArray, SizeParamIndex = 3)] byte[] hash, uint hashSize);

			[DllImport("shlwapi.dll")]
			public static extern string StrFormatByteSize64(long value, StringBuilder result, uint size);

			[DllImport("shlwapi.dll")]
			public static extern int SHAutoComplete(IntPtr hwndEdit, AutoComplete flags);

			[DllImport("shlwapi.dll")]
			public static extern DialogResult SHMessageBoxCheck(IntPtr hwnd, string text, string title, uint type, DialogResult defaultValue, string registryValue);
		}

		[DllImport("user32.dll")]
		public static extern IntPtr GetWindow(IntPtr wnd, uint cmd);

		[DllImport("ole32.dll")]
		public static extern int CoInitialize(IntPtr unused);

		public static bool HashData(byte[] data, byte[] hash)
		{
			return Shlwapi.HashData(data, (uint)data.Length, hash, (uint)hash.Length) != 0;
		}

		public static string StringFormatByteSize(long value)
		{
			StringBuilder buffer = new StringBuilder(128);
			return Shlwapi.StrFormatByteSize64(value, buffer, (uint)buffer.Capacity);
		}

		public static bool SetAutoComplete(ComboBox control, AutoComplete flags)
		{
			Application.OleRequired();
			IntPtr window = GetWindow(control.Handle, 5);
			Shlwapi.SHAutoComplete(window, flags);
			return true;
		}

		public static DialogResult MessageBoxCheck(Control parent, string text, string title, MessageBoxButtons buttons, MessageBoxIcon icons, DialogResult defaultValue, string registryValue)
		{
			IntPtr hwnd = (parent == null) ? IntPtr.Zero : parent.Handle;
			return Shlwapi.SHMessageBoxCheck(hwnd, text, title, (uint)buttons | (uint)icons, defaultValue, registryValue);
		}
	}
}
