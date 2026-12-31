using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Security.Cryptography;
using System.Text.Json;
using System.Threading.Tasks;
using System.Windows.Forms;
using EALABuild;

namespace EALAModStudio
{
	// The studio's window: mods and maps to build on the left, the log of the build on the right.
	class ModStudioUI : Form
	{
		// What was chosen the last time. It is forgotten when the script has changed.
		private class SavedOptions
		{
			public string ScriptHash { get; set; }

			public string Mod { get; set; }

			public string Map { get; set; }

			public Dictionary<string, string> ModOptions { get; set; }

			public Dictionary<string, string> MapOptions { get; set; }
		}

		private readonly string _scriptFile;

		private readonly LogView _log = new LogView();

		private readonly BuildPanel _modPanel = new BuildPanel("Mod Build", "Build Mod");

		private readonly BuildPanel _mapPanel = new BuildPanel("Map Build", "Build Map");

		private readonly Button _stopButton = new Button();

		private BuildRunner _runner;

		private bool _isBuilding;

		private Task _build;

		public ModStudioUI(string scriptFile)
		{
			_scriptFile = scriptFile;
			Text = GameInfo.IsConfigured ? GameInfo.Current.Title + " Mod Studio" : "Mod Studio";
			Icon = Icon.ExtractAssociatedIcon(Environment.ProcessPath);
			AutoScaleMode = AutoScaleMode.Font;
			ClientSize = new Size(1000, 700);
			StartPosition = FormStartPosition.CenterScreen;

			_stopButton.Text = "Stop Build";
			_stopButton.AutoSize = true;
			_stopButton.Dock = DockStyle.Top;
			_stopButton.Enabled = false;
			_stopButton.Click += (sender, e) => _runner.Cancel();
			_modPanel.BuildClicked += (sender, e) => Build(BuildType.ModBuild, _modPanel);
			_mapPanel.BuildClicked += (sender, e) => Build(BuildType.MapBuild, _mapPanel);
			_mapPanel.Visible = false;

			SplitContainer split = new SplitContainer();
			split.Dock = DockStyle.Fill;
			split.FixedPanel = FixedPanel.Panel1;
			split.TabStop = false;
			split.Panel1.AutoScroll = true;
			split.Panel1.Padding = new Padding(6);
			// What is docked last comes first.
			split.Panel1.Controls.Add(_stopButton);
			split.Panel1.Controls.Add(_mapPanel);
			split.Panel1.Controls.Add(_modPanel);
			_log.Dock = DockStyle.Fill;
			split.Panel2.Controls.Add(_log);
			Controls.Add(split);
			split.SplitterDistance = 230;
		}

		protected override void OnLoad(EventArgs e)
		{
			base.OnLoad(e);
			FitScreen();
			try
			{
				EALABuildScript script = ScriptLoader.Load(_scriptFile);
				_runner = new BuildRunner(script, _log);
				_log.Runner = _runner;
				SavedOptions saved = LoadOptions();
				_modPanel.SetOptions(script.GetModBuildGUIData(), saved.ModOptions);
				_modPanel.SetTargets(GetFolders(StaticPaths.ModFolderPath, "Maps"), saved.Mod);
				List<GUIElementData> mapData = script.GetMapBuildGUIData();
				if (mapData != null)
				{
					_mapPanel.Visible = true;
					_mapPanel.SetOptions(mapData, saved.MapOptions);
					_mapPanel.SetTargets(GetFolders(StaticPaths.getUserMapsPath(), null), saved.Map);
				}
			}
			catch (Exception exception)
			{
				_modPanel.Enabled = false;
				_mapPanel.Enabled = false;
				ActiveControl = _log;
				_log.Write(LineType.Critical, exception.Message);
			}
		}

		// The window is larger than some screens.
		private void FitScreen()
		{
			Rectangle area = Screen.FromControl(this).WorkingArea;
			Size size = new Size(Math.Min(Width, area.Width), Math.Min(Height, area.Height));
			Bounds = new Rectangle(area.X + (area.Width - size.Width) / 2, area.Y + (area.Height - size.Height) / 2, size.Width, size.Height);
		}

		protected override void OnActivated(EventArgs e)
		{
			base.OnActivated(e);
			// Mods and maps can have been added in the meantime.
			if (_runner != null && !_isBuilding)
			{
				_modPanel.SetTargets(GetFolders(StaticPaths.ModFolderPath, "Maps"), _modPanel.Target);
				_mapPanel.SetTargets(GetFolders(StaticPaths.getUserMapsPath(), null), _mapPanel.Target);
			}
		}

		protected override void OnFormClosing(FormClosingEventArgs e)
		{
			base.OnFormClosing(e);
			if (_isBuilding)
			{
				if (e.CloseReason == CloseReason.UserClosing && MessageBox.Show(this, "Stop the build that is running?", Text, MessageBoxButtons.YesNo, MessageBoxIcon.Question) == DialogResult.No)
				{
					e.Cancel = true;
					return;
				}
				_runner.Cancel();
				// The end of the program must not come while it replaces the files of an installed mod.
				Task.WaitAny(new Task[] { _build }, 10000);
			}
			if (_runner != null)
			{
				SaveOptions();
			}
		}

		private async void Build(BuildType type, BuildPanel panel)
		{
			if (_isBuilding)
			{
				return;
			}
			string target = panel.Target;
			if (target == null)
			{
				_log.ShowLog();
				_log.Write(LineType.Error, type == BuildType.ModBuild ?
					"There is no mod to build. Make a folder for it in" :
					"There is no map to build. The game keeps its maps in");
				_log.Write(LineType.Text, "   " + (type == BuildType.ModBuild ? Path.GetFullPath(StaticPaths.ModFolderPath) : StaticPaths.getUserMapsPath()));
				return;
			}
			Dictionary<string, object> options = panel.GetOptions();
			SetBuilding(true);
			_log.ShowLog();
			try
			{
				_build = Task.Run(() => _runner.Build(type, target, options));
				await _build;
			}
			catch (Exception e)
			{
				_log.Write(LineType.Critical, e.Message);
			}
			if (!IsDisposed)
			{
				SetBuilding(false);
			}
		}

		private void SetBuilding(bool isBuilding)
		{
			// Otherwise the next control would get the focus, and with it the mouse wheel: the list of maps, for example.
			if (isBuilding || _stopButton.Focused)
			{
				_log.FocusLog();
			}
			_isBuilding = isBuilding;
			_modPanel.Enabled = !isBuilding;
			_mapPanel.Enabled = !isBuilding;
			_stopButton.Enabled = isBuilding;
		}

		private static List<string> GetFolders(string directory, string except)
		{
			List<string> names = new List<string>();
			if (Directory.Exists(directory))
			{
				foreach (string folder in Directory.GetDirectories(directory))
				{
					string name = Path.GetFileName(folder);
					if (!string.Equals(name, except, StringComparison.OrdinalIgnoreCase))
					{
						names.Add(name);
					}
				}
			}
			names.Sort(StringComparer.CurrentCultureIgnoreCase);
			return names;
		}

		private string OptionsFile
		{
			get
			{
				return _scriptFile + ".guidata";
			}
		}

		private string GetScriptHash()
		{
			return Convert.ToHexString(SHA256.HashData(File.ReadAllBytes(_scriptFile)));
		}

		private SavedOptions LoadOptions()
		{
			try
			{
				if (File.Exists(OptionsFile))
				{
					SavedOptions saved = JsonSerializer.Deserialize<SavedOptions>(File.ReadAllText(OptionsFile));
					if (saved != null && saved.ScriptHash == GetScriptHash())
					{
						return saved;
					}
				}
			}
			catch (Exception e) when (e is IOException || e is UnauthorizedAccessException || e is JsonException)
			{
				// Options of EA's own studio, or a damaged file. Either way the options start afresh.
			}
			return new SavedOptions();
		}

		private void SaveOptions()
		{
			SavedOptions saved = new SavedOptions();
			saved.Mod = _modPanel.Target;
			saved.Map = _mapPanel.Target;
			saved.ModOptions = _modPanel.GetOptionTexts();
			saved.MapOptions = _mapPanel.GetOptionTexts();
			try
			{
				saved.ScriptHash = GetScriptHash();
				File.WriteAllText(OptionsFile, JsonSerializer.Serialize(saved, new JsonSerializerOptions { WriteIndented = true }));
			}
			catch (Exception e) when (e is IOException || e is UnauthorizedAccessException)
			{
				MessageBox.Show(this, e.Message, Text);
			}
		}
	}
}
