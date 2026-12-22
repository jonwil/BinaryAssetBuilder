using System;

namespace BinaryAssetBuilder
{
	public abstract class CommandLineOptionAttribute : Attribute
	{
		private object _MinValue;

		private object _MaxValue;

		private object[] _ValidValueSet;

		public object MinValue
		{
			get
			{
				return _MinValue;
			}
		}

		public object MaxValue
		{
			get
			{
				return _MaxValue;
			}
		}

		public object[] ValidValueSet
		{
			get
			{
				return _ValidValueSet;
			}
		}

		public CommandLineOptionAttribute()
		{
		}

		public CommandLineOptionAttribute(object minValue, object maxValue)
		{
			_MinValue = minValue;
			_MaxValue = maxValue;
		}

		public CommandLineOptionAttribute(object[] validValueSet)
		{
			_ValidValueSet = validValueSet;
		}
	}

	public class OrderedCommandLineOptionAttribute : CommandLineOptionAttribute
	{
		private int _Ordinal;

		public int Ordinal
		{
			get
			{
				return _Ordinal;
			}
		}

		public OrderedCommandLineOptionAttribute(int ordinal)
		{
			_Ordinal = ordinal;
		}

		public OrderedCommandLineOptionAttribute(int ordinal, object minValue, object maxValue)
			: base(minValue, maxValue)
		{
			_Ordinal = ordinal;
		}

		public OrderedCommandLineOptionAttribute(int ordinal, object[] validValueSet)
			: base(validValueSet)
		{
			_Ordinal = ordinal;
		}
	}

	public class OptionalCommandLineOptionAttribute : CommandLineOptionAttribute
	{
		private string _Alias;

		public string Alias
		{
			get
			{
				return _Alias;
			}
		}

		public OptionalCommandLineOptionAttribute(string alias)
		{
			_Alias = alias;
		}

		public OptionalCommandLineOptionAttribute(string alias, object minValue, object maxValue)
			: base(minValue, maxValue)
		{
			_Alias = alias;
		}

		public OptionalCommandLineOptionAttribute(string alias, object[] validValueSet)
			: base(validValueSet)
		{
			_Alias = alias;
		}
	}
}
