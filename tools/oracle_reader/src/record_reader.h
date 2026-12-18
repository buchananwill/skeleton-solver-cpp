#pragma once

#include <skeleton_solver/strong_value.h>

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_oracle::detail
{
using source_line = skeleton_solver::strong_value<struct source_line_tag, int>;

// A value with the line it was read from, for a check that can only be made later.
template <typename Value>
struct located
{
    Value value{};
    source_line line{};
};

template <typename Value>
[[nodiscard]] std::vector<Value> values_of(std::vector<located<Value>> records)
{
    std::vector<Value> values;
    for (auto& each : records)
    {
        values.push_back(std::move(each.value));
    }
    return values;
}

// Walks a file's records in order. The first fault sticks: after it every read gives an empty value and no record is
// next, so that a reader's loops end and it need not test each read.
class record_reader
{
public:
    explicit record_reader(read_result<std::vector<text_record>> records);

    [[nodiscard]] bool has_failed() const;
    [[nodiscard]] bool next_is(std::string_view kind) const;
    [[nodiscard]] bool next_word_is(std::string_view word) const;
    void take(std::string_view kind, read_fault if_absent = read_fault::unexpected_record);
    [[nodiscard]] std::string_view word();
    [[nodiscard]] std::string_view rest(); // every value left, as the one text they were
    [[nodiscard]] source_line line() const;
    void fail(read_fault fault);
    void fail(read_fault fault, source_line at);
    [[nodiscard]] std::optional<read_failure> finish();

private:
    void require_consumed();

    std::vector<text_record> records_;
    std::vector<std::string_view> tokens_; // of the record last taken
    std::size_t next_record_{};
    std::size_t next_token_{};
    std::optional<read_failure> failure_;
};

template <typename Value>
[[nodiscard]] read_result<Value> finish_read(record_reader& reader, Value value)
{
    if (auto const failure = reader.finish())
    {
        return *failure;
    }
    return std::move(value);
}
}
