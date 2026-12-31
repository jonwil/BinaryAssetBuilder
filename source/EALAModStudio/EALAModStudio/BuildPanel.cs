using System;
using System.Collections.Generic;
using System.Windows.Forms;
using EALABuild;

namespace EALAModStudio
{
	// The list of mods or maps with the options of the script and the button to build one.
	class BuildPanel : GroupBox
	{
		private readonly ComboBox _targets = new ComboBox();

		// Shows a name that is longer than the list
		private readonly ToolTip _targetName = new ToolTip();

		private readonly TableLayoutPanel _options = new TableLayoutPanel();

		private readonly Dictionary<string, Control> _controls = new Dictionary<string, Control>();

		public BuildPanel(string title, string buttonText)
		{
			Text = title;
			AutoSize = true;
			AutoSizeMode = AutoSizeMode.GrowAndShrink;
			Dock = DockStyle.Top;
			Padding = new Padding(8);

			_targets.DropDownStyle = ComboBoxStyle.DropDownList;
			_targets.Dock = DockStyle.Fill;
			_targets.DropDown += (sender, e) => _targets.DropDownWidth = Math.Max(_targets.Width, GetNameWidth());
			_targets.SelectedIndexChanged += (sender, e) => _targetName.SetToolTip(_targets, Target);
			_options.AutoSize = true;
			_options.AutoSizeMode = AutoSizeMode.GrowAndShrink;
			_options.ColumnCount = 1;
			_options.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
			_options.Dock = DockStyle.Fill;
			Button button = new Button();
			button.Text = buttonText;
			button.AutoSize = true;
			button.Dock = DockStyle.Top;
			button.Click += (sender, e) => BuildClicked(this, e);

			TableLayoutPanel layout = new TableLayoutPanel();
			layout.AutoSize = true;
			layout.AutoSizeMode = AutoSizeMode.GrowAndShrink;
			layout.ColumnCount = 1;
			layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100));
			layout.Dock = DockStyle.Top;
			layout.Controls.Add(_targets);
			layout.Controls.Add(_options);
			layout.Controls.Add(button);
			Controls.Add(layout);
		}

		public event EventHandler BuildClicked;

		// The mod or map that is chosen, or null
		public string Target
		{
			get
			{
				return (string)_targets.SelectedItem;
			}
		}

		protected override void Dispose(bool disposing)
		{
			if (disposing)
			{
				_targetName.Dispose();
			}
			base.Dispose(disposing);
		}

		public void SetTargets(List<string> names, string selected)
		{
			if (names.Count == _targets.Items.Count && names.TrueForAll(name => _targets.Items.Contains(name)))
			{
				return;
			}
			_targets.Items.Clear();
			_targets.Items.AddRange(names.ToArray());
			_targets.SelectedItem = selected;
			if (_targets.SelectedIndex < 0 && names.Count > 0)
			{
				_targets.SelectedIndex = 0;
			}
		}

		private int GetNameWidth()
		{
			int width = 0;
			foreach (string name in _targets.Items)
			{
				width = Math.Max(width, TextRenderer.MeasureText(name, _targets.Font).Width);
			}
			return Math.Min(width + SystemInformation.VerticalScrollBarWidth, Screen.FromControl(this).WorkingArea.Width / 2);
		}

		public void SetOptions(List<GUIElementData> data, Dictionary<string, string> values)
		{
			foreach (GUIElementData element in data)
			{
				Control control;
				string value = null;
				if (values != null)
				{
					values.TryGetValue(element.DataKey, out value);
				}
				if (element.ControlType == GUIElementData.CheckBoxType)
				{
					CheckBox box = new CheckBox();
					box.Text = element.LabelString;
					box.Checked = bool.TryParse(value, out bool isChecked) ? isChecked : element.IsChecked;
					box.AutoSize = true;
					control = box;
				}
				else if (element.ControlType == GUIElementData.InputBoxType)
				{
					TextBox box = new TextBox();
					box.Text = value ?? element.LabelString;
					box.Dock = DockStyle.Fill;
					control = box;
				}
				else
				{
					Label label = new Label();
					label.Text = element.LabelString;
					label.AutoSize = true;
					_options.Controls.Add(label);
					continue;
				}
				_controls.Add(element.DataKey, control);
				_options.Controls.Add(control);
			}
		}

		public Dictionary<string, object> GetOptions()
		{
			Dictionary<string, object> options = new Dictionary<string, object>();
			foreach (KeyValuePair<string, Control> option in _controls)
			{
				options.Add(option.Key, option.Value is CheckBox box ? box.Checked : option.Value.Text);
			}
			return options;
		}

		public Dictionary<string, string> GetOptionTexts()
		{
			Dictionary<string, string> texts = new Dictionary<string, string>();
			foreach (KeyValuePair<string, object> option in GetOptions())
			{
				texts.Add(option.Key, option.Value.ToString());
			}
			return texts;
		}
	}
}
