#pragma once

#include "input_failure.h"

#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace skeleton_solver_demo::detail
{
struct input_line
{
    int number{};          // from 1
    std::string_view text; // borrows the text it was read from
};

// A copy of the oracle reader's record_reader for the input records, as this library links core alone.
// Walks the input records in order. After the first fault every read gives an empty value and no record is next, so
// that a reader's loops end without testing each read; that agreement of the fault with the position is its invariant.
class record_cursor
{
public:
    explicit record_cursor(std::vector<input_line> records);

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

    std::vector<input_line> records_;
    std::vector<std::string_view> tokens_; // of the record last taken
    std::size_t next_record_{};
    std::size_t next_token_{};
    std::optional<input_failure> failure_;
};
}
