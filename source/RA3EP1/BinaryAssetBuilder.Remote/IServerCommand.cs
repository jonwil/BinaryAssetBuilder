namespace BinaryAssetBuilder.Remote
{
	public enum ServerState
	{
		NotStarted,
		Loading,
		Ready
	}

	public interface IServerCommand
	{
		ServerState State { get; }

		void StartBuild(string[] args);

		void EndBuild();

		void RedirectConsoleOutput();
	}
}
