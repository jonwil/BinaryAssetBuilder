using System;
using System.Collections.Specialized;
using System.Configuration;
using System.Reflection;

namespace EALA.Metrics
{
	public class SqlMetricsListener : IMetricsListener
	{
		private SqlMetricsWriter m_smw;

		private ListMetric m_Metrics = new ListMetric();

		public SqlMetricsListener()
		{
		}

		public void Open()
		{
			try
			{
				Assembly entryAssembly = Assembly.GetEntryAssembly();
				AssemblyName entryName = entryAssembly.GetName();
				string applicationName = entryName.Name;
				string applicationVersion = entryName.Version.ToString();
				NameValueCollection settings = (NameValueCollection)ConfigurationManager.GetSection("SqlMetricsListener");
				string databaseServer = settings["address"];
				string databaseName = settings["database"];
				string databaseUser = settings["user"];
				string databasePassword = settings["password"];
				string projectName = settings["projectname"];
				m_smw = new SqlMetricsWriter(applicationName, applicationVersion, projectName, databaseServer, databaseName, databaseUser, databasePassword);
			}
			catch (Exception e)
			{
				throw e;
			}
		}

		public void Close()
		{
			m_smw.Submit(m_Metrics.Metrics);
			m_smw = null;
		}

		public void SubmitMetrics(Metric m)
		{
			m_Metrics.AddMetric(m);
		}
	}
}
