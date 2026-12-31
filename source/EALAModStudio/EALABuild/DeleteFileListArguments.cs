namespace EALABuild
{
	// Deletes the files of a list.
	public class DeleteFileListArguments : DeleteFileArguments
	{
		public DeleteFileListArguments(string[] files)
			: base(null)
		{
			FileList = files;
		}

		public string[] FileList { get; set; }

		// A folder to delete too, with the folders in it, if no file is left there
		public string EmptyFolder { get; set; }
	}
}
