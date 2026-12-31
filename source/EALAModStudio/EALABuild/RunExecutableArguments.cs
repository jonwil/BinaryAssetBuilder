namespace EALABuild
{
	public class RunExecutableArguments
	{
		public RunExecutableArguments(string executable)
		{
			FileName = executable;
			Arguments = "";
			RedirectOutput = true;
		}

		public string FileName { get; set; }

		public string Arguments { get; set; }

		// Whether the program's lines go to the build log
		public bool RedirectOutput { get; set; }

		public bool CreateWindow { get; set; }
	}
}
