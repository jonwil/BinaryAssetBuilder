using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Text;

namespace BinaryAssetBuilder
{
	public class CommandLineOptionProcessor
	{
		private class OrderedOptionInfo : IComparable<OrderedOptionInfo>
		{
			public PropertyDescriptor Descriptor;

			public OrderedCommandLineOptionAttribute OptionAttribute;

			public int CompareTo(OrderedOptionInfo other)
			{
				if (OptionAttribute.Ordinal >= other.OptionAttribute.Ordinal)
				{
					if (OptionAttribute.Ordinal <= other.OptionAttribute.Ordinal)
					{
						return 0;
					}
					return 1;
				}
				return -1;
			}
		}

		private class OptionalOptionInfo : IComparable<OptionalOptionInfo>
		{
			public PropertyDescriptor Descriptor;

			public OptionalCommandLineOptionAttribute OptionAttribute;

			public int CompareTo(OptionalOptionInfo other)
			{
				return string.Compare(Descriptor.DisplayName, other.Descriptor.DisplayName);
			}
		}

		private List<OrderedOptionInfo> _OrderedOptions = new List<OrderedOptionInfo>();

		private List<OptionalOptionInfo> _OptionalOptions = new List<OptionalOptionInfo>();

		private Dictionary<string, OptionalOptionInfo> _OptionalOptionLookup = new Dictionary<string, OptionalOptionInfo>();

		private int _DisplayNameMaxLength;

		private object _SettingsObject;

		public object SettingsObject
		{
			get
			{
				return _SettingsObject;
			}
			set
			{
				SetSettingsObject(value);
			}
		}

		private void SetSettingsObject(object settingsObject)
		{
			_SettingsObject = settingsObject;
			_OrderedOptions.Clear();
			_OptionalOptions.Clear();
			_OptionalOptionLookup.Clear();
			_DisplayNameMaxLength = 0;
			PropertyDescriptorCollection properties = TypeDescriptor.GetProperties(_SettingsObject);
			foreach (PropertyDescriptor property in properties)
			{
				OrderedCommandLineOptionAttribute orderedAttribute = property.Attributes[typeof(OrderedCommandLineOptionAttribute)] as OrderedCommandLineOptionAttribute;
				OptionalCommandLineOptionAttribute optionalAttribute = property.Attributes[typeof(OptionalCommandLineOptionAttribute)] as OptionalCommandLineOptionAttribute;
				if (orderedAttribute != null && optionalAttribute != null)
				{
					throw new InvalidOperationException(string.Format("Command line option property {0} cannot be ordered and optional at the same time", property.Name));
				}
				if (orderedAttribute != null)
				{
					ValidateOption(orderedAttribute, property);
					OrderedOptionInfo orderedInfo = new OrderedOptionInfo();
					orderedInfo.OptionAttribute = orderedAttribute;
					orderedInfo.Descriptor = property;
					_DisplayNameMaxLength = Math.Max(_DisplayNameMaxLength, property.DisplayName.Length);
					_OrderedOptions.Add(orderedInfo);
				}
				else
				{
					if (optionalAttribute == null)
					{
						continue;
					}
					ValidateOption(optionalAttribute, property);
					OptionalOptionInfo optionalInfo = new OptionalOptionInfo();
					optionalInfo.OptionAttribute = optionalAttribute;
					optionalInfo.Descriptor = property;
					_OptionalOptions.Add(optionalInfo);
					_OptionalOptionLookup.Add(property.DisplayName.ToLowerInvariant(), optionalInfo);
					_DisplayNameMaxLength = Math.Max(_DisplayNameMaxLength, property.DisplayName.Length + 1);
					if (!string.IsNullOrEmpty(optionalAttribute.Alias))
					{
						string[] aliases = optionalAttribute.Alias.Split(new char[] { ',' }, StringSplitOptions.RemoveEmptyEntries);
						foreach (string alias in aliases)
						{
							_OptionalOptionLookup.Add(alias.Trim().ToLowerInvariant(), optionalInfo);
						}
					}
				}
			}
			_OptionalOptions.Sort();
			_OrderedOptions.Sort();
		}

		private static void ValidateOption(CommandLineOptionAttribute attribute, PropertyDescriptor descriptor)
		{
			if (descriptor.IsReadOnly)
			{
				throw new InvalidOperationException(string.Format("Property '{0}' is read only.", descriptor.Name));
			}
			if ((attribute.MinValue != null || attribute.MaxValue != null) && descriptor.PropertyType.GetInterface("IComparable") == null)
			{
				throw new InvalidCastException(string.Format("Min and Max are specified but type of option property {1} is not comparable", attribute.MinValue, descriptor.Name));
			}
			if (attribute.MinValue != null && !descriptor.PropertyType.IsAssignableFrom(attribute.MinValue.GetType()))
			{
				throw new InvalidCastException(string.Format("Min value {0} is not assignable to option property {1}", attribute.MinValue, descriptor.Name));
			}
			if (attribute.MaxValue != null && !descriptor.PropertyType.IsAssignableFrom(attribute.MaxValue.GetType()))
			{
				throw new InvalidCastException(string.Format("Max value {0} is not assignable to option property {1}", attribute.MaxValue, descriptor.Name));
			}
			if (attribute.ValidValueSet != null)
			{
				foreach (object validValue in attribute.ValidValueSet)
				{
					if (!descriptor.PropertyType.IsAssignableFrom(validValue.GetType()))
					{
						throw new InvalidCastException(string.Format("Specified valid value {0} is not assignable to option property {1}", validValue, descriptor.Name));
					}
				}
			}
		}

		public CommandLineOptionProcessor(object settingsObject)
		{
			SettingsObject = settingsObject;
		}

		public string GetCommandLineHintText()
		{
			StringBuilder hint = new StringBuilder();
			foreach (OrderedOptionInfo orderedOption in _OrderedOptions)
			{
				hint.AppendFormat("{0} ", orderedOption.Descriptor.DisplayName);
			}
			foreach (OptionalOptionInfo optionalOption in _OptionalOptions)
			{
				hint.AppendFormat("[/{0}", optionalOption.Descriptor.DisplayName);
				if (!string.IsNullOrEmpty(optionalOption.OptionAttribute.Alias))
				{
					hint.Append("|");
					string[] aliases = optionalOption.OptionAttribute.Alias.Split(new char[] { ',' }, StringSplitOptions.RemoveEmptyEntries);
					hint.Append(string.Join("|", aliases));
				}
				optionalOption.Descriptor.GetValue(_SettingsObject);
				hint.Append(":");
				if (optionalOption.Descriptor.PropertyType.IsEnum)
				{
					hint.Append(string.Join("|", Enum.GetNames(optionalOption.Descriptor.PropertyType)));
				}
				else if (optionalOption.OptionAttribute.ValidValueSet != null)
				{
					bool first = true;
					foreach (object validValue in optionalOption.OptionAttribute.ValidValueSet)
					{
						if (!first)
						{
							hint.Append("|");
						}
						first = false;
						hint.Append(validValue);
					}
				}
				else if (optionalOption.OptionAttribute.MinValue != null && optionalOption.OptionAttribute.MaxValue != null)
				{
					hint.AppendFormat("{0}-{1}", optionalOption.OptionAttribute.MinValue, optionalOption.OptionAttribute.MaxValue);
				}
				else if (optionalOption.Descriptor.PropertyType == typeof(bool))
				{
					hint.Append("true|false");
				}
				else
				{
					hint.Append(optionalOption.Descriptor.PropertyType.Name);
				}
				hint.Append("] ");
			}
			return hint.ToString().Trim();
		}

		public string GetCommandLineHelpText()
		{
			StringBuilder help = new StringBuilder();
			foreach (OrderedOptionInfo orderedOption in _OrderedOptions)
			{
				help.AppendFormat("  {0}", orderedOption.Descriptor.DisplayName);
				help.Append(' ', _DisplayNameMaxLength + 5 - orderedOption.Descriptor.DisplayName.Length);
				help.Append(orderedOption.Descriptor.Description);
				object value = orderedOption.Descriptor.GetValue(_SettingsObject);
				if (value != null)
				{
					help.AppendFormat(" (default: {0})", value);
				}
				help.Append("\n");
			}
			foreach (OptionalOptionInfo optionalOption in _OptionalOptions)
			{
				help.AppendFormat("  /{0}", optionalOption.Descriptor.DisplayName);
				help.Append(' ', _DisplayNameMaxLength + 4 - optionalOption.Descriptor.DisplayName.Length);
				help.Append(optionalOption.Descriptor.Description);
				object defaultValue = optionalOption.Descriptor.GetValue(_SettingsObject);
				if (defaultValue != null)
				{
					help.AppendFormat(" (default: {0})", defaultValue);
				}
				help.AppendLine("");
			}
			return help.ToString();
		}

		private static object ValidateValue(CommandLineOptionAttribute attribute, PropertyDescriptor descriptor, string value, List<string> messages)
		{
			object result = null;
			try
			{
				if (descriptor.PropertyType.IsEnum)
				{
					result = Enum.Parse(descriptor.PropertyType, value, true);
				}
				else
				{
					result = Convert.ChangeType(value.Trim('"'), descriptor.PropertyType);
				}
			}
			catch (Exception)
			{
				messages.Add(string.Format("Error: Value '{0}' is not valid for option '{1}'", value, descriptor.DisplayName));
				return null;
			}
			if (attribute.MaxValue != null || attribute.MinValue != null)
			{
				IComparable comparable = result as IComparable;
				if ((attribute.MinValue != null && comparable.CompareTo(attribute.MinValue) < 0) ||
					(attribute.MaxValue != null && comparable.CompareTo(attribute.MaxValue) > 0))
				{
					messages.Add(string.Format("Error: Value '{0}' for option '{1}' is out of bounds", value, descriptor.DisplayName));
					return null;
				}
			}
			if (attribute.ValidValueSet != null)
			{
				bool found = false;
				foreach (object validValue in attribute.ValidValueSet)
				{
					if (result.Equals(validValue))
					{
						found = true;
						break;
					}
				}
				if (!found)
				{
					messages.Add(string.Format("Error: Value '{0}' is not valid for option '{1}'", value, descriptor.DisplayName));
					return null;
				}
			}
			return result;
		}

		public bool ProcessOptions(string[] options, out string[] messages)
		{
			if (options.Length == 1 && !string.IsNullOrEmpty(options[0]) && options[0][0] == '@')
			{
				string responseFile = options[0].Substring(1);
				if (!File.Exists(responseFile))
				{
					throw new BinaryAssetBuilderException(ErrorCode.FileNotFound, "Response file '{0}' not found.", responseFile);
				}
				options = File.ReadAllLines(responseFile);
			}
			return ProcessOptionsInternal(options, out messages);
		}

		private bool ProcessOptionsInternal(string[] options, out string[] messages)
		{
			int optionIndex = 0;
			bool hasErrors = false;
			List<string> messageList = new List<string>();
			int orderedIndex = 0;
			while (orderedIndex < _OrderedOptions.Count)
			{
				OrderedOptionInfo orderedInfo = _OrderedOptions[orderedIndex];
				if (optionIndex == options.Length)
				{
					messageList.Add(string.Format("Error: Command line option '{0}' not specified", orderedInfo.Descriptor.DisplayName));
					hasErrors = true;
				}
				else
				{
					string option = options[optionIndex++].Trim();
					if (string.IsNullOrEmpty(option) || option[0] == '#')
					{
						continue;
					}
					if (option[0] == '/' && _OptionalOptionLookup.ContainsKey(option.Substring(1).Split(':')[0].ToLowerInvariant()))
					{
						messageList.Add(string.Format("Error: '{0}' is an option. '{1}' has to come first. /? lists all options.", option, orderedInfo.Descriptor.DisplayName));
						messages = messageList.ToArray();
						return false;
					}
					object value = ValidateValue(orderedInfo.OptionAttribute, orderedInfo.Descriptor, option, messageList);
					if (value != null)
					{
						orderedInfo.Descriptor.SetValue(_SettingsObject, value);
					}
					else
					{
						hasErrors = true;
					}
				}
				orderedIndex++;
			}
			while (optionIndex < options.Length)
			{
				string option = options[optionIndex++].Trim();
				if (string.IsNullOrEmpty(option) || option[0] == '#')
				{
					continue;
				}
				if (option[0] != '/')
				{
					hasErrors = true;
					messageList.Add(string.Format("Command line option '{0}' does not start with '/'", option));
					continue;
				}
				string[] parts = option.Substring(1).Split(new char[] { ':' }, 2);
				OptionalOptionInfo optionalInfo = null;
				if (!_OptionalOptionLookup.TryGetValue(parts[0].ToLowerInvariant(), out optionalInfo))
				{
					hasErrors = true;
					messageList.Add(string.Format("Error: Unknown command line option '{0}'", parts[0]));
					continue;
				}
				string valueText = null;
				if (parts.Length == 2)
				{
					valueText = parts[1].Trim();
				}
				else if (optionalInfo.Descriptor.PropertyType == typeof(bool))
				{
					valueText = "true";
				}
				else
				{
					hasErrors = true;
					messageList.Add(string.Format("Error: No value for command line option '{0}' specified", optionalInfo.Descriptor.DisplayName));
					continue;
				}
				object value = ValidateValue(optionalInfo.OptionAttribute, optionalInfo.Descriptor, valueText, messageList);
				if (value != null)
				{
					optionalInfo.Descriptor.SetValue(_SettingsObject, value);
				}
				else
				{
					hasErrors = true;
				}
			}
			messages = messageList.ToArray();
			return !hasErrors;
		}
	}
}
