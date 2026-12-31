namespace EALABuild
{
	public enum LineType
	{
		Text,
		// What the studio itself says about the build
		Status,
		// The same, when the user should look at something
		Notice,
		Warning,
		Error,
		Critical
	}
}
