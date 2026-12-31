using System.Collections.Generic;

namespace EALABuild
{
	// What a build script implements. The members with a body are new, a script can do without them.
	public interface EALABuildScript
	{
		void initialize();

		void onStepSuccess(int stepId);

		void onStepFailure(int stepId);

		// Called instead of the two above when the user has stopped the build
		void onBuildStopped()
		{
		}

		void buildMod(string modName, Dictionary<string, object> GUIResults);

		bool shouldExecuteStep(int stepId);

		List<GUIElementData> GetModBuildGUIData();

		void buildMap(string mapName, Dictionary<string, object> GUIResults)
		{
		}

		// The options of a map build, or null if the script builds no maps
		List<GUIElementData> GetMapBuildGUIData()
		{
			return null;
		}
	}
}
