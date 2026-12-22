#include "record_cursor.h"

#include "input_failure.h"
#include "numbered_line.h"
#include "record_text.h"

#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace skeleton_solver_demo::detail
{
record_cursor::record_cursor(std::vector<numbered_line> records) : records_(std::move(records)) {}

bool record_cursor::has_failed() const
{
    return failure_.has_value();
}

bool record_cursor::next_word_is(std::string_view word) const
{
    return !has_failed() && next_token_.value < tokens_.size() && tokens_[next_token_.value] == word;
}

void record_cursor::take(std::string_view kind, input_fault if_absent)
{
    require_consumed();
    if (has_failed())
    {
        return;
    }
    bool const is_next =
        next_record_.value < records_.size() && get_first_word(records_[next_record_.value].text) == kind;
    if (!is_next)
    {
        constexpr int line_after_format = 2;
        int const after_last = records_.empty() ? line_after_format : records_.back().number + 1;
        int const at = next_record_.value < records_.size() ? records_[next_record_.value].number : after_last;
        fail_at(if_absent, at);
        return;
    }
    tokens_ = split_at(records_[next_record_.value].text, ' ');
    next_token_ = token_index{1};
    ++next_record_.value;
}

std::string_view record_cursor::read_word()
{
    if (has_failed())
    {
        return {};
    }
    if (next_token_.value >= tokens_.size())
    {
        fail(input_fault::wrong_value_count);
        return {};
    }
    std::string_view const found = tokens_[next_token_.value++];
    if (found.empty())
    {
        fail(input_fault::invalid_value);
    }
    return found;
}

void record_cursor::fail(input_fault fault)
{
    fail_at(fault, get_line());
}

std::optional<input_failure> record_cursor::finish()
{
    require_consumed();
    if (next_record_.value < records_.size())
    {
        fail_at(input_fault::unexpected_record, records_[next_record_.value].number);
    }
    return failure_;
}

void record_cursor::fail_at(input_fault fault, int line)
{
    if (!has_failed())
    {
        failure_ = input_failure{.fault = fault, .line = line};
    }
}

int record_cursor::get_line() const
{
    return next_record_.value == 0 ? 1 : records_[next_record_.value - 1].number;
}

void record_cursor::require_consumed()
{
    if (next_token_.value < tokens_.size())
    {
        fail(input_fault::wrong_value_count);
    }
}
}
