using System;
using System.Collections.Generic;
using EALABuild;

namespace EALAModStudio
{
	// The values of a build's options as the script gets them: a bool for a check box, a string for a text box.
	static class BuildOptions
	{
		// Takes what was set by name and the script's own values for the rest.
		public static Dictionary<string, object> Create(List<GUIElementData> data, Dictionary<string, string> values)
		{
			Dictionary<string, object> options = new Dictionary<string, object>();
			foreach (GUIElementData element in data)
			{
				if (element.ControlType == GUIElementData.LabelType)
				{
					continue;
				}
				bool isSet = values.TryGetValue(element.DataKey, out string value);
				if (element.ControlType == GUIElementData.InputBoxType)
				{
					options.Add(element.DataKey, isSet ? value : element.LabelString);
				}
				else if (!isSet)
				{
					options.Add(element.DataKey, element.IsChecked);
				}
				else if (bool.TryParse(value, out bool isChecked))
				{
					options.Add(element.DataKey, isChecked);
				}
				else
				{
					throw new ArgumentException(string.Format("Option '{0}' is either true or false.", element.DataKey));
				}
			}
			foreach (string key in values.Keys)
			{
				if (!data.Exists(element => element.ControlType != GUIElementData.LabelType && string.Equals(element.DataKey, key, StringComparison.OrdinalIgnoreCase)))
				{
					throw new ArgumentException(string.Format("The build script has no step or option '{0}'.", key));
				}
			}
			return options;
		}
	}
}
