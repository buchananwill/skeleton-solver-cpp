#include "record_reader.h"

#include <cstddef>
#include <optional>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/text_record.h>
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
    return !has_failed() && next_record_ < records_.size()
           && records_[next_record_].text.substr(0, records_[next_record_].text.find(' ')) == kind;
}

bool record_reader::next_word_is(std::string_view word) const
{
    return !has_failed() && next_token_ < tokens_.size() && tokens_[next_token_] == word;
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
        int const after_last = records_.empty() ? 2 : records_.back().line + 1;
        int const at = next_record_ < records_.size() ? records_[next_record_].line : after_last;
        fail(if_absent, source_line{at});
        return;
    }
    tokens_ = split_tokens(records_[next_record_].text);
    next_token_ = 1;
    ++next_record_;
}

std::string_view record_reader::word()
{
    if (has_failed())
    {
        return {};
    }
    if (next_token_ >= tokens_.size())
    {
        fail(read_fault::wrong_value_count);
        return {};
    }
    std::string_view const found = tokens_[next_token_++];
    if (found.empty())
    {
        fail(read_fault::invalid_value);
    }
    return found;
}

std::string_view record_reader::rest()
{
    std::string_view const first = word();
    if (has_failed())
    {
        return {};
    }
    std::string_view const record = records_[next_record_ - 1].text;
    next_token_ = tokens_.size();
    return record.substr(static_cast<std::size_t>(first.data() - record.data()));
}

source_line record_reader::line() const
{
    return source_line{next_record_ == 0 ? 1 : records_[next_record_ - 1].line};
}

void record_reader::fail(read_fault fault)
{
    fail(fault, line());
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
    if (next_record_ < records_.size())
    {
        fail(read_fault::unexpected_record, source_line{records_[next_record_].line});
    }
    return failure_;
}

void record_reader::require_consumed()
{
    if (next_token_ < tokens_.size())
    {
        fail(read_fault::wrong_value_count);
    }
}
}
