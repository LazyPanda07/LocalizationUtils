#pragma once

#include "BuildCommand.h"

namespace commands
{
	class DebugBuildCommand : public BuildCommand
	{
	public:
		DebugBuildCommand(const json::JsonParser& settings);

		~DebugBuildCommand() = default;
	};
}
