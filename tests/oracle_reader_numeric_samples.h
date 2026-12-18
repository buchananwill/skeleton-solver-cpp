#pragma once

#include <string_view>

namespace skeleton_solver_tests::detail
{
inline constexpr std::string_view sample_numeric_index = "skeleton_numeric_index 1\n"
                                                         "upstream abc\n"
                                                         "runtime node 24.6.0 v8 13.6 win32 x64\n"
                                                         "compiler typescript 5.9.3 abc\n"
                                                         "files 2\n"
                                                         "file cross hostile 195\n"
                                                         "file constants unit_roundoff 1\n"
                                                         "end\n";

inline constexpr std::string_view sample_numeric_group = "skeleton_numeric 1\n"
                                                         "primitive cross\n"
                                                         "group boundary\n"
                                                         "vectors 2\n"
                                                         "vector 0 1 0 0 1 = 1\n"
                                                         "vector 1 = -\n"
                                                         "end\n";
}
