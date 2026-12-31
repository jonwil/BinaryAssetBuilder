using System;
using EALABuild;

namespace EALAModStudio
{
	// The log of a build that was started from the command line.
	class ConsoleLog : IBuildLog
	{
		private readonly object _lock = new object();

		public void Write(LineType type, string text)
		{
			lock (_lock)
			{
				switch (type)
				{
				case LineType.Critical:
					Console.ForegroundColor = ConsoleColor.Red;
					break;
				case LineType.Error:
				case LineType.Notice:
					Console.ForegroundColor = ConsoleColor.Magenta;
					break;
				case LineType.Warning:
					Console.ForegroundColor = ConsoleColor.Yellow;
					break;
				case LineType.Status:
					Console.ForegroundColor = ConsoleColor.Green;
					break;
				}
				Console.WriteLine(text);
				Console.ResetColor();
			}
		}

		public void Clear()
		{
		}
	}
}
