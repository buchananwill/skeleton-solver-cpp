#include "planted_text.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <string>
#include <string_view>

namespace skeleton_solver_tests::detail
{
std::optional<std::string> replace_lines(std::string_view text, replaced_lines from, replacing_text to)
{
    std::string framed{"\n"};
    framed.append(text);
    std::string wanted{"\n"};
    wanted.append(from.value).append("\n");
    std::size_t const at = framed.find(wanted);
    bool const occurs_once = at != std::string::npos && framed.find(wanted, at + 1) == std::string::npos;
    if (!occurs_once)
    {
        return std::nullopt;
    }
    std::string replacement{"\n"};
    replacement.append(to.value);
    if (!to.value.empty())
    {
        replacement.append("\n");
    }
    framed.replace(at, wanted.size(), replacement);
    return framed.substr(1);
}

testing::AssertionResult has_fault(std::optional<skeleton_solver_oracle::read_failure> found,
                                   skeleton_solver_oracle::read_fault fault, int line)
{
    if (!found)
    {
        return testing::AssertionFailure() << "the text was read";
    }
    bool const is_expected = found->fault == fault && found->line == line;
    if (is_expected)
    {
        return testing::AssertionSuccess();
    }
    return testing::AssertionFailure() << skeleton_solver_oracle::spell(found->fault) << " at line " << found->line
                                       << ", not " << skeleton_solver_oracle::spell(fault) << " at line " << line;
}
}
