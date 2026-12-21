#pragma once

#include "corpus_path.h"
#include "source_failure_message.h"

#include <gtest/gtest.h>

#include <string>

namespace skeleton_solver_tests::detail
{
template <typename Read>
void check_unread_path(Read read)
{
    EXPECT_EQ(get_failure_message(read("no_such_case.case")), "no_such_case.case:0: unreadable_file");
}

// The index is a file that is read and is no case.
template <typename Read>
void check_other_format(Read read)
{
    std::string const path = make_corpus_path("index.txt");
    EXPECT_EQ(get_failure_message(read(path)), path + ":1: wrong_format");
}
}
