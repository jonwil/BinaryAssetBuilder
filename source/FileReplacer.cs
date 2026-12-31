using System;
using System.Collections.Generic;
using System.IO;

namespace BinaryAssetBuilder
{
	// Puts new files in the place of others: all of them, or none if one cannot be replaced.
	sealed class FileReplacer : IDisposable
	{
		private readonly List<string> _files = new List<string>();

		// Returns the name to write the new file under until all are there.
		public string Add(string file)
		{
			if (!_files.Exists(other => other.Equals(file, StringComparison.OrdinalIgnoreCase)))
			{
				_files.Add(file);
			}
			return GetNewFile(file);
		}

		public void Replace()
		{
			foreach (string file in _files)
			{
				if (File.Exists(file))
				{
					if ((File.GetAttributes(file) & FileAttributes.ReadOnly) != 0)
					{
						throw new UnauthorizedAccessException(string.Format("{0} is read-only.", file));
					}
					File.Delete(GetOldFile(file));
				}
				else if (File.Exists(GetOldFile(file)))
				{
					// The last time was interrupted here.
					File.Move(GetOldFile(file), file);
				}
			}
			int count = 0;
			try
			{
				for (; count < _files.Count; count++)
				{
					if (File.Exists(_files[count]))
					{
						File.Move(_files[count], GetOldFile(_files[count]));
					}
					File.Move(GetNewFile(_files[count]), _files[count]);
				}
			}
			catch
			{
				for (int i = count; i >= 0; i--)
				{
					if (i < count)
					{
						File.Delete(_files[i]);
					}
					if (File.Exists(GetOldFile(_files[i])))
					{
						File.Move(GetOldFile(_files[i]), _files[i]);
					}
				}
				throw;
			}
			foreach (string file in _files)
			{
				File.Delete(GetOldFile(file));
			}
		}

		public void Dispose()
		{
			foreach (string file in _files)
			{
				try
				{
					File.Delete(GetNewFile(file));
				}
				catch (Exception e) when (e is IOException || e is UnauthorizedAccessException)
				{
					// It is overwritten the next time.
				}
			}
		}

		private static string GetNewFile(string file)
		{
			return file + ".new.tmp";
		}

		private static string GetOldFile(string file)
		{
			return file + ".old.tmp";
		}
	}
}
