#include "case_solve.h"
#include "double_bytes.h"
#include "package_bits/package_input.h"
#include "package_bits/refusal_inputs.h"
#include "solve_outcome_bits.h"
#include "suites.h"
#include "test_registry.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/input_refusal.h>
#include <skeleton_solver/solve_skeleton_stepped.h>
#include <skeleton_solver/stepped_solve_result.h>
#include <skeleton_solver/vector2.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <iterator>
#include <limits>
#include <optional>
#include <skeleton_solver_oracle/case_record.h>
#include <skeleton_solver_oracle/read_fault.h>
#include <skeleton_solver_oracle/read_result.h>
#include <skeleton_solver_oracle/read_text.h>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace skeleton_solver_tests
{
namespace detail
{
struct input_fault_row
{
    std::string_view name;
    std::string_view text;
    skeleton_solver_oracle::read_fault fault{};
};

// An outline with weights, a hole without, a perceptual floor and no noise floor, taken as given.
inline constexpr std::string_view sample_input_text = "skeleton_solver_package_input 1\n"
                                                      "loops 2\n"
                                                      "loop 3 3\n"
                                                      "vertex 0000000000000000 0000000000000000\n"
                                                      "vertex 000000000000f03f 0000000000000000\n"
                                                      "vertex 0000000000000000 000000000000f03f\n"
                                                      "weight 000000000000f03f\n"
                                                      "weight 0000000000000040\n"
                                                      "weight 000000000000f03f\n"
                                                      "loop 3 0\n"
                                                      "vertex 000000000000e03f 000000000000e03f\n"
                                                      "vertex 000000000000f0bf 0000000000000080\n"
                                                      "vertex 0000000000000040 000000000000e03f\n"
                                                      "perceptual_floor 000000000000e03f\n"
                                                      "noise_floor -\n"
                                                      "winding as_given\n"
                                                      "end\n";

[[nodiscard]] skeleton_solver_oracle::case_input make_sample_input();
[[nodiscard]] std::uint64_t get_bits(double value);
void expect_same_loop(skeleton_solver_oracle::case_loop const& actual,
                      skeleton_solver_oracle::case_loop const& expected);
[[nodiscard]] std::vector<std::uint64_t> list_vertex_bits(std::span<skeleton_solver::vector2 const> vertices);
// The bits of each weight, none where there are none.
[[nodiscard]] std::vector<std::uint64_t> list_weight_bits(std::optional<std::vector<double>> const& weights);
void add_byte_digit_tests();
void add_input_tests();
void add_input_fault_tests();
void add_refusal_input_tests();
}

void add_package_bits_tests()
{
    detail::add_byte_digit_tests();
    detail::add_input_tests();
    detail::add_input_fault_tests();
    detail::add_refusal_input_tests();
    add_test("skeleton.package_bits.outcome_bits.number_as_bytes", [] {
        std::array const outline{skeleton_solver::vector2{.x = 0, .y = 0}, skeleton_solver::vector2{.x = 2, .y = 4},
                                 skeleton_solver::vector2{.x = 4, .y = 0}};
        std::vector<std::string> const entries = list_outcome_bits(skeleton_solver::solve_skeleton_stepped(outline));
        EXPECT_NE(std::ranges::find(entries, "node x bits 0000000000000040"), entries.end());
        EXPECT_NE(std::ranges::find(entries, "node y bits 0000000000001040"), entries.end());
    });
}

namespace detail
{
void add_byte_digit_tests()
{
    add_test("skeleton.package_bits.byte_digits.little_endian", [] {
        EXPECT_EQ(make_byte_digits(-1.0), "000000000000f0bf");
        EXPECT_EQ(make_byte_digits(0.1), "9a9999999999b93f");
        EXPECT_EQ(make_byte_digits(-0.0), "0000000000000080");
    });
    add_test("skeleton.package_bits.byte_digits.round_trip", [] {
        auto const payload_nan =
            std::bit_cast<double>(std::bit_cast<std::uint64_t>(std::numeric_limits<double>::quiet_NaN()) + 1);
        std::array const values{0.0,
                                -0.0,
                                std::numeric_limits<double>::denorm_min(),
                                (std::numeric_limits<double>::max)(),
                                -std::numeric_limits<double>::infinity(),
                                payload_nan};
        for (double const value : values)
        {
            std::optional<double> const read = read_byte_digits(make_byte_digits(value));
            ASSERT_TRUE(read.has_value()) << make_byte_digits(value);
            EXPECT_EQ(get_bits(*read), get_bits(value)) << make_byte_digits(value);
        }
    });
    add_test("skeleton.package_bits.byte_digits.refused", [] {
        EXPECT_FALSE(read_byte_digits("000000000000F0BF").has_value());
        EXPECT_FALSE(read_byte_digits("000000000000f0b").has_value());
        EXPECT_FALSE(read_byte_digits("000000000000f0bf0").has_value());
        EXPECT_FALSE(read_byte_digits("000000000000f0bg").has_value());
        EXPECT_FALSE(read_byte_digits("").has_value());
    });
}

void add_input_tests()
{
    add_test("skeleton.package_bits.input.written",
             [] { EXPECT_EQ(make_package_input_text(make_sample_input()), sample_input_text); });
    add_test("skeleton.package_bits.input.read", [] {
        skeleton_solver_oracle::read_result<skeleton_solver_oracle::case_input> const read =
            read_package_input(sample_input_text);
        ASSERT_TRUE(std::holds_alternative<skeleton_solver_oracle::case_input>(read));
        auto const& actual = std::get<skeleton_solver_oracle::case_input>(read);
        skeleton_solver_oracle::case_input const expected = make_sample_input();
        ASSERT_EQ(actual.loops.size(), expected.loops.size());
        expect_same_loop(actual.loops[0], expected.loops[0]);
        expect_same_loop(actual.loops[1], expected.loops[1]);
        ASSERT_TRUE(actual.perceptual_floor.has_value());
        EXPECT_EQ(get_bits(actual.perceptual_floor->value), get_bits(0.5));
        EXPECT_FALSE(actual.noise_floor.has_value());
        EXPECT_EQ(actual.winding, skeleton_solver::winding_policy::as_given);
    });
    add_test("skeleton.package_bits.input.absent_winding_is_default", [] {
        skeleton_solver_oracle::read_result<skeleton_solver_oracle::case_input> const read =
            read_package_input("skeleton_solver_package_input 1\nloops 1\nloop 0 0\nperceptual_floor -\n"
                               "noise_floor -\nwinding -\nend\n");
        ASSERT_TRUE(std::holds_alternative<skeleton_solver_oracle::case_input>(read));
        EXPECT_EQ(std::get<skeleton_solver_oracle::case_input>(read).winding,
                  skeleton_solver::winding_policy::normalise);
    });
}

void add_input_fault_tests()
{
    using skeleton_solver_oracle::read_fault;
    std::array const rows{
        input_fault_row{.name = "format",
                        .text = "skeleton_solver_package_input 2\nloops 1\nloop 0 0\nperceptual_floor -\n"
                                "noise_floor -\nwinding -\nend\n",
                        .fault = read_fault::wrong_format},
        input_fault_row{.name = "no_end",
                        .text = "skeleton_solver_package_input 1\nloops 1\nloop 0 0\nperceptual_floor -\n"
                                "noise_floor -\nwinding -\n",
                        .fault = read_fault::missing_end},
        input_fault_row{.name = "no_loop",
                        .text = "skeleton_solver_package_input 1\nloops 0\nperceptual_floor -\nnoise_floor -\n"
                                "winding -\nend\n",
                        .fault = read_fault::out_of_range},
        input_fault_row{.name = "decimal_number",
                        .text = "skeleton_solver_package_input 1\nloops 1\nloop 1 0\nvertex 1 0000000000000000\n"
                                "perceptual_floor -\nnoise_floor -\nwinding -\nend\n",
                        .fault = read_fault::invalid_value},
        input_fault_row{.name = "short_loop",
                        .text = "skeleton_solver_package_input 1\nloops 1\nloop 2 0\n"
                                "vertex 0000000000000000 0000000000000000\nperceptual_floor -\nnoise_floor -\n"
                                "winding -\nend\n",
                        .fault = read_fault::unexpected_record},
        input_fault_row{.name = "vertex_value_count",
                        .text = "skeleton_solver_package_input 1\nloops 1\nloop 1 0\nvertex 0000000000000000\n"
                                "perceptual_floor -\nnoise_floor -\nwinding -\nend\n",
                        .fault = read_fault::wrong_value_count},
        input_fault_row{.name = "winding_word",
                        .text = "skeleton_solver_package_input 1\nloops 1\nloop 0 0\nperceptual_floor -\n"
                                "noise_floor -\nwinding clockwise\nend\n",
                        .fault = read_fault::invalid_value},
        input_fault_row{.name = "record_after_options",
                        .text = "skeleton_solver_package_input 1\nloops 1\nloop 0 0\nperceptual_floor -\n"
                                "noise_floor -\nwinding -\nwinding -\nend\n",
                        .fault = read_fault::unexpected_record},
    };
    for (input_fault_row const& row : rows)
    {
        add_test("skeleton.package_bits.input_fault." + std::string{row.name}, [row] {
            skeleton_solver_oracle::read_result<skeleton_solver_oracle::case_input> const read =
                read_package_input(row.text);
            ASSERT_TRUE(std::holds_alternative<skeleton_solver_oracle::read_failure>(read));
            EXPECT_EQ(std::get<skeleton_solver_oracle::read_failure>(read).fault, row.fault);
        });
    }
}

// Each committed refusal input is read, and the stepped solve refuses it with the kind it is listed for.
void add_refusal_input_tests()
{
    for (refusal_input const input : list_refusal_inputs())
    {
        add_test("skeleton.package_bits.refusals." + std::string{input.name}, [input] {
            std::string const path = make_refusal_input_path(input);
            skeleton_solver_oracle::read_result<std::string> const text = skeleton_solver_oracle::read_text(path);
            ASSERT_TRUE(std::holds_alternative<std::string>(text)) << path;
            skeleton_solver_oracle::read_result<skeleton_solver_oracle::case_input> const read =
                read_package_input(std::get<std::string>(text));
            ASSERT_TRUE(std::holds_alternative<skeleton_solver_oracle::case_input>(read)) << path;
            skeleton_solver::stepped_solve_outcome const outcome =
                solve_case(std::get<skeleton_solver_oracle::case_input>(read));
            ASSERT_TRUE(std::holds_alternative<skeleton_solver::input_refusal>(outcome)) << path;
            EXPECT_EQ(std::get<skeleton_solver::input_refusal>(outcome).kind, input.kind) << path;
        });
    }
}

skeleton_solver_oracle::case_input make_sample_input()
{
    using skeleton_solver::vector2;
    return skeleton_solver_oracle::case_input{
        .loops = {skeleton_solver_oracle::case_loop{
                      .vertices = {vector2{.x = 0, .y = 0}, vector2{.x = 1, .y = 0}, vector2{.x = 0, .y = 1}},
                      .weights = std::vector<double>{1, 2, 1}},
                  skeleton_solver_oracle::case_loop{
                      .vertices = {vector2{.x = 0.5, .y = 0.5}, vector2{.x = -1, .y = -0.0}, vector2{.x = 2, .y = 0.5}},
                      .weights = std::nullopt}},
        .perceptual_floor = skeleton_solver::perceptual_floor_length{0.5},
        .noise_floor = std::nullopt,
        .winding = skeleton_solver::winding_policy::as_given};
}

std::uint64_t get_bits(double value)
{
    return std::bit_cast<std::uint64_t>(value);
}

void expect_same_loop(skeleton_solver_oracle::case_loop const& actual,
                      skeleton_solver_oracle::case_loop const& expected)
{
    EXPECT_EQ(list_vertex_bits(actual.vertices), list_vertex_bits(expected.vertices));
    EXPECT_EQ(actual.weights.has_value(), expected.weights.has_value());
    EXPECT_EQ(list_weight_bits(actual.weights), list_weight_bits(expected.weights));
}

std::vector<std::uint64_t> list_vertex_bits(std::span<skeleton_solver::vector2 const> vertices)
{
    std::vector<std::uint64_t> bits;
    for (skeleton_solver::vector2 const vertex : vertices)
    {
        bits.push_back(get_bits(vertex.x));
        bits.push_back(get_bits(vertex.y));
    }
    return bits;
}

std::vector<std::uint64_t> list_weight_bits(std::optional<std::vector<double>> const& weights)
{
    std::vector<std::uint64_t> bits;
    if (weights)
    {
        std::ranges::transform(*weights, std::back_inserter(bits), get_bits);
    }
    return bits;
}
}
}
