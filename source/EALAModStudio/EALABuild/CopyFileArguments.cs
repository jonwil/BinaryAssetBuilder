namespace EALABuild
{
	// Copies one file, or the files of a folder if there is a filter or it is recursive.
	public class CopyFileArguments
	{
		public CopyFileArguments(string targetFiles, string destinationPath)
		{
			TargetFiles = targetFiles;
			DestinationPath = destinationPath;
			Filter = "";
			Overwrite = true;
		}

		// The file or folder to copy
		public string TargetFiles { get; set; }

		public string DestinationPath { get; set; }

		// Whether the build stops when a file cannot be copied
		public bool RaiseErrors { get; set; }

		public bool Recursive { get; set; }

		public bool Overwrite { get; set; }

		public string Filter { get; set; }
	}
}
