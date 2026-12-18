#pragma once

#include "located.h"

#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle::detail
{
using record_index = skeleton_solver::strong_value<struct record_index_tag, std::size_t>;
using token_index = skeleton_solver::strong_value<struct token_index_tag, std::size_t>;

// Walks a file's records in order, and after the first fault every read gives an empty value and no record is next, so
// that a reader's loops end without testing each read.
class record_reader
{
public:
    explicit record_reader(read_result<std::vector<text_record>> records);

    [[nodiscard]] bool has_failed() const;
    [[nodiscard]] bool next_is(std::string_view kind) const;
    [[nodiscard]] bool next_word_is(std::string_view word) const;
    void take(std::string_view kind, read_fault if_absent = read_fault::unexpected_record);
    [[nodiscard]] std::string_view read_word();
    [[nodiscard]] std::string_view read_rest(); // every value left, as the one text they were
    [[nodiscard]] std::span<std::string_view const> read_remaining_words(); // until the next record is taken
    [[nodiscard]] source_line get_line() const;
    void fail(read_fault fault);
    void fail(read_fault fault, source_line at);
    [[nodiscard]] std::optional<read_failure> finish();

private:
    void require_consumed();

    std::vector<text_record> records_;
    std::vector<std::string_view> tokens_; // of the record last taken
    record_index next_record_{};
    token_index next_token_{};
    std::optional<read_failure> failure_;
};

template <typename Value>
[[nodiscard]] read_result<Value> finish_read(record_reader& reader, Value value)
{
    if (std::optional<read_failure> const failure = reader.finish())
    {
        return *failure;
    }
    return std::move(value);
}
}
