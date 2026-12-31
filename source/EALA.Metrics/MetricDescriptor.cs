namespace EALA.Metrics
{
	public enum MetricType
	{
		Duration,
		Size,
		Count,
		Ratio,
		Name,
		Enabled,
		Success
	}

	public class MetricDescriptor
	{
		private string m_Name;

		private MetricType m_Type;

		private string m_Description;

		public MetricDescriptor(string name, MetricType type, string description)
		{
			m_Name = name;
			m_Type = type;
			m_Description = description;
		}

		public string Name
		{
			get
			{
				return m_Name;
			}
		}

		public MetricType Type
		{
			get
			{
				return m_Type;
			}
		}

		public string Description
		{
			get
			{
				return m_Description;
			}
		}
	}
}
