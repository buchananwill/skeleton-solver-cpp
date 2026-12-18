#include "record_reader.h"

#include "first_word.h"

#include <cstddef>
#include <numeric>
#include <optional>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
#include <span>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace skeleton_solver_oracle::detail
{
record_reader::record_reader(read_result<std::vector<text_record>> records)
{
    if (std::holds_alternative<read_failure>(records))
    {
        failure_ = std::get<read_failure>(records);
        return;
    }
    records_ = std::get<std::vector<text_record>>(std::move(records));
}

bool record_reader::has_failed() const
{
    return failure_.has_value();
}

bool record_reader::next_is(std::string_view kind) const
{
    return !has_failed() && next_record_.value < records_.size()
           && get_first_word(records_[next_record_.value].text) == kind;
}

bool record_reader::next_word_is(std::string_view word) const
{
    return !has_failed() && next_token_.value < tokens_.size() && tokens_[next_token_.value] == word;
}

void record_reader::take(std::string_view kind, read_fault if_absent)
{
    require_consumed();
    if (has_failed())
    {
        return;
    }
    if (!next_is(kind))
    {
        constexpr int line_after_format = 2;
        int const after_last = records_.empty() ? line_after_format : records_.back().line + 1;
        int const at = next_record_.value < records_.size() ? records_[next_record_.value].line : after_last;
        fail(if_absent, source_line{at});
        return;
    }
    tokens_ = split_tokens(records_[next_record_.value].text);
    next_token_ = token_index{1};
    ++next_record_.value;
}

std::string_view record_reader::read_word()
{
    if (has_failed())
    {
        return {};
    }
    if (next_token_.value >= tokens_.size())
    {
        fail(read_fault::wrong_value_count);
        return {};
    }
    std::string_view const found = tokens_[next_token_.value++];
    if (found.empty())
    {
        fail(read_fault::invalid_value);
    }
    return found;
}

std::string_view record_reader::read_rest()
{
    token_index const first = next_token_;
    static_cast<void>(read_word());
    if (has_failed())
    {
        return {};
    }
    // split_tokens drops one separator after each token, which gives the offset of the first one left.
    std::size_t const offset =
        std::accumulate(tokens_.begin(), tokens_.begin() + static_cast<std::ptrdiff_t>(first.value), std::size_t{0},
                        [](std::size_t sum, std::string_view token) { return sum + token.size() + 1; });
    next_token_ = token_index{tokens_.size()};
    return records_[next_record_.value - 1].text.substr(offset);
}

std::span<std::string_view const> record_reader::read_remaining_words()
{
    if (has_failed())
    {
        return {};
    }
    std::span<std::string_view const> const left = std::span{tokens_}.subspan(next_token_.value);
    next_token_ = token_index{tokens_.size()};
    return left;
}

source_line record_reader::get_line() const
{
    return source_line{next_record_.value == 0 ? 1 : records_[next_record_.value - 1].line};
}

void record_reader::fail(read_fault fault)
{
    fail(fault, get_line());
}

void record_reader::fail(read_fault fault, source_line at)
{
    if (!has_failed())
    {
        failure_ = read_failure{.fault = fault, .line = at.value};
    }
}

std::optional<read_failure> record_reader::finish()
{
    require_consumed();
    if (next_record_.value < records_.size())
    {
        fail(read_fault::unexpected_record, source_line{records_[next_record_.value].line});
    }
    return failure_;
}

void record_reader::require_consumed()
{
    if (next_token_.value < tokens_.size())
    {
        fail(read_fault::wrong_value_count);
    }
}
}
