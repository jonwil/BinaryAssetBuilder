using System;
using System.Collections;
using System.Collections.Generic;

namespace EALA.Metrics
{
	public class MetricManager
	{
		private static MetricApplicationData m_AppData;

		private static ArrayList m_Listeners;

		private static bool m_SessionOpen;

		private static Dictionary<string, MetricDescriptor> _DescriptorMap;

		private static bool m_Enabled;

		static MetricManager()
		{
			m_Listeners = new ArrayList();
			m_SessionOpen = false;
			_DescriptorMap = new Dictionary<string, MetricDescriptor>();
			m_Enabled = true;
			m_AppData = new MetricApplicationData();
		}

		public static void AddListener(IMetricsListener listener)
		{
			if (m_SessionOpen)
			{
				throw new ArgumentException("Cannot add a new listener while session is open.");
			}
			m_Listeners.Add(listener);
		}

		public static void OpenSession()
		{
			if (m_SessionOpen)
			{
				throw new ArgumentException("Session already opened.");
			}
			foreach (IMetricsListener listener in m_Listeners)
			{
				listener.Open();
			}
			m_SessionOpen = true;
			m_Enabled = true;
		}

		public static bool Enabled
		{
			get
			{
				return m_Enabled;
			}
			set
			{
				m_Enabled = value;
			}
		}

		public static void CloseSession()
		{
			if (!m_SessionOpen)
			{
				throw new ArgumentException("Session not opened.");
			}
			foreach (IMetricsListener listener in m_Listeners)
			{
				listener.Close();
			}
			m_SessionOpen = false;
		}

		public static void Submit(string descriptorName, params object[] datalist)
		{
			MetricDescriptor descriptor = null;
			if (_DescriptorMap.TryGetValue(descriptorName.ToLower(), out descriptor))
			{
				SubmitInternal(descriptor, datalist);
			}
		}

		public static void Submit(MetricDescriptor descriptor, params object[] datalist)
		{
			if (_DescriptorMap.ContainsKey(descriptor.Name.ToLower()))
			{
				SubmitInternal(descriptor, datalist);
			}
		}

		// The first sample is stored as the type the descriptor's kind of metric calls for.
		private static void SubmitInternal(MetricDescriptor descriptor, params object[] samples)
		{
			if (!m_SessionOpen || !m_Enabled)
			{
				return;
			}
			if (samples.Length == 0)
			{
				return;
			}
			object sample = samples[0];
			object converted = null;
			switch (descriptor.Type)
			{
				case MetricType.Count:
					converted = Convert.ToInt32(sample);
					break;
				case MetricType.Size:
					converted = Convert.ToInt64(sample);
					break;
				case MetricType.Duration:
					if (sample.GetType() == typeof(TimeSpan))
					{
						converted = ((TimeSpan)sample).TotalSeconds;
					}
					else
					{
						converted = Convert.ToDouble(sample);
					}
					break;
				case MetricType.Enabled:
					converted = Convert.ToBoolean(sample);
					break;
				case MetricType.Success:
					converted = Convert.ToBoolean(sample);
					break;
				case MetricType.Name:
					converted = Convert.ToString(sample);
					break;
				case MetricType.Ratio:
					converted = Convert.ToSingle(sample);
					break;
				default:
					converted = sample;
					break;
			}
			samples[0] = converted;
			foreach (IMetricsListener listener in m_Listeners)
			{
				listener.SubmitMetrics(new Metric(descriptor, samples));
			}
		}

		public static MetricDescriptor GetDescriptor(string name, MetricType type, string description)
		{
			string key = name.ToLower();
			MetricDescriptor descriptor = null;
			if (!_DescriptorMap.TryGetValue(key, out descriptor))
			{
				descriptor = new MetricDescriptor(name, type, description);
				_DescriptorMap.Add(key, descriptor);
			}
			return descriptor;
		}

		public static MetricApplicationData AppData
		{
			get
			{
				return m_AppData;
			}
		}
	}
}
