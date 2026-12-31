using System;
using System.Buffers.Binary;
using System.Collections.Generic;
using System.IO;
using System.IO.Enumeration;
using System.Text;

namespace MakeBig
{
	// Takes the options of EA's MakeBig and writes the same files.
	static class Program
	{
		private static string _directory;

		private static string _bigFile;

		private static readonly List<string> _excluded = new List<string>();

		private static bool _help;

		private static bool _quiet;

		private static bool _verbose;

		private static bool _force;

		private static int Main(string[] args)
		{
			try
			{
				ParseArguments(args);
				if (_help)
				{
					PrintHelp();
					return 0;
				}
				return Run() ? 0 : 1;
			}
			catch (Exception e) when (e is IOException || e is UnauthorizedAccessException || e is ArgumentException || e is NotSupportedException)
			{
				Console.WriteLine("Critical: {0}", e.Message);
				return 1;
			}
		}

		private static void ParseArguments(string[] args)
		{
			foreach (string argument in args)
			{
				if (!argument.StartsWith('-'))
				{
					_directory = Path.TrimEndingDirectorySeparator(Path.GetFullPath(argument));
					continue;
				}
				int colon = argument.IndexOf(':');
				string option = (colon < 0 ? argument.Substring(1) : argument.Substring(1, colon - 1)).Trim();
				string value = colon < 0 ? "" : argument.Substring(colon + 1).Trim(' ', '"');
				switch (option.ToLowerInvariant())
				{
				case "h":
				case "-help":
					_help = true;
					break;
				case "q":
				case "-quiet":
					_quiet = true;
					break;
				case "v":
				case "-verbose":
					_verbose = true;
					break;
				case "f":
				case "-force":
					_force = true;
					break;
				case "x":
				case "-exclude":
					_excluded.Add(value);
					break;
				case "o":
				case "-outputfile":
					_bigFile = Path.GetFullPath(value);
					break;
				default:
					throw new ArgumentException(string.Format("Unknown option '{0}'. See help (-h) for more information.", argument));
				}
			}
		}

		private static bool Run()
		{
			if (_directory == null || _bigFile == null)
			{
				WriteLine("Please provide a directory and name for the big file.  See help (-h) for more information.");
				return false;
			}
			if (!Directory.Exists(_directory))
			{
				WriteLine("Critical: {0} No such directory", _directory);
				return false;
			}
			if (File.Exists(_bigFile) && !_force)
			{
				if (_quiet)
				{
					return false;
				}
				Console.Write("{0} File Exists, do you want to overwrite [y/n][n]:", _bigFile);
				if (!string.Equals(Console.ReadLine(), "y", StringComparison.OrdinalIgnoreCase))
				{
					Console.WriteLine("Unable to complete operation: {0} file already exists", _bigFile);
					return false;
				}
			}
			List<string> files = new List<string>();
			AddFiles(_directory, files);
			Directory.CreateDirectory(Path.GetDirectoryName(_bigFile));
			// The previous file stays until the new one is complete.
			string temporaryFile = _bigFile + ".tmp";
			try
			{
				Write(temporaryFile, files);
				File.Move(temporaryFile, _bigFile, true);
			}
			finally
			{
				File.Delete(temporaryFile);
			}
			WriteLine("{0} files added to {1}", files.Count, _bigFile);
			return true;
		}

		private static void AddFiles(string directory, List<string> files)
		{
			foreach (string child in Directory.GetDirectories(directory))
			{
				AddFiles(child, files);
			}
			foreach (string file in Directory.GetFiles(directory))
			{
				if (!IsExcluded(file) && !file.Equals(_bigFile, StringComparison.OrdinalIgnoreCase))
				{
					files.Add(file);
				}
			}
		}

		private static bool IsExcluded(string file)
		{
			foreach (string pattern in _excluded)
			{
				// Backslashes are part of the path here, not escapes.
				if (FileSystemName.MatchesSimpleExpression(pattern.Replace("\\", "\\\\"), file, true))
				{
					return true;
				}
			}
			return false;
		}

		// "BIG4", the length of the file, the number of files and the length of the header, then for each file its
		// offset, size and name. All numbers but the length of the file are big endian.
		private static void Write(string path, List<string> files)
		{
			byte[][] names = new byte[files.Count][];
			long headerLength = 16 + 8;
			for (int i = 0; i < names.Length; i++)
			{
				names[i] = Encoding.UTF8.GetBytes(Path.GetRelativePath(_directory, files[i]).ToLowerInvariant() + "\0");
				headerLength += 8 + names[i].Length;
			}
			using (FileStream big = new FileStream(path, FileMode.Create, FileAccess.Write))
			{
				big.Position = headerLength;
				uint[] offsets = new uint[files.Count];
				uint[] sizes = new uint[files.Count];
				for (int i = 0; i < offsets.Length; i++)
				{
					using (FileStream file = new FileStream(files[i], FileMode.Open, FileAccess.Read, FileShare.Read))
					{
						long start = big.Position;
						file.CopyTo(big);
						if (big.Position > uint.MaxValue)
						{
							throw new IOException("The files are larger than the 4 GB that a .big file can hold.");
						}
						offsets[i] = (uint)start;
						sizes[i] = (uint)(big.Position - start);
					}
					if (_verbose)
					{
						WriteLine("File: {0}", files[i]);
					}
				}
				uint length = (uint)big.Position;
				big.Position = 0;
				using (BufferedStream header = new BufferedStream(big, 65536))
				{
					header.Write(Encoding.ASCII.GetBytes("BIG4"));
					WriteNumber(header, BinaryPrimitives.ReverseEndianness(length));
					WriteNumber(header, (uint)files.Count);
					WriteNumber(header, (uint)headerLength);
					for (int i = 0; i < names.Length; i++)
					{
						WriteNumber(header, offsets[i]);
						WriteNumber(header, sizes[i]);
						header.Write(names[i]);
					}
					header.Write(Encoding.ASCII.GetBytes("L219"));
					WriteNumber(header, 0);
				}
			}
		}

		private static void WriteNumber(Stream stream, uint value)
		{
			Span<byte> bytes = stackalloc byte[4];
			BinaryPrimitives.WriteUInt32BigEndian(bytes, value);
			stream.Write(bytes);
		}

		private static void WriteLine(string format, params object[] arguments)
		{
			if (!_quiet)
			{
				Console.WriteLine(format, arguments);
			}
		}

		private static void PrintHelp()
		{
			Console.WriteLine("Create a big file from a directory");
			Console.WriteLine("usage: MakeBig.exe [-fhqvxo] [directory]");
			Console.WriteLine("-f --force\tforces yes to all questions");
			Console.WriteLine("-h --help\tprints this help screen");
			Console.WriteLine("-q --quiet\tsuppresses all output (overrides verbose)");
			Console.WriteLine("-v --verbose\tverbose mode");
			Console.WriteLine("-x --exclude\texclude via wildcard for example -x:*.txt");
			Console.WriteLine("-o --outputFile\tthe name of the big file you want to create for example: -o:c:\\cnc3mods\\samplemod.big");
			Console.WriteLine("directory\tPath to the directory to be archived into a big file");
		}
	}
}
