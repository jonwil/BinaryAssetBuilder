using System;
using System.ComponentModel;
using System.Xml.Serialization;
using BinaryAssetBuilder.Core;

namespace BinaryAssetBuilder
{
	[XmlType("buildConfiguration")]
	public class BuildConfiguration : ICloneable
	{
		[XmlAttribute("name")]
		public string Name { get; set; }

		[XmlAttribute("postfix")]
		public string Postfix { get; set; }

		[XmlAttribute("streamPostfix")]
		public string StreamPostfix { get; set; }

		[XmlAttribute("appendPostfixToStream")]
		public bool AppendPostfixToStream { get; set; } = true;

		[XmlAttribute("artPaths")]
		public string ArtPaths { get; set; }

		[XmlAttribute("audioPaths")]
		public string AudioPaths { get; set; }

		[XmlAttribute("dataPaths")]
		public string DataPaths { get; set; }

		public string GetStreamPostfix()
		{
			if (StreamPostfix != null)
			{
				return StreamPostfix;
			}
			return AppendPostfixToStream && !string.IsNullOrEmpty(Postfix) ? "_" + Postfix : "";
		}

		public object Clone()
		{
			return MemberwiseClone();
		}
	}

	public class Settings : ICloneable
	{
		public static Settings Current;

		[XmlAttribute("game")]
		public string GameName { get; set; }

		[XmlIgnore]
		[OptionalCommandLineOption("cl", 0, 2)]
		[Description("Caches to use: 0 none, 1 the build cache, 2 the session cache as well. Short for /bc and /sc")]
		public int CacheLevel
		{
			get
			{
				return SessionCache ? 2 : BuildCache ? 1 : 0;
			}
			set
			{
				SessionCache = value > 1;
				BuildCache = value > 0;
			}
		}

		[XmlAttribute("schema")]
		[OptionalCommandLineOption("sp")]
		[Description("Schema describing the XML file processed")]
		public string SchemaPath { get; set; }

		[OptionalCommandLineOption("bcp,bcd")]
		[XmlAttribute("buildCacheRoot")]
		[Description("Directory used for caching assets on the network")]
		public string BuildCacheDirectory { get; set; }

		[XmlIgnore]
		[OptionalCommandLineOption("sc")]
		[Description("Enable session cache")]
		public bool SessionCache { get; set; } = true;

		[XmlAttribute("buildCache")]
		[Description("Enable build cache")]
		[OptionalCommandLineOption("bc")]
		public bool BuildCache { get; set; } = true;

		[Description("Directory used for storing the session cache")]
		[OptionalCommandLineOption("scd,scp")]
		[XmlIgnore]
		public string SessionCacheDirectory { get; set; }

		[Description("Save session cache on aborted build")]
		[OptionalCommandLineOption("psc")]
		[XmlIgnore]
		public bool PartialSessionCache { get; set; } = true;

		[Description("Target platform for generated data")]
		[OptionalCommandLineOption("tp")]
		[XmlIgnore]
		public TargetPlatform TargetPlatform { get; set; }

		[OptionalCommandLineOption("csc")]
		[Description("Generate compressed session cache")]
		[XmlIgnore]
		public bool CompressedSessionCache { get; set; } = true;

		[OptionalCommandLineOption("atc")]
		[Description("Touch files in build cache even when not copied.")]
		[XmlIgnore]
		public bool AlwaysTouchCache { get; set; }

		[Description("Enables metrics reporting")]
		[XmlIgnore]
		[OptionalCommandLineOption("mr")]
		public bool MetricsReporting { get; set; }

		[XmlAttribute("dataRoot")]
		[OptionalCommandLineOption("dr")]
		[Description("Directory used as a root for all stream XML files")]
		public string DataRoot { get; set; }

		[XmlIgnore]
		[Description("Trace level used for output")]
		[OptionalCommandLineOption("tl", 0, 9)]
		public int TraceLevel { get; set; } = 3;

		[Description("Error level for reporting")]
		[XmlIgnore]
		[OptionalCommandLineOption("el", 0, 1)]
		public int ErrorLevel { get; set; }

		[OptionalCommandLineOption("bcn")]
		[Description("Name of build configuration to use")]
		[XmlIgnore]
		public string BuildConfigurationName { get; set; }

		[Description("Pause after build is complete if errors occurred")]
		[XmlIgnore]
		[OptionalCommandLineOption("poe")]
		public bool PauseOnError { get; set; }

		[OptionalCommandLineOption("sf")]
		[XmlIgnore]
		[Description("Enable single file mode")]
		public bool SingleFile { get; set; }

		[XmlIgnore]
		[Description("Prevents updating the session cache (used for debugging)")]
		[OptionalCommandLineOption("fsc")]
		public bool FreezeSessionCache { get; set; }

		[Description("Enables linked streams")]
		[XmlIgnore]
		[OptionalCommandLineOption("ls")]
		public bool LinkedStreams { get; set; }

		[OptionalCommandLineOption("iod")]
		[Description("Directory for intermediate files")]
		[XmlIgnore]
		public string IntermediateOutputDirectory { get; set; }

		[Description("Generates intermediate XML files for testing purposes")]
		[XmlIgnore]
		[OptionalCommandLineOption("oix")]
		public bool OutputIntermediateXml { get; set; }

		[Description("Creates a new window for text output")]
		[OptionalCommandLineOption("gui")]
		[XmlIgnore]
		public bool GuiMode { get; set; }

		[Description("Forces the slow asset and cdata cleanup")]
		[OptionalCommandLineOption("slowclean")]
		[XmlIgnore]
		public bool ForceSlowCleanup { get; set; }

		[OptionalCommandLineOption("od")]
		[Description("Output directory for generated data")]
		[XmlIgnore]
		public string OutputDirectory { get; set; }

		[XmlIgnore]
		[OrderedCommandLineOption(0)]
		[DisplayName("input_path")]
		[Description("XML file to process")]
		public string InputPath { get; set; }

		[XmlIgnore]
		public string[] DataPaths { get; set; }

		// The data paths with {mod}. They come after the others, but first for what a mod includes as a part of itself.
		[XmlIgnore]
		public string[] ModDataPaths { get; set; }

		[XmlIgnore]
		public string[] ArtPaths { get; set; }

		[XmlIgnore]
		public string[] AudioPaths { get; set; }

		[XmlArray("plugins")]
		public PluginDescriptor[] Plugins { get; set; }

		[XmlArray("verifiers")]
		public PluginDescriptor[] VerifierPlugins { get; set; }

		[XmlArray("buildConfigurations")]
		public BuildConfiguration[] BuildConfigurations { get; set; }

		[XmlIgnore]
		[OptionalCommandLineOption("mod")]
		[Description("Folder in Mods that stands for {mod} in the search paths, if it is not the one of the input file")]
		public string ModName { get; set; }

		[Description("Default search paths for ART: path alias")]
		[XmlAttribute("defaultArtPaths")]
		[OptionalCommandLineOption("art")]
		public string DefaultArtPaths { get; set; }

		[OptionalCommandLineOption("audio")]
		[Description("Default search paths for AUDIO: path alias")]
		[XmlAttribute("defaultAudioPaths")]
		public string DefaultAudioPaths { get; set; }

		[OptionalCommandLineOption("data")]
		[Description("Default search paths for DATA: path alias")]
		[XmlAttribute("defaultDataPaths")]
		public string DefaultDataPaths { get; set; }

		[XmlIgnore]
		public string Postfix { get; set; }

		[XmlIgnore]
		public string StreamPostfix { get; set; }

		[XmlIgnore]
		public bool BigEndian { get; set; }

		[XmlIgnore]
		[OptionalCommandLineOption("ss")]
		[Description("Sort assets in a manner that is stable, but slower")]
		public bool StableSort { get; set; }

		[Description("Base stream upon which to do a patch")]
		[XmlIgnore]
		[OptionalCommandLineOption("bps")]
		public string BasePatchStream { get; set; }

		[OptionalCommandLineOption("pc")]
		[Description("If true, referenced streams will not be compiled if their .manifest output is available")]
		[XmlAttribute("usePrecompiled")]
		public bool UsePrecompiled { get; set; }

		[Description("If true, generates a .version file for each stream containing the stream suffix used")]
		[XmlAttribute("versionFiles")]
		[OptionalCommandLineOption("vf")]
		public bool VersionFiles { get; set; }

		[OptionalCommandLineOption("cpf")]
		[Description("If specified, appends this postfix to the configuration-defined stream postfix.  Useful for versioning.")]
		public string CustomPostfix { get; set; } = "";

		public object Clone()
		{
			return MemberwiseClone();
		}

		public string AssetNamespace { get; set; } = "uri:ea.com:eala:asset";

		[Description("Specifies whether to compile an asset report")]
		[OptionalCommandLineOption("oar")]
		[XmlAttribute("OutputAssetReport")]
		public bool OutputAssetReport { get; set; }

		[Description("Writes the stringhashes stream with every string whose hash the data use")]
		[OptionalCommandLineOption("osh")]
		[XmlAttribute("OutputStringHashes")]
		public bool OutputStringHashes { get; set; } = true;

		[XmlArray("StringHashBins")]
		public StringHashBinDescriptor[] StringHashBinDescriptors { get; set; }

		[Description("Writes the manifest even when none of its assets changed")]
		[OptionalCommandLineOption("fmc")]
		[XmlAttribute("ForceManifestCommit")]
		public bool ForceManifestCommit { get; set; }

		// What EA's own builds used and the released tools ignore. Old scripts still pass them.

		[XmlIgnore]
		[Description("Accepted and ignored")]
		[OptionalCommandLineOption("oof")]
		public bool OldOutputFormat { get; set; }

		[XmlAttribute("residentBab")]
		[Description("Accepted and ignored")]
		[OptionalCommandLineOption("res,pers")]
		public bool Resident { get; set; }

		[XmlAttribute("streamHints")]
		[Description("Accepted and ignored")]
		[OptionalCommandLineOption("sh")]
		public bool StreamHints { get; set; }

		[XmlAttribute("monitorPaths")]
		[Description("Accepted and ignored")]
		[OptionalCommandLineOption("mp")]
		public string MonitorPaths { get; set; }
	}
}
