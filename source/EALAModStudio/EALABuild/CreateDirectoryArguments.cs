namespace EALABuild
{
	public class CreateDirectoryArguments
	{
		public CreateDirectoryArguments(string targetDirectory)
		{
			Path = targetDirectory;
		}

		public string Path { get; }
	}
}
