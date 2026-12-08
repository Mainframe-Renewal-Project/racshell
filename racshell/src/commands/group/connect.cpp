#include "include/racshell/commands/group_connection_command.hpp"

int main(int argc, char *argv[])
{
    const std::vector<racshell::TraitArg> trait_args = {
        {"-o", "--owner", "base:owner", "owner of the group connection"},
        {"-s", "--special", "base:special", "grant group special authority", true},
    };

    const racshell::GroupConnectionCommandSpec spec = {
        .command_name = "connect",
        .operation = "alter",
        .userid_help = "RACF userid to connect",
        .group_help = "RACF group to connect the user to",
        .success_message = "connected to",
        .with_traits = true,
        .traits_help = "connection traits to set, e.g. base:special=true",
        .setup_extra_args = [trait_args](argparse::ArgumentParser &program)
        {
            racshell::register_trait_args(program, trait_args);
        },
        .validate_extra_args = [](const argparse::ArgumentParser &program, std::string &error_message)
        {
            if (const auto owner = program.present<std::string>("owner"); owner && owner->length() > 8)
            {
                error_message = "owner userid must not exceed 8 characters";
                return false;
            }
            return true;
        },
        .apply_extra_args = [trait_args](argparse::ArgumentParser &program, nlohmann::json &request)
        {
            racshell::apply_trait_args(program, request, trait_args);
        }};

    return racshell::run_group_connection_command(argc, argv, spec);
}
