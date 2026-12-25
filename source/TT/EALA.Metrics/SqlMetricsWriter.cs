using System;
using System.Collections;
using System.Data;
using System.Data.SqlClient;
using System.Security.Principal;

namespace EALA.Metrics
{
	public class SqlMetricsWriter
	{
		private int m_SessionId;

		private Hashtable m_MetricDescriptors = new Hashtable();

		private string m_UserName = WindowsIdentity.GetCurrent().Name.ToString();

		private string m_MachineName = Environment.MachineName;

		private string m_BuildInfo = "";

		private static string m_SqlParameters;

		public SqlMetricsWriter(string applicationName, string applicationDescription, string applicationVersion, string projectName, string projectDescription, string databaseServer, string databaseName, string databaseUser, string databasePassword)
		{
			SetUpDatabase(applicationName, applicationDescription, applicationVersion, projectName, projectDescription, databaseServer, databaseName, databaseUser, databasePassword);
		}

		public SqlMetricsWriter(string applicationName, string applicationVersion, string projectName, string databaseServer, string databaseName, string databaseUser, string databasePassword)
		{
			SetUpDatabase(applicationName, "", applicationVersion, projectName, "", databaseServer, databaseName, databaseUser, databasePassword);
		}

		private void SetUpDatabase(string applicationName, string applicationDescription, string applicationVersion, string projectName, string projectDescription, string databaseServer, string databaseName, string databaseUser, string databasePassword)
		{
			m_SqlParameters = string.Format("data source=\"{0}\";initial catalog={1};user id={2};pwd={3}", databaseServer, databaseName, databaseUser, databasePassword);
			m_SessionId = CreateSession(applicationName, applicationVersion, applicationDescription, projectName, projectDescription, m_UserName, m_MachineName, m_BuildInfo);
		}

		private int CreateSession(string applicationName, string applicationVersion, string applicationDescription, string projectName, string projectDescription, string username, string machineName, string buildInfo)
		{
			int sessionId = 0;
			try
			{
				using (SqlConnection connection = new SqlConnection(m_SqlParameters))
				{
					connection.Open();
					string procedure = "InsertSession";
					SqlCommand command = new SqlCommand(procedure, connection);
					command.CommandType = CommandType.StoredProcedure;
					command.Parameters.AddWithValue("@ApplicationName", applicationName);
					command.Parameters.AddWithValue("@ApplicationVersion", applicationVersion);
					if (applicationDescription.Length > 0)
					{
						command.Parameters.AddWithValue("@ApplicationDescription", applicationDescription);
					}
					command.Parameters.AddWithValue("@ProjectName", projectName);
					if (projectDescription.Length > 0)
					{
						command.Parameters.AddWithValue("@ProjectDescription", projectDescription);
					}
					command.Parameters.AddWithValue("@Username", username);
					command.Parameters.AddWithValue("@MachineName", machineName);
					command.Parameters.AddWithValue("BuildInfo", buildInfo);
					SqlParameter sessionIdParameter = new SqlParameter("@SessionId", SqlDbType.Int);
					sessionIdParameter.Direction = ParameterDirection.Output;
					command.Parameters.Add(sessionIdParameter);
					command.ExecuteNonQuery();
					sessionId = (int)sessionIdParameter.Value;
				}
			}
			catch (Exception e)
			{
				throw e;
			}
			return sessionId;
		}

		private void UpdateMetricDescriptors()
		{
			try
			{
				using (SqlConnection connection = new SqlConnection(m_SqlParameters))
				{
					connection.Open();
					string procedure = "RetrieveMetricNameId";
					ArrayList descriptors = new ArrayList(m_MetricDescriptors.Keys);
					foreach (MetricDescriptor descriptor in descriptors)
					{
						SqlCommand command = new SqlCommand(procedure, connection);
						command.CommandType = CommandType.StoredProcedure;
						command.Parameters.AddWithValue("@MetricName", descriptor.Name);
						command.Parameters.AddWithValue("@MetricType", descriptor.Type.ToString());
						command.Parameters.AddWithValue("@MetricTypeEnumId", descriptor.Type.GetHashCode());
						if (descriptor.Description.Length > 0)
						{
							command.Parameters.AddWithValue("@MetricDescription", descriptor.Description);
						}
						SqlParameter nameIdParameter = new SqlParameter("@MetricNameId", SqlDbType.Int);
						nameIdParameter.Direction = ParameterDirection.Output;
						command.Parameters.Add(nameIdParameter);
						command.ExecuteNonQuery();
						m_MetricDescriptors[descriptor] = (int)nameIdParameter.Value;
					}
				}
			}
			catch (Exception e)
			{
				throw e;
			}
		}

		private void PopulateMetricDescriptors(ICollection metrics)
		{
			foreach (Metric metric in metrics)
			{
				m_MetricDescriptors[metric.Descriptor] = null;
			}
		}

		private void LookUpMetricDescriptors(ICollection metrics)
		{
			PopulateMetricDescriptors(metrics);
			UpdateMetricDescriptors();
		}

		// The data after a metric's first go into rows of their own under the metric's entry.
		private void InsertMetricValueIntoDatabase(Metric m, int metricEntryId)
		{
			try
			{
				using (SqlConnection connection = new SqlConnection(m_SqlParameters))
				{
					connection.Open();
					string procedure = "InsertMetricValueOnly";
					bool skippedFirst = false;
					foreach (object data in m.DataList)
					{
						if (!skippedFirst)
						{
							skippedFirst = true;
						}
						else
						{
							SqlCommand command = new SqlCommand(procedure, connection);
							command.CommandType = CommandType.StoredProcedure;
							Type dataType = data.GetType();
							SqlParameter intValue = new SqlParameter();
							SqlParameter stringValue = new SqlParameter();
							SqlParameter floatValue = new SqlParameter();
							SqlParameter dtValue = new SqlParameter();
							SqlParameter longValue = new SqlParameter();
							intValue.ParameterName = "@IntValue";
							stringValue.ParameterName = "@StringValue";
							floatValue.ParameterName = "@FloatValue";
							dtValue.ParameterName = "@DtValue";
							longValue.ParameterName = "@LongValue";
							intValue.Value = "0";
							stringValue.Value = string.Empty;
							floatValue.Value = "0";
							dtValue.Value = DateTime.Parse("1/1/1753 12:00:00 AM");
							longValue.Value = "0";
							if (dataType == typeof(int))
							{
								intValue.Value = ((int)data).ToString();
							}
							else if (dataType == typeof(bool))
							{
								if ((bool)data)
								{
									intValue.Value = "1";
								}
								else
								{
									intValue.Value = "0";
								}
							}
							else if (dataType == typeof(string))
							{
								stringValue.Value = (string)data;
							}
							else if (dataType == typeof(float))
							{
								floatValue.Value = ((float)data).ToString();
							}
							else if (dataType == typeof(double))
							{
								floatValue.Value = ((double)data).ToString();
							}
							else if (dataType == typeof(TimeSpan))
							{
								floatValue.Value = ((TimeSpan)data).TotalSeconds.ToString();
							}
							else if (dataType == typeof(long))
							{
								longValue.Value = ((long)data).ToString();
							}
							command.Parameters.Add(intValue);
							command.Parameters.Add(stringValue);
							command.Parameters.Add(floatValue);
							command.Parameters.Add(dtValue);
							command.Parameters.Add(longValue);
							command.Parameters.AddWithValue("MetricEntryId", metricEntryId);
							command.ExecuteNonQuery();
						}
					}
				}
			}
			catch (Exception e)
			{
				throw e;
			}
		}

		private void InsertMetricsIntoDatabase(ICollection metrics)
		{
			try
			{
				using (SqlConnection connection = new SqlConnection(m_SqlParameters))
				{
					connection.Open();
					string procedure = "InsertMetricValue";
					foreach (Metric metric in metrics)
					{
						SqlCommand command = new SqlCommand(procedure, connection);
						command.CommandType = CommandType.StoredProcedure;
						Type dataType = metric.Data.GetType();
						SqlParameter intValue = new SqlParameter();
						SqlParameter stringValue = new SqlParameter();
						SqlParameter floatValue = new SqlParameter();
						SqlParameter dtValue = new SqlParameter();
						SqlParameter longValue = new SqlParameter();
						intValue.ParameterName = "@IntValue";
						stringValue.ParameterName = "@StringValue";
						floatValue.ParameterName = "@FloatValue";
						dtValue.ParameterName = "@DtValue";
						longValue.ParameterName = "@LongValue";
						intValue.Value = "0";
						stringValue.Value = string.Empty;
						floatValue.Value = "0";
						dtValue.Value = DateTime.Parse("1/1/1753 12:00:00 AM");
						longValue.Value = "0";
						if (dataType == typeof(int))
						{
							intValue.Value = ((int)metric.Data).ToString();
						}
						else if (dataType == typeof(bool))
						{
							if ((bool)metric.Data)
							{
								intValue.Value = "1";
							}
							else
							{
								intValue.Value = "0";
							}
						}
						else if (dataType == typeof(string))
						{
							stringValue.Value = (string)metric.Data;
						}
						else if (dataType == typeof(float))
						{
							floatValue.Value = ((float)metric.Data).ToString();
						}
						else if (dataType == typeof(double))
						{
							floatValue.Value = ((double)metric.Data).ToString();
						}
						else if (dataType == typeof(TimeSpan))
						{
							floatValue.Value = ((TimeSpan)metric.Data).TotalSeconds.ToString();
						}
						else if (dataType == typeof(long))
						{
							longValue.Value = ((long)metric.Data).ToString();
						}
						command.Parameters.Add(intValue);
						command.Parameters.Add(stringValue);
						command.Parameters.Add(floatValue);
						command.Parameters.Add(dtValue);
						command.Parameters.Add(longValue);
						command.Parameters.AddWithValue("@MetricNameId", m_MetricDescriptors[metric.Descriptor]);
						command.Parameters.AddWithValue("@SessionId", m_SessionId);
						command.Parameters.AddWithValue("@Timestamp", metric.TimeStamp);
						SqlParameter entryIdParameter = new SqlParameter("@MetricEntryId", SqlDbType.Int);
						entryIdParameter.Direction = ParameterDirection.Output;
						command.Parameters.Add(entryIdParameter);
						command.ExecuteNonQuery();
						int metricEntryId = (int)entryIdParameter.Value;
						if (metric.DataList.Length > 1)
						{
							InsertMetricValueIntoDatabase(metric, metricEntryId);
						}
					}
				}
			}
			catch (Exception e)
			{
				throw e;
			}
		}

		public void Submit(ICollection metrics)
		{
			LookUpMetricDescriptors(metrics);
			InsertMetricsIntoDatabase(metrics);
		}
	}
}
