using System.ComponentModel;
using System.Xml.Serialization;
using BinaryAssetBuilder.Core;

namespace BinaryAssetBuilder
{
	[XmlType("buildConfiguration")]
	public class BuildConfiguration
	{
		private string _Name;

		private string _Postfix;

		private string _StreamPostfix;

		private bool _AppendPostfixToStream = true;

		private string _ArtPaths;

		private string _AudioPaths;

		private string _DataPaths;

		[XmlAttribute("name")]
		public string Name
		{
			get
			{
				return _Name;
			}
			set
			{
				_Name = value;
			}
		}

		[XmlAttribute("postfix")]
		public string Postfix
		{
			get
			{
				return _Postfix;
			}
			set
			{
				_Postfix = value;
			}
		}

		[XmlAttribute("streamPostfix")]
		public string StreamPostfix
		{
			get
			{
				return _StreamPostfix;
			}
			set
			{
				_StreamPostfix = value;
			}
		}

		[XmlAttribute("appendPostfixToStream")]
		public bool AppendPostfixToStream
		{
			get
			{
				return _AppendPostfixToStream;
			}
			set
			{
				_AppendPostfixToStream = value;
			}
		}

		[XmlAttribute("artPaths")]
		public string ArtPaths
		{
			get
			{
				return _ArtPaths;
			}
			set
			{
				_ArtPaths = value;
			}
		}

		[XmlAttribute("audioPaths")]
		public string AudioPaths
		{
			get
			{
				return _AudioPaths;
			}
			set
			{
				_AudioPaths = value;
			}
		}

		[XmlAttribute("dataPaths")]
		public string DataPaths
		{
			get
			{
				return _DataPaths;
			}
			set
			{
				_DataPaths = value;
			}
		}
	}

	public class Settings
	{
		public static Settings Current;

		private string _SchemaPath;

		public readonly string _BuildCacheDirectory;

		public readonly bool _SessionCache;

		public readonly bool _BuildCache;

		public readonly string _SessionCacheDirectory;

		[XmlIgnore]
		public readonly bool PartialSessionCache = true;

		[XmlIgnore]
		public readonly TargetPlatform TargetPlatform;

		[XmlIgnore]
		public readonly bool CompressedSessionCache = true;

		[XmlIgnore]
		public readonly bool AlwaysTouchCache;

		[XmlIgnore]
		public readonly bool MetricsReporting;

		private bool _OldOutputFormat;

		private string _DataRoot;

		private int _CacheLevel = 2;

		private int _TraceLevel = 3;

		private int _ErrorLevel;

		private string _BuildConfigurationName;

		private bool _PauseOnError;

		private bool _SingleFile;

		private bool _FreezeSessionCache;

		private bool _LinkedStreams;

		private string _IntermediateOutputDirectory;

		private bool _OutputIntermediateXml;

		private bool _GuiMode;

		private string _OutputDirectory;

		private string _InputPath;

		private string[] _DataPaths;

		private string[] _ArtPaths;

		private string[] _AudioPaths;

		private PluginDescriptor[] _Plugins;

		private PluginDescriptor[] _VerifierPlugins;

		private BuildConfiguration[] _BuildConfigurations;

		private string _DefaultArtPaths;

		private string _DefaultAudioPaths;

		private string _DefaultDataPaths;

		private string _Postfix;

		private string _StreamPostfix;

		private bool _BigEndian;

		private bool _StableSort;

		private string _BasePatchStream;

		private bool _UsePrecompiled;

		private bool _VersionFiles;

		public Settings()
		{
		}

		[OptionalCommandLineOption("sp")]
		[Description("Schema describing the XML file processed")]
		[XmlAttribute("schema")]
		public string SchemaPath
		{
			get
			{
				return _SchemaPath;
			}
			set
			{
				_SchemaPath = value;
			}
		}

		[XmlIgnore]
		public string BuildCacheDirectory
		{
			get
			{
				return _BuildCacheDirectory;
			}
			set
			{
			}
		}

		[XmlIgnore]
		public bool SessionCache
		{
			get
			{
				return _SessionCache;
			}
			set
			{
			}
		}

		[XmlIgnore]
		public bool BuildCache
		{
			get
			{
				return _BuildCache;
			}
			set
			{
			}
		}

		[XmlIgnore]
		public string SessionCacheDirectory
		{
			get
			{
				return _SessionCacheDirectory;
			}
			set
			{
			}
		}

		[XmlIgnore]
		[OptionalCommandLineOption("oof")]
		[Description("Uses the old asset output format with three separate files")]
		public bool OldOutputFormat
		{
			get
			{
				return _OldOutputFormat;
			}
			set
			{
				_OldOutputFormat = value;
			}
		}

		[XmlAttribute("dataRoot")]
		[OptionalCommandLineOption("dr")]
		[Description("Directory used as a root for all stream XML files")]
		public string DataRoot
		{
			get
			{
				return _DataRoot;
			}
			set
			{
				_DataRoot = value;
			}
		}

		[Description("Accepted for compatibility, this version has no session or build cache")]
		[XmlIgnore]
		[OptionalCommandLineOption("cl", 0, 2)]
		public int CacheLevel
		{
			get
			{
				return _CacheLevel;
			}
			set
			{
				_CacheLevel = value;
			}
		}

		[OptionalCommandLineOption("tl", 0, 9)]
		[Description("Trace level for used for output")]
		[XmlIgnore]
		public int TraceLevel
		{
			get
			{
				return _TraceLevel;
			}
			set
			{
				_TraceLevel = value;
			}
		}

		[OptionalCommandLineOption("el", 0, 1)]
		[Description("Error level for reporting")]
		[XmlIgnore]
		public int ErrorLevel
		{
			get
			{
				return _ErrorLevel;
			}
			set
			{
				_ErrorLevel = value;
			}
		}

		[XmlIgnore]
		[OptionalCommandLineOption("bcn")]
		[Description("Name of build configuration to use")]
		public string BuildConfigurationName
		{
			get
			{
				return _BuildConfigurationName;
			}
			set
			{
				_BuildConfigurationName = value;
			}
		}

		[OptionalCommandLineOption("poe")]
		[XmlIgnore]
		[Description("Pause after build is complete if errors occurred")]
		public bool PauseOnError
		{
			get
			{
				return _PauseOnError;
			}
			set
			{
				_PauseOnError = value;
			}
		}

		[XmlIgnore]
		[OptionalCommandLineOption("sf")]
		[Description("Enable single file mode")]
		public bool SingleFile
		{
			get
			{
				return _SingleFile;
			}
			set
			{
				_SingleFile = value;
			}
		}

		[Description("Accepted for compatibility, this version has no session cache")]
		[XmlIgnore]
		[OptionalCommandLineOption("fsc")]
		public bool FreezeSessionCache
		{
			get
			{
				return _FreezeSessionCache;
			}
			set
			{
				_FreezeSessionCache = value;
			}
		}

		[Description("Enables linked streams")]
		[OptionalCommandLineOption("ls")]
		[XmlIgnore]
		public bool LinkedStreams
		{
			get
			{
				return _LinkedStreams;
			}
			set
			{
				_LinkedStreams = value;
			}
		}

		[Description("Directory for intermediate files")]
		[XmlIgnore]
		[OptionalCommandLineOption("iod")]
		public string IntermediateOutputDirectory
		{
			get
			{
				return _IntermediateOutputDirectory;
			}
			set
			{
				_IntermediateOutputDirectory = value;
			}
		}

		[XmlIgnore]
		[Description("Generates intermediate XML files for testing purposes")]
		[OptionalCommandLineOption("oix")]
		public bool OutputIntermediateXml
		{
			get
			{
				return _OutputIntermediateXml;
			}
			set
			{
				_OutputIntermediateXml = value;
			}
		}

		[Description("Creates a new window for text output")]
		[XmlIgnore]
		[OptionalCommandLineOption("gui")]
		public bool GuiMode
		{
			get
			{
				return _GuiMode;
			}
			set
			{
				_GuiMode = value;
			}
		}

		[XmlIgnore]
		[Description("Output directory for generated data")]
		[OptionalCommandLineOption("od")]
		public string OutputDirectory
		{
			get
			{
				return _OutputDirectory;
			}
			set
			{
				_OutputDirectory = value;
			}
		}

		[OrderedCommandLineOption(0)]
		[Description("XML file to process")]
		[XmlIgnore]
		[DisplayName("input_path")]
		public string InputPath
		{
			get
			{
				return _InputPath;
			}
			set
			{
				_InputPath = value;
			}
		}

		[XmlIgnore]
		public string[] DataPaths
		{
			get
			{
				return _DataPaths;
			}
			set
			{
				_DataPaths = value;
			}
		}

		[XmlIgnore]
		public string[] ArtPaths
		{
			get
			{
				return _ArtPaths;
			}
			set
			{
				_ArtPaths = value;
			}
		}

		[XmlIgnore]
		public string[] AudioPaths
		{
			get
			{
				return _AudioPaths;
			}
			set
			{
				_AudioPaths = value;
			}
		}

		[XmlArray("plugins")]
		public PluginDescriptor[] Plugins
		{
			get
			{
				return _Plugins;
			}
			set
			{
				_Plugins = value;
			}
		}

		[XmlArray("verifiers")]
		public PluginDescriptor[] VerifierPlugins
		{
			get
			{
				return _VerifierPlugins;
			}
			set
			{
				_VerifierPlugins = value;
			}
		}

		[XmlArray("buildConfigurations")]
		public BuildConfiguration[] BuildConfigurations
		{
			get
			{
				return _BuildConfigurations;
			}
			set
			{
				_BuildConfigurations = value;
			}
		}

		[Description("Default search paths for ART: path alias")]
		[XmlAttribute("defaultArtPaths")]
		[OptionalCommandLineOption("art")]
		public string DefaultArtPaths
		{
			get
			{
				return _DefaultArtPaths;
			}
			set
			{
				_DefaultArtPaths = value;
			}
		}

		[Description("Default search paths for AUDIO: path alias")]
		[XmlAttribute("defaultAudioPaths")]
		[OptionalCommandLineOption("audio")]
		public string DefaultAudioPaths
		{
			get
			{
				return _DefaultAudioPaths;
			}
			set
			{
				_DefaultAudioPaths = value;
			}
		}

		[Description("Default search paths for DATA: path alias")]
		[OptionalCommandLineOption("data")]
		[XmlAttribute("defaultDataPaths")]
		public string DefaultDataPaths
		{
			get
			{
				return _DefaultDataPaths;
			}
			set
			{
				_DefaultDataPaths = value;
			}
		}

		[XmlIgnore]
		public string Postfix
		{
			get
			{
				return _Postfix;
			}
			set
			{
				_Postfix = value;
			}
		}

		[XmlIgnore]
		public string StreamPostfix
		{
			get
			{
				return _StreamPostfix;
			}
			set
			{
				_StreamPostfix = value;
			}
		}

		[XmlIgnore]
		public bool BigEndian
		{
			get
			{
				return _BigEndian;
			}
			set
			{
				_BigEndian = value;
			}
		}

		[XmlIgnore]
		[OptionalCommandLineOption("ss")]
		[Description("Sort assets in a manner that is stable, but slower")]
		public bool StableSort
		{
			get
			{
				return _StableSort;
			}
			set
			{
				_StableSort = value;
			}
		}

		[XmlIgnore]
		[Description("Base stream upon which to do a patch")]
		[OptionalCommandLineOption("bps")]
		public string BasePatchStream
		{
			get
			{
				return _BasePatchStream;
			}
			set
			{
				_BasePatchStream = value;
			}
		}

		[Description("If true, referenced streams will not be compiled if their .manifest output is available")]
		[XmlAttribute("usePrecompiled")]
		[OptionalCommandLineOption("pc")]
		public bool UsePrecompiled
		{
			get
			{
				return _UsePrecompiled;
			}
			set
			{
				_UsePrecompiled = value;
			}
		}

		[XmlAttribute("versionFiles")]
		[OptionalCommandLineOption("vf")]
		[Description("If true, generates a .version file for each stream containing the stream suffix used")]
		public bool VersionFiles
		{
			get
			{
				return _VersionFiles;
			}
			set
			{
				_VersionFiles = value;
			}
		}
	}
}
