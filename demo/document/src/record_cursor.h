#pragma once

#include "input_failure.h"
#include "numbered_line.h"

#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace skeleton_solver_demo::detail
{
using record_index = skeleton_solver::strong_value<struct record_index_tag, std::size_t>;
using token_index = skeleton_solver::strong_value<struct token_index_tag, std::size_t>;

// A copy of the oracle reader's record_reader for the input records, as this library links core alone, whose invariant
// is that after the first fault every read gives an empty value and no record is next, so that a reader's loops end.
class record_cursor
{
public:
    explicit record_cursor(std::vector<numbered_line> records);

    [[nodiscard]] bool has_failed() const;
    [[nodiscard]] bool next_word_is(std::string_view word) const;
    void take(std::string_view kind, input_fault if_absent = input_fault::unexpected_record);
    [[nodiscard]] std::string_view read_word();
    void fail(input_fault fault);
    [[nodiscard]] std::optional<input_failure> finish();

private:
    void fail_at(input_fault fault, int line);
    [[nodiscard]] int get_line() const;
    void require_consumed();

    std::vector<numbered_line> records_;
    std::vector<std::string_view> tokens_; // of the record last taken
    record_index next_record_{};
    token_index next_token_{};
    std::optional<input_failure> failure_;
};
}
