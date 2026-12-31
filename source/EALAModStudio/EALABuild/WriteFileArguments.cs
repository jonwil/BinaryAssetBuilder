using System.Text;

namespace EALABuild
{
	public class WriteFileArguments
	{
		public WriteFileArguments(string targetFile)
		{
			Path = targetFile;
		}

		public string Path { get; }

		public string Content { get; set; }

		public Encoding Encoding { get; set; } = new UTF8Encoding(false);
	}
}
