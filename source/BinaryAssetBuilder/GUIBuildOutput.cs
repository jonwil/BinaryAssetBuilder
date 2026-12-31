using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Windows.Forms;
using Microsoft.Win32;

namespace BinaryAssetBuilder
{
	public partial class GUIBuildOutput : Form
	{
		private class LaunchLinkItem : ToolStripMenuItem
		{
			private readonly string _Command;

			private readonly string _Argument;

			public LaunchLinkItem(string menuName, string command, string argument)
				: base(menuName)
			{
				_Command = command;
				_Argument = argument;
			}

			protected override void OnClick(EventArgs e)
			{
				base.OnClick(e);
				Launch(_Command, _Argument);
			}
		}

		// Lines wait here until the window shows them all at once. Showing each by itself would hold up the build.
		private readonly List<LogLine> _Lines = new List<LogLine>();

		private readonly Timer _Timer = new Timer();

		private string _CurClickedFilePath;

		// This can only be done before the first window, also when the process builds more than once.
		static GUIBuildOutput()
		{
			Application.EnableVisualStyles();
			Application.SetCompatibleTextRenderingDefault(false);
		}

		public GUIBuildOutput()
		{
			InitializeComponent();
			buildOutputText.LinkClicked += buildOutputText_LinkClicked;
			_Timer.Interval = 100;
			_Timer.Tick += delegate { ShowLines(); };
			_Timer.Start();
		}

		private void buildOutputText_LinkClicked(object sender, LinkClickedEventArgs e)
		{
			string filePath = GetPath(e.LinkText);
			_CurClickedFilePath = filePath;
			openWith.DropDownItems.Clear();
			openWith.DropDownItems.Add(new LaunchLinkItem("Default Application", filePath, null));
			openWith.DropDownItems.Add(new ToolStripSeparator());
			string extension = Path.GetExtension(filePath);
			RegistryKey extensionKey = Registry.ClassesRoot.OpenSubKey(extension);
			RegistryKey openWithKey = null;
			if (extensionKey != null)
			{
				openWithKey = extensionKey.OpenSubKey("OpenWithList");
			}
			if (openWithKey != null)
			{
				string[] applications = openWithKey.GetSubKeyNames();
				foreach (string application in applications)
				{
					openWith.DropDownItems.Add(new LaunchLinkItem(application, application, filePath));
				}
			}
			Point pos = buildOutputText.PointToClient(Cursor.Position);
			linkContextMenu.Show(buildOutputText, pos);
		}

		// Links have the path as it is, or as an address if they come from the XML reader.
		private static string GetPath(string link)
		{
			return link.Contains('\\') ? link.Substring("file://".Length) : new Uri(link).LocalPath;
		}

		// Opens a document with the program it belongs to, or runs a program.
		private static void Launch(string command, string argument)
		{
			ProcessStartInfo start = new ProcessStartInfo(command);
			start.UseShellExecute = true;
			if (argument != null)
			{
				start.Arguments = "\"" + argument + "\"";
			}
			try
			{
				Process.Start(start);
			}
			catch (Win32Exception e)
			{
				MessageBox.Show(string.Format("{0}: {1}", command, e.Message));
			}
		}

		private static Color GetColor(TraceEventType eventType)
		{
			switch (eventType)
			{
			case TraceEventType.Warning:
				return Color.Green;
			case TraceEventType.Error:
				return Color.Orange;
			case TraceEventType.Critical:
				return Color.Red;
			default:
				return Color.Black;
			}
		}

		private void ShowLines()
		{
			List<LogLine> lines;
			lock (_Lines)
			{
				int count = Math.Min(_Lines.Count, LogTextBox.MaximumLines);
				lines = _Lines.GetRange(0, count);
				_Lines.RemoveRange(0, count);
			}
			if (lines.Count > 0)
			{
				buildOutputText.AppendLines(lines);
			}
		}

		// These three are for the thread of the build.
		public void Write(string source, TraceEventType eventType, string message)
		{
			bool isInformation = eventType == TraceEventType.Information || eventType == TraceEventType.Verbose;
			string text = (isInformation ? message : string.Format("{0}: {1}", eventType, message)).ReplaceLineEndings("\n");
			LogLine line = new LogLine(text, GetColor(eventType), eventType == TraceEventType.Critical);
			lock (_Lines)
			{
				_Lines.Add(line);
			}
		}

		public void SaveAndOpenText()
		{
			TryInvoke(InvokeSaveAndOpenText);
		}

		public void DiffThreadClose()
		{
			TryInvoke(Close);
		}

		// The user can close the window at any time.
		private void TryInvoke(Action action)
		{
			try
			{
				if (Created)
				{
					Invoke(action);
				}
			}
			catch (InvalidOperationException)
			{
			}
		}

		private void InvokeSaveAndOpenText()
		{
			while (_Lines.Count > 0)
			{
				ShowLines();
			}
			string fileName = Path.Combine(Path.GetTempPath(), "BinaryAssetBuilder." + Guid.NewGuid().ToString("N") + ".txt");
			// Windows 11 has no program for formatted text any more.
			File.WriteAllLines(fileName, buildOutputText.Lines);
			Launch(fileName, null);
		}

		protected override void OnFormClosing(FormClosingEventArgs e)
		{
			if (saveOutputToFile.Checked)
			{
				InvokeSaveAndOpenText();
			}
			base.OnFormClosing(e);
		}

		private void openContainingFolder_Click(object sender, EventArgs e)
		{
			Process.Start("explorer.exe", string.Format("/select,\"{0}\"", _CurClickedFilePath));
		}
	}
}
