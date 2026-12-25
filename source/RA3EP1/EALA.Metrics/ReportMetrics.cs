using System;

namespace EALA.Metrics
{
	public class ReportMetrics
	{
		public ReportMetrics()
		{
		}

		public void AddMetric(Metric m)
		{
			Console.WriteLine(m.ToString());
		}
	}
}
