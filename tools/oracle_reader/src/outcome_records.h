#pragma once

#include "record_reader.h"
#include "result_records.h"

#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/strong_value.h>

#include <skeleton_solver_oracle/read_fault.h>
#include <string_view>
#include <type_traits>
#include <variant>

namespace skeleton_solver_oracle
{
struct case_input;
}

namespace skeleton_solver_oracle::detail
{
using outcome_kind = skeleton_solver::strong_value<struct outcome_kind_tag, std::string_view>;
using success_word = skeleton_solver::strong_value<struct success_word_tag, std::string_view>;

// The record that states an outcome, and the word it spells success with.
struct outcome_words
{
    outcome_kind record;
    success_word succeeded;
};

// The record of an outcome: `refused` and its refusal, or the success word and what `read` gives.
template <typename Read>
[[nodiscard]] auto read_unless_refused(record_reader& reader, case_input const& input, outcome_words words, Read read)
    -> std::variant<std::invoke_result_t<Read&, record_reader&, case_input const&>, skeleton_solver::input_refusal>
{
    reader.take(words.record.value);
    std::string_view const word = reader.read_word();
    if (word == "refused")
    {
        return read_refusal(reader, input);
    }
    if (word != words.succeeded.value)
    {
        reader.fail(read_fault::invalid_value);
    }
    return read(reader, input);
}
}
