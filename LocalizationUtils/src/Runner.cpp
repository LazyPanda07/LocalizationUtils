#include "Runner.h"

#include "Commands/GenerateCommand.h"
#include "Commands/DebugBuildCommand.h"
#include "Commands/ReleaseBuildCommand.h"

void Runner::initCommands()
{
	commands[commands_names::generate_command] = std::make_unique<commands::GenerateCommand>(settings);
	commands[commands_names::debug_build_command] = std::make_unique<commands::DebugBuildCommand>(settings);
	commands[commands_names::release_build_command] = std::make_unique<commands::ReleaseBuildCommand>(settings);
}

Runner::Runner(const json::JsonParser& settings) :
	settings(settings)
{
	this->initCommands();
}

void Runner::run(std::string_view commandName) const
{
	commands.at(commandName)->run();
}
