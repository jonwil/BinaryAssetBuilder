namespace EALABuild
{
	// Copies files into a folder: with RaiseErrors all of them, or none if one cannot be copied.
	public class CopyFileListArguments : CopyFileArguments
	{
		public CopyFileListArguments(string[] files, string targetFolder)
			: base(null, targetFolder)
		{
			FileList = files;
		}

		public string[] FileList { get; set; }

		// The path in the target folder for each file, if it is not just the name of the file
		public string[] TargetNames { get; set; }
	}
}
