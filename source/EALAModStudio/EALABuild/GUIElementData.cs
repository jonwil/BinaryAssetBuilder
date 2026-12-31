using System;
using System.Windows.Forms;

namespace EALABuild
{
	// One option of a build: a check box, a text box or a label between them.
	public class GUIElementData
	{
		public static Type CheckBoxType = typeof(bool);
		public static Type InputBoxType = typeof(string);
		public static Type LabelType = typeof(Label);

		private Type _controlType;

		// The label of a text box is the text in it at first.
		public GUIElementData(string key, string controlLabel, Type controlTypeData, ScriptIndex scriptIndex)
		{
			DataKey = key;
			LabelString = controlLabel;
			ControlType = controlTypeData;
			ScriptIndex = scriptIndex;
			IsChecked = true;
		}

		public string DataKey { get; }

		public ScriptIndex ScriptIndex { get; }

		public string LabelString { get; set; }

		// Whether a check box is set at first
		public bool IsChecked { get; set; }

		public Type ControlType
		{
			get
			{
				return _controlType;
			}
			set
			{
				if (value != LabelType && value != CheckBoxType && value != InputBoxType)
				{
					throw new ArgumentException("Invalid type passed to ControlType");
				}
				_controlType = value;
			}
		}
	}
}
