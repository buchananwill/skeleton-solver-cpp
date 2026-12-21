#include <fstream>
#include <ios>
#include <skeleton_solver_demo/text_file.h>
#include <string_view>

namespace skeleton_solver_demo
{
bool did_write_text(file_path const& path, std::string_view text)
{
    std::ofstream file{path.value, std::ios::binary};
    file << text;
    file.close();
    return !file.fail();
}
}
