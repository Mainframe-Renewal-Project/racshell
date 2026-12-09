#include "include/racshell/commands/add_entity_command.hpp"

int main(int argc, char *argv[])
{
    const std::vector<racshell::TraitArg> trait_args = {
        {"-n", "--name",           "base:name",           "full name of the user"},
        {"", "--special", "base:special", "grant the user SPECIAL attribute", true},
        {"", "--read-only-auditor", "base:read_only_auditor", "grant the user READONLY attribute", true},
        {"", "--auditor", "base:auditor", "grant the user AUDITOR attribute", true},
        {"", "--operations", "base:operations", "grant the user OPERATIONS attribute", true},
        {"", "--never-contain", "base:never_contain", "prevent the user from being contained", true},
        {"", "--restricted", "base:restrict_global_access_checking", "restrict global access checking for the user", true},
        {"-g", "--default-group", "base:default_group", "default RACF group for the user"},
        {"-o", "--owner",          "base:owner",          "owner of the user"},
        {"", "--omvs-uid",       "omvs:uid",            "z/OS Unix user ID (UID) for the user"},
        {"-h", "--omvs-home-dir",  "omvs:home_directory", "z/OS Unix home directory for the user"},
        {"", "--shell", "omvs:default_shell", "z/OS Unix default shell for the user"},
        {"", "--installation-data", "base:installation_data", "installation data for the user"},
        {"", "--account-number", "tso:account_number", "TSO account number for the user"},
        {"", "--default-command", "tso:logon_command", "default TSO command for the user"},
        {"", "--logon-procedure", "tso:logon_procedure", "TSO logon procedure for the user"},
        {"", "--password", "base:password", "password for the user"},
        {"", "--phrase", "base:passphrase", "passphrase for the user"},
        {"-G", "--omvs-auto-uid",  "omvs:auto_uid",       "automatically assign a z/OS Unix UID to the user", true},
    };

    const racshell::AddEntityCommandSpec spec = {
        .command_name = "adduser",
        .admin_type = "user",
        .entity_argument = "userid",
        .entity_help = "RACF userid to create",
        .entity_validation_error = "Invalid input, must be a valid RACF userid",
        .traits_help = "traits to set, e.g. base:name='John Doe' omvs:uid=24 omvs:home_directory=/home/USER",
        .success_label = "User",
        .setup_extra_args = [trait_args](argparse::ArgumentParser &program)
        {
            racshell::register_trait_args(program, trait_args);
            program.add_argument("--region-size")
                .help("default TSO region size (maximum 8 digits)");
        },
        .validate_extra_args = [](const argparse::ArgumentParser &program, std::string &error_message)
        {
            if (const auto name = program.present<std::string>("name"); name && name->length() > 20)
            {
                error_message = "user name must not exceed 20 characters";
                return false;
            }
            if (const auto owner = program.present<std::string>("owner"); owner && owner->length() > 8)
            {
                error_message = "owner userid must not exceed 8 characters";
                return false;
            }
            if (const auto home_directory = program.present<std::string>("omvs-home-dir"); home_directory && home_directory->length() > 32)
            {
                error_message = "z/OS Unix home directory must not exceed 32 characters";
                return false;
            }
            if (const auto shell = program.present<std::string>("shell"); shell && shell->length() > 32)
            {
                error_message = "z/OS Unix shell path must not exceed 32 characters";
                return false;
            }
            if (const auto default_group = program.present<std::string>("default-group"); default_group && default_group->length() > 8)
            {
                error_message = "default group must not exceed 8 characters";
                return false;
            }
            if (const auto logon_procedure = program.present<std::string>("logon-procedure"); logon_procedure && logon_procedure->length() > 8)
            {
                error_message = "TSO logon procedure must not exceed 8 characters";
                return false;
            }
            if (const auto phrase = program.present<std::string>("phrase"); phrase && phrase->length() > 100)
            {
                error_message = "passphrase must not exceed 100 characters";
                return false;
            }

            const auto region_size = program.present<std::string>("region-size");
            if (!region_size)
            {
                return true;
            }
            if (region_size->empty() || region_size->length() > 8)
            {
                error_message = "default TSO region size must contain 1 to 8 digits";
                return false;
            }
            for (const char digit : *region_size)
            {
                if (digit < '0' || digit > '9')
                {
                    error_message = "default TSO region size must contain 1 to 8 digits";
                    return false;
                }
            }
            return true;
        },
        .apply_extra_args = [trait_args](argparse::ArgumentParser &program, nlohmann::json &request)
        {
            racshell::apply_trait_args(program, request, trait_args);
            if (const auto region_size = program.present<std::string>("region-size"))
            {
                unsigned int numeric_region_size = 0;
                for (const char digit : *region_size)
                {
                    numeric_region_size = numeric_region_size * 10 + static_cast<unsigned int>(digit - '0');
                }
                request["traits"]["tso:default_region_size"] = numeric_region_size;
            }
        }};

    return racshell::run_add_entity_command(argc, argv, spec);
}
