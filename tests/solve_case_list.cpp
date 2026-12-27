#include "solve_case_list.h"

#include "corpus_read.h"
#include "expect_read.h"

#include <algorithm>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/index_entry.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/solve_index.h>
#include <string>
#include <string_view>
#include <vector>

namespace skeleton_solver_tests::detail
{
void add_corpus_cases(std::vector<listed_case>& listed);
void add_family_cases(std::vector<listed_case>& listed);
[[nodiscard]] case_shape find_corpus_shape(skeleton_solver_oracle::suite_name const& suite);
[[nodiscard]] case_shape find_family_shape(skeleton_solver_oracle::solve_family_name const& family);
[[nodiscard]] index_mark find_corpus_mark(skeleton_solver_oracle::case_roster roster);
[[nodiscard]] std::string find_case_feature(listed_case const& listed);

std::vector<listed_case> list_solve_cases()
{
    std::vector<listed_case> listed;
    add_corpus_cases(listed);
    add_family_cases(listed);
    return listed;
}

skeleton_solver_oracle::read_result<skeleton_solver_oracle::case_record>
read_listed_case_result(listed_case const& listed)
{
    return read_parsed_result(listed.record.value, skeleton_solver_oracle::read_case);
}

std::optional<skeleton_solver_oracle::case_record> read_listed_case(listed_case const& listed)
{
    return expect_read(read_listed_case_result(listed));
}

std::optional<listed_case> find_listed_case(std::vector<listed_case> const& listed, std::string_view id)
{
    auto const found = std::ranges::find_if(listed, [id](listed_case const& each) { return each.id.value == id; });
    return found == listed.end() ? std::nullopt : std::optional{*found};
}

bool is_holed(case_shape shape)
{
    switch (shape)
    {
    case case_shape::single_loop:
    case case_shape::unwound:
        return false;
    case case_shape::holed_roster:
    case case_shape::holed_sweep:
    case case_shape::holed_family:
        return true;
    }
    return false;
}

std::string make_suite_name(std::string_view suite, listed_case const& listed)
{
    return "skeleton." + std::string{suite} + "_" + find_case_feature(listed);
}

std::string make_row_name(std::string_view suite, listed_case const& listed)
{
    std::string_view const origin = listed.origin == case_origin::corpus ? "corpus" : "family";
    return make_suite_name(suite, listed) + "." + std::string{origin} + "." + listed.id.value;
}

void add_corpus_cases(std::vector<listed_case>& listed)
{
    for (skeleton_solver_oracle::index_entry const& entry : read_committed_index())
    {
        listed.push_back({.id = solve_case_id{skeleton_solver_oracle::make_case_id(entry)},
                          .name = entry.name,
                          .origin = case_origin::corpus,
                          .shape = find_corpus_shape(entry.suite),
                          .mark = find_corpus_mark(entry.roster),
                          .record = case_file_path{skeleton_solver_oracle::make_case_path(entry)},
                          .trace = trace_file_path{skeleton_solver_oracle::make_trace_path(entry)}});
    }
}

void add_family_cases(std::vector<listed_case>& listed)
{
    std::optional<std::vector<skeleton_solver_oracle::solve_case_entry>> const entries =
        read_parsed("solve/index.txt", skeleton_solver_oracle::read_solve_index);
    if (!entries)
    {
        return;
    }
    for (skeleton_solver_oracle::solve_case_entry const& entry : *entries)
    {
        listed.push_back(make_family_case(entry));
    }
}

listed_case make_family_case(skeleton_solver_oracle::solve_case_entry const& entry)
{
    return {.id = solve_case_id{entry.family.value + "_" + entry.name.value},
            .name = entry.name,
            .origin = case_origin::family,
            .shape = find_family_shape(entry.family),
            .mark = entry.deviation ? index_mark::marked : index_mark::none,
            .deviation = entry.deviation,
            .record = case_file_path{skeleton_solver_oracle::make_solve_case_path(entry)},
            .trace = trace_file_path{skeleton_solver_oracle::make_solve_trace_path(entry)}};
}

std::string find_case_feature(listed_case const& listed)
{
    std::string_view const name = listed.name.value;
    // The id is `<group>_<name>`, the group being the corpus's suite or the family.
    std::string_view const group =
        std::string_view{listed.id.value}.substr(0, listed.id.value.size() - name.size() - 1);
    if (group == "sweep_offedge" || group == "sweep_alongedge")
    {
        // The seed ends the name, and each seed holds every shape and size.
        return std::string{group.substr(std::string_view{"sweep_"}.size())} + std::string{name.substr(name.rfind('_'))};
    }
    if (group == "sweep_fine")
    {
        // The translation ends the name, after the shape.
        return "sweep_" + std::string{name.substr(0, name.rfind('_'))};
    }
    bool const is_listed_shape = group == "single" || group == "weighted" || group == "holed" || group == "exhibits"
                                 || group == "branches" || group == "sort" || group == "unwound";
    return std::string{is_listed_shape ? std::string_view{"roster"} : group};
}

case_shape find_corpus_shape(skeleton_solver_oracle::suite_name const& suite)
{
    if (suite.value == "holed")
    {
        return case_shape::holed_roster;
    }
    return suite.value == "sweep_holed" ? case_shape::holed_sweep : case_shape::single_loop;
}

case_shape find_family_shape(skeleton_solver_oracle::solve_family_name const& family)
{
    if (family.value == "unwound")
    {
        return case_shape::unwound;
    }
    bool const is_holed_family =
        family.value == "holed_exhibits" || family.value == "holed_specimens" || family.value == "holed_branches";
    return is_holed_family ? case_shape::holed_family : case_shape::single_loop;
}

index_mark find_corpus_mark(skeleton_solver_oracle::case_roster roster)
{
    return roster == skeleton_solver_oracle::case_roster::known_defect ? index_mark::marked : index_mark::none;
}
}
