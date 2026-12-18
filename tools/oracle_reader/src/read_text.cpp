#include <array>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <ios>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <string>
#include <system_error>

namespace skeleton_solver_oracle
{
read_result<std::string> read_text(std::string const& path)
{
    read_failure const unreadable{.fault = read_fault::unreadable_file, .line = 0};
    // Reading a directory as a stream can throw, and the reader is built without exceptions.
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error))
    {
        return unreadable;
    }
    std::ifstream file{path, std::ios::binary};
    if (!file)
    {
        return unreadable;
    }
    std::string text;
    std::array<char, 4096> chunk{};
    // Read through the stream, which records a failed read; reading its buffer directly records none.
    while (file)
    {
        file.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
        text.append(chunk.data(), static_cast<std::size_t>(file.gcount()));
    }
    if (file.bad())
    {
        return unreadable;
    }
    return text;
}
}
