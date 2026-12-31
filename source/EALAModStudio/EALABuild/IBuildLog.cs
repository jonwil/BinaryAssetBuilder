namespace EALABuild
{
	// Where the lines of a build go. They come from other threads than the one that started it.
	public interface IBuildLog
	{
		void Write(LineType type, string text);

		void Clear();
	}
}
