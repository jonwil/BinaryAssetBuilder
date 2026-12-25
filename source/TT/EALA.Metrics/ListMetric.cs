using System.Collections;

namespace EALA.Metrics
{
	public class ListMetric
	{
		private ArrayList m_Metrics = new ArrayList();

		public ListMetric()
		{
		}

		public void AddMetric(Metric m)
		{
			m_Metrics.Add(m);
		}

		public ArrayList Metrics
		{
			get
			{
				return m_Metrics;
			}
		}
	}
}
