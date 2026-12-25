using System;
using System.Collections.Generic;
using System.Collections.Specialized;
using System.Configuration;
using System.IO;
using System.Text;
using EALA.Metrics;

namespace BinaryAssetBuilder
{
	// Appends one line of the build's metrics to a comma separated file per machine.
	public class FileMetricsListener : IMetricsListener
	{
		private Dictionary<string, Metric> _Metrics = new Dictionary<string, Metric>();

		private string _FilePathStub;

		private MetricDescriptor[] _Descriptors;

		public FileMetricsListener(MetricDescriptor[] descriptors)
		{
			NameValueCollection settings = (NameValueCollection)ConfigurationManager.GetSection("BABFileMetricsListener");
			_FilePathStub = settings["filepathstub"];
			_Descriptors = descriptors;
		}

		public void Open()
		{
		}

		public void SubmitMetrics(Metric m)
		{
			_Metrics.Add(m.Name, m);
		}

		public void Close()
		{
			FlushMetrics();
			_Metrics.Clear();
		}

		public void FlushMetrics()
		{
			StringBuilder header = new StringBuilder("Time,User,Machine,Map");
			StringBuilder line = new StringBuilder();
			line.AppendFormat("{0:G},{1},{2}", DateTime.Now, MetricManager.AppData.UserName, MetricManager.AppData.MachineName);
			foreach (MetricDescriptor descriptor in _Descriptors)
			{
				header.AppendFormat(",{0}", descriptor.Name);
				Metric metric = null;
				if (_Metrics.TryGetValue(descriptor.Name, out metric))
				{
					if (metric.Descriptor.Type == MetricType.Duration)
					{
						line.AppendFormat(",{0}", TimeSpan.FromSeconds((double)metric.Data));
					}
					else if (metric.Descriptor.Type == MetricType.Enabled)
					{
						line.AppendFormat(",{0}", (bool)metric.Data ? 1 : 0);
					}
					else
					{
						line.AppendFormat(",{0}", metric.Data);
					}
				}
				else
				{
					line.Append(",");
				}
			}
			_Metrics.Clear();
			try
			{
				FileInfo file = new FileInfo(_FilePathStub + MetricManager.AppData.MachineName + ".csv");
				StreamWriter writer = file.AppendText();
				if (file.Length == 0)
				{
					writer.WriteLine(header.ToString());
				}
				writer.WriteLine(line.ToString());
				writer.Close();
			}
			catch
			{
			}
		}
	}
}
