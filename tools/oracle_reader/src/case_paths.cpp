#include "case_paths.h"

#include <string>

namespace skeleton_solver_oracle::detail
{
std::string join_case_id(case_group group, case_leaf name)
{
    std::string id{group.value};
    id.append("_").append(name.value);
    return id;
}

std::string join_case_path(path_directory directory, case_group group, case_leaf name, path_extension extension)
{
    std::string path{directory.value};
    path.append("/").append(group.value).append("/").append(name.value).append(extension.value);
    return path;
}
}
