using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Windows.Forms;
using BinaryAssetBuilder;
using EALABuild;

namespace EALAModStudio
{
	// The tabs with the log of the build, the errors in it and the SDK's documentation.
	class LogView : TabControl, IBuildLog
	{
		private struct Line
		{
			public LineType Type;

			public string Text;
		}

		private readonly LogTextBox _text = new LogTextBox(false);

		private readonly TreeView _errors = new TreeView();

		private readonly TabPage _errorPage;

		private readonly Dictionary<LineType, TreeNode> _nodes = new Dictionary<LineType, TreeNode>();

		// The message that was shown last, if its details can follow
		private TreeNode _lastMessage;

		private readonly Timer _timer = new Timer();

		// The lines that are not shown yet. The build writes them on threads of its own.
		private readonly List<Line> _pending = new List<Line>();

		private bool _isCleared;

		public LogView()
		{
			_text.Dock = DockStyle.Fill;
			_text.HideSelection = false;
			_text.WordWrap = false;
			_text.Font = new Font(FontFamily.GenericMonospace, 9);
			Button save = new Button();
			save.Text = "Save Build Log";
			save.AutoSize = true;
			save.Click += Save;
			Button clear = new Button();
			clear.Text = "Clear Build Log";
			clear.AutoSize = true;
			clear.Click += (sender, e) => Clear();
			FlowLayoutPanel buttons = new FlowLayoutPanel();
			buttons.AutoSize = true;
			buttons.Dock = DockStyle.Bottom;
			buttons.Controls.Add(save);
			buttons.Controls.Add(clear);
			AddPage("Build Log", _text, buttons);

			_errors.Dock = DockStyle.Fill;
			_errors.ImageList = new ImageList();
			_errors.ImageList.ColorDepth = ColorDepth.Depth32Bit;
			AddErrorNode(LineType.Critical, "Critical Errors", SystemIcons.Error);
			AddErrorNode(LineType.Error, "Errors", SystemIcons.Exclamation);
			AddErrorNode(LineType.Warning, "Warnings", SystemIcons.Information);
			_errors.NodeMouseDoubleClick += (sender, e) => ShowLine(e.Node);
			_errors.ImageList.Images.Add(new Bitmap(1, 1));
			_errorPage = AddPage("Error Log", _errors, null);

			string documentation = Path.Combine(StaticPaths.CurrentDirectory, "Documentation", "Index.htm");
			if (File.Exists(documentation))
			{
				WebBrowser browser = new WebBrowser();
				browser.Dock = DockStyle.Fill;
				browser.AllowWebBrowserDrop = false;
				browser.ScriptErrorsSuppressed = true;
				AddPage("Documentation", browser, null);
				browser.Navigate(new Uri(documentation));
			}

			_timer.Interval = 100;
			_timer.Tick += (sender, e) => ShowPending();
			_timer.Start();
		}

		// Knows the colours the script has chosen
		public BuildRunner Runner;

		public void Write(LineType type, string text)
		{
			lock (_pending)
			{
				_pending.Add(new Line { Type = type, Text = text.ReplaceLineEndings("\n") });
			}
		}

		public void Clear()
		{
			lock (_pending)
			{
				_pending.Clear();
				_isCleared = true;
			}
		}

		public void ShowLog()
		{
			SelectedIndex = 0;
			_text.ScrollToEnd();
		}

		public void FocusLog()
		{
			_text.Focus();
		}

		protected override void Dispose(bool disposing)
		{
			if (disposing)
			{
				_timer.Dispose();
			}
			base.Dispose(disposing);
		}

		private TabPage AddPage(string title, Control content, Control footer)
		{
			TabPage page = new TabPage(title);
			page.Controls.Add(content);
			if (footer != null)
			{
				page.Controls.Add(footer);
			}
			TabPages.Add(page);
			return page;
		}

		private void AddErrorNode(LineType type, string title, Icon icon)
		{
			_errors.ImageList.Images.Add(icon);
			int image = _errors.ImageList.Images.Count - 1;
			TreeNode node = new TreeNode(title, image, image);
			node.Name = title;
			_errors.Nodes.Add(node);
			_nodes.Add(type, node);
		}

		private void ShowPending()
		{
			List<Line> lines;
			bool isCleared;
			lock (_pending)
			{
				int count = Math.Min(_pending.Count, LogTextBox.MaximumLines);
				lines = _pending.GetRange(0, count);
				_pending.RemoveRange(0, count);
				isCleared = _isCleared;
				_isCleared = false;
			}
			if (isCleared)
			{
				_text.ClearLines();
				_lastMessage = null;
				foreach (TreeNode node in _nodes.Values)
				{
					node.Nodes.Clear();
				}
				ShowCounts();
			}
			if (lines.Count == 0)
			{
				return;
			}
			_errors.BeginUpdate();
			List<LogLine> text = new List<LogLine>();
			int position = _text.TextLength;
			foreach (Line line in lines)
			{
				AddMessage(line, position);
				text.Add(new LogLine(line.Text, GetColor(line.Type), false));
				position += line.Text.Length + 1;
			}
			ShowCounts();
			_errors.EndUpdate();
			_text.AppendLines(text);
		}

		private void AddMessage(Line line, int position)
		{
			if (_nodes.TryGetValue(line.Type, out TreeNode node))
			{
				// The time in front of the message is left out here.
				string[] parts = line.Text.Substring(line.Text.IndexOf(']') + 1).Trim().Split('\n');
				_lastMessage = new TreeNode(parts[0], node.ImageIndex, node.ImageIndex);
				_lastMessage.Tag = position;
				for (int i = 1; i < parts.Length; i++)
				{
					AddDetail(parts[i], position);
				}
				node.Nodes.Add(_lastMessage);
				if (line.Type == LineType.Critical)
				{
					node.Expand();
				}
			}
			else if (_lastMessage != null && line.Type == LineType.Text && line.Text.StartsWith("   "))
			{
				AddDetail(line.Text, position);
			}
			else
			{
				_lastMessage = null;
			}
		}

		private void AddDetail(string text, int position)
		{
			int noImage = _errors.ImageList.Images.Count - 1;
			TreeNode detail = new TreeNode(text.Trim(), noImage, noImage);
			detail.Tag = position;
			_lastMessage.Nodes.Add(detail);
			_lastMessage.Expand();
		}

		private void ShowCounts()
		{
			foreach (TreeNode node in _nodes.Values)
			{
				node.Text = node.Nodes.Count == 0 ? node.Name : string.Format("{0} ({1})", node.Name, node.Nodes.Count);
			}
			int count = _nodes[LineType.Critical].Nodes.Count + _nodes[LineType.Error].Nodes.Count;
			_errorPage.Text = count == 0 ? "Error Log" : string.Format("Error Log ({0})", count);
		}

		private Color GetColor(LineType type)
		{
			switch (type)
			{
			case LineType.Status:
				return Color.Green;
			case LineType.Critical:
				return Runner == null ? Color.Red : Runner.CriticalColor;
			case LineType.Error:
			case LineType.Notice:
				return Runner == null ? Color.Red : Runner.ErrorColor;
			case LineType.Warning:
				return Runner == null ? Color.Red : Runner.WarningColor;
			default:
				return _text.ForeColor;
			}
		}

		private void ShowLine(TreeNode node)
		{
			if (node.Tag == null)
			{
				return;
			}
			SelectedIndex = 0;
			int start = (int)node.Tag;
			int end = _text.GetFirstCharIndexFromLine(_text.GetLineFromCharIndex(start) + 1);
			_text.Select(start, Math.Max(end - start - 1, 0));
			_text.ScrollToCaret();
			_text.Focus();
		}

		private void Save(object sender, EventArgs e)
		{
			using (SaveFileDialog dialog = new SaveFileDialog())
			{
				dialog.FileName = "buildlog.txt";
				dialog.Filter = "Text file|*.txt";
				// Builds are run from the SDK's folder.
				dialog.RestoreDirectory = true;
				if (dialog.ShowDialog(this) != DialogResult.OK)
				{
					return;
				}
				try
				{
					File.WriteAllLines(dialog.FileName, _text.Lines);
				}
				catch (Exception exception) when (exception is IOException || exception is UnauthorizedAccessException)
				{
					MessageBox.Show(this, exception.Message);
				}
			}
		}
	}
}
