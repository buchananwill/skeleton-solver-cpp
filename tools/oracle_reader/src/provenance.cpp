#include "provenance.h"

#include "record_reader.h"
#include "record_values.h"

#include <initializer_list>
#include <string_view>

namespace skeleton_solver_oracle::detail
{
void skip_words(record_reader& reader, std::initializer_list<std::string_view> named);

void read_provenance(record_reader& reader)
{
    reader.take("upstream");
    skip_words(reader, {"commit"});
    reader.take("runtime");
    expect_word(reader, "node");
    skip_words(reader, {"node version"});
    expect_word(reader, "v8");
    skip_words(reader, {"v8 version", "platform", "architecture"});
    reader.take("compiler");
    expect_word(reader, "typescript");
    skip_words(reader, {"typescript version", "options digest"});
}

void skip_words(record_reader& reader, std::initializer_list<std::string_view> named)
{
    for ([[maybe_unused]] auto const& name : named)
    {
        static_cast<void>(reader.read_word());
    }
}
}
