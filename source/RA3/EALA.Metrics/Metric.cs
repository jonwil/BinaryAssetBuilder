using System;
using System.Text;

namespace EALA.Metrics
{
	public class Metric
	{
		private MetricDescriptor m_descriptor;

		private object[] m_datalist;

		private DateTime m_timestamp;

		private static string[] _BytePostfix = new string[] { "Bytes", "KiB", "MiB", "GiB", "TiB", "PiB", "EiB", "ZiB", "YiB" };

		public Metric(MetricDescriptor md, params object[] datalist)
		{
			m_timestamp = DateTime.Now;
			m_datalist = datalist;
			m_descriptor = md;
		}

		public override string ToString()
		{
			StringBuilder text = new StringBuilder();
			text.AppendFormat("[{0:G}] {1}: ", m_timestamp, m_descriptor.Description);
			object data = m_datalist[0];
			switch (m_descriptor.Type)
			{
				case MetricType.Duration:
					text.Append(TimeSpan.FromSeconds((double)data).ToString());
					break;
				case MetricType.Size:
					double size = (long)data;
					foreach (string postfix in _BytePostfix)
					{
						if (size < 1024.0)
						{
							text.AppendFormat("{0:n} {1}", size, postfix);
							break;
						}
						size /= 1024.0;
					}
					break;
				default:
					text.Append(data);
					break;
			}
			if (m_datalist.Length > 1)
			{
				text.AppendFormat(" [ {0}", m_datalist[1]);
				string separator = string.Empty;
				for (int i = 2; i < m_datalist.Length; i++)
				{
					text.AppendFormat(", {0}", m_datalist[i]);
				}
				text.Append("]");
			}
			return text.ToString();
		}

		public string Name
		{
			get
			{
				return m_descriptor.Name;
			}
		}

		public MetricDescriptor Descriptor
		{
			get
			{
				return m_descriptor;
			}
		}

		public DateTime TimeStamp
		{
			get
			{
				return m_timestamp;
			}
		}

		public object Data
		{
			get
			{
				return m_datalist[0];
			}
		}

		public object[] DataList
		{
			get
			{
				return m_datalist;
			}
		}
	}
}
