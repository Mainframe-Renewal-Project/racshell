#include "racshell/output_formatter.hpp"

#include <algorithm>

namespace
{

    template <typename JsonType>
    void add_if_present(JsonType &output,
                        const nlohmann::json &value,
                        const char *key)
    {
        if (!value.is_null() && !value.empty())
        {
            output[key] = value;
        }
    }

    inline void add_access_list_to_json(nlohmann::json &output, const std::vector<AccessEntry> &access_list)
    {
        if (!access_list.empty())
        {
            nlohmann::json access_array = nlohmann::json::array();
            for (const auto &entry : access_list)
            {
                access_array.push_back({{"access_type", entry.access_type}, {"access_id", entry.access_id}});
            }
            output["access_list"] = access_array;
        }
    }


}
std::string JsonFormatter::format(const RrsfData &rrsf)
{
    return rrsf.profile.dump(2);
}

std::string JsonFormatter::format(const RacfOptionsData &options)
{
    return options.profile.dump(2);
}

std::string JsonFormatter::format(const UserData &user)
{
    nlohmann::ordered_json output;

    output["userid"] = user.userid;
    output["name"] = user.name;
    output["installation_data"] = user.installation_data;
    output["owner"] = user.owner;
    output["default_group"] = user.default_group;
    output["created_date"] = user.created_date;
    output["last_access_date"] = user.last_access_date;
    output["last_access_time"] = user.last_access_time;
    output["revoke_date"] = user.revoke_date;
    output["protected"] = user.protected_user;
    output["restrict_global_access_checking"] = user.restrict_global_access_checking;
    output["special"] = user.special;
    output["operations"] = user.operations;
    output["auditor"] = user.auditor;
    output["read_only_auditor"] = user.read_only_auditor;
    output["revoked"] = user.revoked;
    if (user.contained.has_value())
    {
        output["contained"] = *user.contained;
    }
    output["password_expired"] = user.password_expired;
    output["has_passphrase"] = user.has_passphrase;
    output["has_password"] = user.has_password;
    output["mfa_active"] = user.mfa_active;
    if (user.passphrase_change_date.has_value())
    {
        output["passphrase_change_date"] = *user.passphrase_change_date;
    }
    if (user.passphrase_change_interval.has_value())
    {
        output["passphrase_change_interval"] = *user.passphrase_change_interval;
    }
    if (user.password_change_date.has_value())
    {
        output["password_change_date"] = *user.password_change_date;
    }
    if (user.password_change_interval.has_value())
    {
        output["password_change_interval"] = *user.password_change_interval;
    }

    if (!user.groups.empty())
    {
        output["groups"] = user.groups;
    }

    add_if_present(output, user.tso, "tso");
    add_if_present(output, user.omvs, "omvs");
    add_if_present(output, user.kerberos, "kerberos");
    add_if_present(output, user.cics, "cics");
    add_if_present(output, user.csdata, "csdata");

    return output.dump(2);
}

std::string JsonFormatter::format(const GroupData &group)
{ // TODO: check this through
    nlohmann::json output;

    output["groupid"] = group.groupid;
    output["owner"] = group.owner;
    output["created_date"] = group.created_date;
    output["superior_group"] = group.superior_group;
    output["universal"] = group.universal;
    output["terminal_universal_access"] = group.terminal_universal_access;
    output["installation_data"] = group.installation_data;

    if (!group.connected_users.empty())
    {
        nlohmann::json users = nlohmann::json::array();
        for (const auto &u : group.connected_users)
        {
            users.push_back({{"userid", u.userid}, {"authority", u.authority}});
        }
        output["connected_users"] = users;
    }

    add_if_present(output, group.csdata, "csdata");

    if (group.all_segments || !group.requested_segments.empty())
    {
        for (const auto &segment : group.profile.items())
        {
            if (segment.key() == "base" || segment.key() == "csdata" ||
                segment.value().is_null() || segment.value().empty())
            {
                continue;
            }
            if (!group.all_segments &&
                std::find(group.requested_segments.begin(), group.requested_segments.end(), segment.key()) == group.requested_segments.end())
            {
                continue;
            }

            output[segment.key()] = segment.value();
        }
    }

    return output.dump(2);
}

std::string JsonFormatter::format(const DatasetData &dataset)
{
    nlohmann::json output;

    output["dataset"] = dataset.dataset;
    output["owner"] = dataset.owner;
    output["uacc"] = dataset.uacc;
    output["audited"] = dataset.audited;
    output["access_count"] = dataset.access_count;

    add_if_present(output, dataset.csdata, "csdata");

    if (dataset.all_segments || !dataset.requested_segments.empty())
    {
        for (const auto &segment : dataset.profile.items())
        {
            if (segment.key() == "base" || segment.key() == "csdata" ||
                segment.value().is_null() || segment.value().empty())
            {
                continue;
            }
            if (!dataset.all_segments &&
                std::find(dataset.requested_segments.begin(), dataset.requested_segments.end(), segment.key()) == dataset.requested_segments.end())
            {
                continue;
            }

            output[segment.key()] = segment.value();
        }
    }

    add_access_list_to_json(output, dataset.access_list);

    return output.dump(2);
}

std::string JsonFormatter::format(const ResourceData &resource)
{
    nlohmann::json output;

    output["resource"] = resource.resource;
    output["class"] = resource.resource_class;
    output["owner"] = resource.owner;
    output["universal_access"] = resource.uacc;

    add_if_present(output, resource.csdata, "csdata");

    if (resource.all_segments || !resource.requested_segments.empty())
    {
        for (const auto &segment : resource.profile.items())
        {
            if (segment.key() == "base" || segment.key() == "csdata" ||
                segment.value().is_null() || segment.value().empty())
            {
                continue;
            }
            if (!resource.all_segments &&
                std::find(resource.requested_segments.begin(), resource.requested_segments.end(), segment.key()) == resource.requested_segments.end())
            {
                continue;
            }

            output[segment.key()] = segment.value();
        }
    }

    add_access_list_to_json(output, resource.access_list);

    return output.dump(2);
}

std::string JsonFormatter::format(const GroupComparisonData &comparison)
{
        if (comparison.raw_json_output)
        {
            nlohmann::json output = {
                {"left_group", comparison.left.groupid},
                {"right_group", comparison.right.groupid}};

            if (!comparison.left.response_json.is_null() && !comparison.left.response_json.empty())
            {
                output["left_response"] = comparison.left.response_json;
            }
            else
            {
                output["left_response_raw"] = comparison.left.raw_response_json;
            }

            if (!comparison.right.response_json.is_null() && !comparison.right.response_json.empty())
            {
                output["right_response"] = comparison.right.response_json;
            }
            else
            {
                output["right_response_raw"] = comparison.right.raw_response_json;
            }

            return output.dump(2);
        }

        const nlohmann::json output = {
            {"left_group", comparison.left.groupid},
            {"right_group", comparison.right.groupid},
            {"identical", comparison.identical},
            {"differences", comparison.differences}};
        return output.dump(2);
}

std::string JsonFormatter::format(const UserComparisonData &comparison)
{
        if (comparison.raw_json_output)
        {
            nlohmann::json output = {
                {"left_user", comparison.left.userid},
                {"right_user", comparison.right.userid}};

            if (!comparison.left.response_json.is_null() && !comparison.left.response_json.empty())
            {
                output["left_response"] = comparison.left.response_json;
            }
            else
            {
                output["left_response_raw"] = comparison.left.raw_response_json;
            }

            if (!comparison.right.response_json.is_null() && !comparison.right.response_json.empty())
            {
                output["right_response"] = comparison.right.response_json;
            }
            else
            {
                output["right_response_raw"] = comparison.right.raw_response_json;
            }

            return output.dump(2);
        }

        const nlohmann::json output = {
            {"left_user", comparison.left.userid},
            {"right_user", comparison.right.userid},
            {"identical", comparison.identical},
            {"differences", comparison.differences}};
        return output.dump(2);
}
