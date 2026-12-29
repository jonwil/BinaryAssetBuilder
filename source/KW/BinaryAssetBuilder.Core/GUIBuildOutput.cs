using System;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using Microsoft.Win32;

namespace BinaryAssetBuilder.Core
{
	public partial class GUIBuildOutput : Form
	{
		public class LaunchLinkItem : MenuItem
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
				Process process = new Process();
				process.StartInfo.FileName = _Command;
				if (_Argument != null)
				{
					process.StartInfo.Arguments = _Argument;
				}
				process.StartInfo.CreateNoWindow = false;
				process.Start();
			}
		}

		private delegate void InvokeWriteStrDelegate(string s);

		private delegate void InvokeSetColorDelegate(Color color);

		private delegate void InvokeSetBoldDelegate(bool bold);

		private delegate void InvokeWriteDelegate(string source, TraceEventType eventType, string message);

		private delegate void EmptyInvokeDelegate();

		private string _CurClickedFilePath;

		public GUIBuildOutput()
		{
			InitializeComponent();
			buildOutputText.LinkClicked += buildOutputText_LinkClicked;
			buildOutputText.BackColor = Color.White;
			HideConsoleWindow();
		}

		private void buildOutputText_LinkClicked(object sender, LinkClickedEventArgs e)
		{
			string filePath = e.LinkText;
			_CurClickedFilePath = filePath;
			openWith.MenuItems.Clear();
			openWith.MenuItems.Add(new LaunchLinkItem("Default Application", filePath, null));
			openWith.MenuItems.Add(new MenuItem("-"));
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
					openWith.MenuItems.Add(new LaunchLinkItem(application, application, filePath));
				}
			}
			Point pos = buildOutputText.PointToClient(Cursor.Position);
			linkContextMenu.Show(buildOutputText, pos);
		}

		[DllImport("user32.dll")]
		public static extern IntPtr FindWindow(string lpClassName, string lpWindowName);

		[DllImport("user32.dll")]
		private static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);

		private void HideConsoleWindow()
		{
			IntPtr console = FindWindow(null, Console.Title);
			if (console != IntPtr.Zero)
			{
				ShowWindow(console, 0);
			}
		}

		private void InvokeWrite(string s)
		{
			buildOutputText.BeginUpdate();
			int selectionStart = buildOutputText.SelectionStart;
			int selectionLength = buildOutputText.SelectionLength;
			bool atEnd = selectionStart == buildOutputText.TextLength;
			buildOutputText.AppendText(s);
			if (!atEnd)
			{
				buildOutputText.SelectionStart = selectionStart;
				buildOutputText.SelectionLength = selectionLength;
			}
			buildOutputText.EndUpdate();
			buildOutputText.Invalidate();
			if (atEnd)
			{
				buildOutputText.ScrollToCaret();
			}
		}

		public void Write(string s)
		{
			Invoke(new InvokeWriteStrDelegate(InvokeWrite), s);
		}

		private void InvokeSetColor(Color color)
		{
			buildOutputText.SelectionColor = color;
		}

		public void SetFontColor(Color color)
		{
			Invoke(new InvokeSetColorDelegate(InvokeSetColor), color);
		}

		private void InvokeSetBold(bool bold)
		{
			if (buildOutputText.Font.Bold != bold)
			{
				buildOutputText.SelectionFont = new Font(buildOutputText.Font, bold ? FontStyle.Bold : FontStyle.Regular);
			}
		}

		public void SetBold(bool bold)
		{
			Invoke(new InvokeSetBoldDelegate(InvokeSetBold), bold);
		}

		private void InvokeWrite(string source, TraceEventType eventType, string message)
		{
			bool bold = false;
			switch (eventType)
			{
			case TraceEventType.Information:
				SetFontColor(Color.Black);
				break;
			case TraceEventType.Warning:
				SetFontColor(Color.Green);
				break;
			case TraceEventType.Error:
				SetFontColor(Color.Orange);
				break;
			case TraceEventType.Critical:
				SetFontColor(Color.Red);
				bold = true;
				break;
			}
			SetBold(bold);
			if (eventType == TraceEventType.Information || eventType == TraceEventType.Verbose)
			{
				InvokeWrite(string.Format("{0}\n", message));
			}
			else
			{
				InvokeWrite(string.Format("{0}: {1}\n", eventType, message));
			}
			Update();
		}

		public void Write(string source, TraceEventType eventType, string message)
		{
			if (Created)
			{
				Invoke(new InvokeWriteDelegate(InvokeWrite), source, eventType, message);
			}
		}

		public void SaveAndOpenText()
		{
			if (Created)
			{
				Invoke(new EmptyInvokeDelegate(InvokeSaveAndOpenText));
			}
		}

		public void DiffThreadClose()
		{
			if (Created)
			{
				Invoke(new EmptyInvokeDelegate(Close));
			}
		}

		private void InvokeSaveAndOpenText()
		{
			string fileName = Path.Combine(Path.GetTempPath(), "BinaryAssetBuilder." + Guid.NewGuid().ToString("N") + ".rtf");
			buildOutputText.SaveFile(fileName);
			Process process = new Process();
			process.StartInfo.FileName = fileName;
			process.StartInfo.CreateNoWindow = false;
			process.Start();
		}

		protected override void OnClosing(CancelEventArgs e)
		{
			if (saveOutputToFile.Checked)
			{
				InvokeSaveAndOpenText();
			}
			base.OnClosing(e);
		}

		private void openContainingFolder_Click(object sender, EventArgs e)
		{
			Process process = new Process();
			process.StartInfo.FileName = "explorer.exe";
			process.StartInfo.Arguments = string.Format("/select,{0}", _CurClickedFilePath);
			process.StartInfo.CreateNoWindow = false;
			process.Start();
		}
	}
}
