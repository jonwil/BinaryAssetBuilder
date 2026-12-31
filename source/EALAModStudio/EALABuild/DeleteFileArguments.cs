namespace EALABuild
{
	// Deletes a file, the files of a folder that match a filter, or a folder if it is recursive without a filter.
	public class DeleteFileArguments
	{
		public DeleteFileArguments(string path)
		{
			Path = path;
			Filter = "";
		}

		public string Path { get; }

		// Whether the build stops when a file cannot be deleted
		public bool RaiseErrors { get; set; }

		public bool Recursive { get; set; }

		public string Filter { get; set; }
	}
}
