#include "interactive_demo_rows.h"
#include "solve_input_bits.h"
#include "test_registry.h"

#include <skeleton_solver/floor_lengths.h>
#include <skeleton_solver/winding_policy.h>

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/solve_input.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <system_error>
#include <variant>

namespace skeleton_solver_tests::detail
{
// A directory made for one row and removed with it.
struct scratch_directory
{
    std::filesystem::path path;

    explicit scratch_directory(std::string const& row);
    scratch_directory(scratch_directory const&) = delete;
    scratch_directory& operator=(scratch_directory const&) = delete;
    ~scratch_directory();
};

[[nodiscard]] skeleton_solver_demo::solve_input make_small_input();
[[nodiscard]] skeleton_solver_demo::solve_input make_optioned_input();
[[nodiscard]] std::string get_message(std::optional<skeleton_solver_demo::source_failure> const& refusal);
[[nodiscard]] std::string read_back(std::filesystem::path const& path);
void write_out(std::filesystem::path const& path, std::string const& text);
void check_created_file();
void check_options_written_out();
void check_input_file_replaced();
void check_oracle_record_kept();
void check_unrelated_file_kept();
void check_empty_file_kept();
void check_directory_refused();
void check_missing_directory_not_written();
void check_saved_input_read_back();

void add_input_saving_rows()
{
    add_test("skeleton.interactive_demo.input_saving.creates_a_file", check_created_file);
    add_test("skeleton.interactive_demo.input_saving.writes_every_option_out", check_options_written_out);
    add_test("skeleton.interactive_demo.input_saving.replaces_an_input_file", check_input_file_replaced);
    add_test("skeleton.interactive_demo.input_saving.keeps_an_oracle_record", check_oracle_record_kept);
    add_test("skeleton.interactive_demo.input_saving.keeps_an_unrelated_file", check_unrelated_file_kept);
    add_test("skeleton.interactive_demo.input_saving.keeps_an_empty_file", check_empty_file_kept);
    add_test("skeleton.interactive_demo.input_saving.refuses_a_directory", check_directory_refused);
    add_test("skeleton.interactive_demo.input_saving.reports_a_missing_directory", check_missing_directory_not_written);
    add_test("skeleton.interactive_demo.input_saving.reads_back_as_saved", check_saved_input_read_back);
}

scratch_directory::scratch_directory(std::string const& row)
{
    std::error_code error;
    path = std::filesystem::temp_directory_path(error) / ("skeleton_solver_input_saving_" + row);
    std::filesystem::remove_all(path, error);
    std::filesystem::create_directories(path, error);
    EXPECT_FALSE(error) << path.string() << ": " << error.message();
}

scratch_directory::~scratch_directory()
{
    std::error_code error;
    std::filesystem::remove_all(path, error);
}

skeleton_solver_demo::solve_input make_small_input()
{
    return {.loops = {{.vertices = {{.x = 0, .y = 0}, {.x = 4, .y = 0}, {.x = 0, .y = 3}}, .weights = {}}},
            .perceptual_floor = std::nullopt,
            .noise_floor = std::nullopt,
            .winding = skeleton_solver::winding_policy::normalise};
}

skeleton_solver_demo::solve_input make_optioned_input()
{
    skeleton_solver_demo::solve_input input = make_small_input();
    input.loops[0].weights = {1, 2, 1.5};
    input.perceptual_floor = skeleton_solver::perceptual_floor_length{0.5};
    input.noise_floor = skeleton_solver::noise_floor_length{1.5e-7};
    input.winding = skeleton_solver::winding_policy::as_given;
    return input;
}

std::string get_message(std::optional<skeleton_solver_demo::source_failure> const& refusal)
{
    return refusal ? refusal->message : "no refusal";
}

std::string read_back(std::filesystem::path const& path)
{
    std::ifstream file{path, std::ios::binary};
    return std::string{std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}

void write_out(std::filesystem::path const& path, std::string const& text)
{
    std::ofstream file{path, std::ios::binary};
    file << text;
}

void check_created_file()
{
    scratch_directory const scratch{"creates_a_file"};
    std::string const path = (scratch.path / "new.case").string();
    EXPECT_FALSE(skeleton_solver_demo::write_solve_input(path, make_small_input()).has_value());
    EXPECT_EQ(read_back(path),
              "skeleton_case 1\nloops 1\nloop 0 3\nvertex 0 0 0 0\nvertex 0 1 4 0\nvertex 0 2 0 3\nweights 0 -\n"
              "option perceptual_floor -\noption noise_floor -\noption winding normalise\nend\n");
}

// A floor and a winding are written even where they are the default's, and a number in its shortest form.
void check_options_written_out()
{
    scratch_directory const scratch{"writes_every_option_out"};
    std::string const path = (scratch.path / "options.case").string();
    EXPECT_FALSE(skeleton_solver_demo::write_solve_input(path, make_optioned_input()).has_value());
    EXPECT_EQ(read_back(path), "skeleton_case 1\nloops 1\nloop 0 3\nvertex 0 0 0 0\nvertex 0 1 4 0\nvertex 0 2 0 3\n"
                               "weights 0 3 1 2 1.5\noption perceptual_floor 0.5\noption noise_floor 1.5e-07\n"
                               "option winding as_given\nend\n");
}

void check_input_file_replaced()
{
    scratch_directory const scratch{"replaces_an_input_file"};
    std::filesystem::path const file = scratch.path / "kept.case";
    write_out(file, skeleton_solver_demo::format_solve_input(make_small_input()));
    EXPECT_FALSE(skeleton_solver_demo::write_solve_input(file.string(), make_optioned_input()).has_value());
    EXPECT_EQ(read_back(file), skeleton_solver_demo::format_solve_input(make_optioned_input()));
}

void check_oracle_record_kept()
{
    scratch_directory const scratch{"keeps_an_oracle_record"};
    std::filesystem::path const file = scratch.path / "record.case";
    std::string text = skeleton_solver_demo::format_solve_input(make_small_input());
    text.replace(text.rfind("end\n"), 4, "outcome solved\ncomplete 1\nend\n");
    write_out(file, text);
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(file.string(), make_optioned_input());
    EXPECT_EQ(get_message(refusal), file.string() + ": not replaced, it holds an outcome");
    EXPECT_EQ(read_back(file), text);
}

void check_unrelated_file_kept()
{
    scratch_directory const scratch{"keeps_an_unrelated_file"};
    std::filesystem::path const file = scratch.path / "notes.txt";
    write_out(file, "shopping list\n");
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(file.string(), make_small_input());
    EXPECT_EQ(get_message(refusal), file.string() + ": not replaced, it is no input file");
    EXPECT_EQ(read_back(file), "shopping list\n");
}

void check_empty_file_kept()
{
    scratch_directory const scratch{"keeps_an_empty_file"};
    std::filesystem::path const file = scratch.path / "empty.case";
    write_out(file, "");
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(file.string(), make_small_input());
    EXPECT_EQ(get_message(refusal), file.string() + ": not replaced, it is no input file");
    EXPECT_EQ(read_back(file), "");
}

void check_directory_refused()
{
    scratch_directory const scratch{"refuses_a_directory"};
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(scratch.path.string(), make_small_input());
    EXPECT_EQ(get_message(refusal), scratch.path.string() + ": not replaced, it is no file that can be read");
}

void check_missing_directory_not_written()
{
    scratch_directory const scratch{"reports_a_missing_directory"};
    std::string const path = (scratch.path / "absent" / "new.case").string();
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(path, make_small_input());
    EXPECT_EQ(get_message(refusal), path + ": not written");
}

void check_saved_input_read_back()
{
    scratch_directory const scratch{"reads_back_as_saved"};
    std::string const path = (scratch.path / "saved.case").string();
    EXPECT_FALSE(skeleton_solver_demo::write_solve_input(path, make_optioned_input()).has_value());
    EXPECT_FALSE(skeleton_solver_demo::write_solve_input(path, make_optioned_input()).has_value())
        << "a saved file is replaced by the next save";
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_case_file(path);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::parsed_case>(read));
    auto const& parsed = std::get<skeleton_solver_demo::parsed_case>(read);
    EXPECT_EQ(parsed.ending, skeleton_solver_demo::case_ending::input_only);
    EXPECT_TRUE(have_same_input(parsed.input, make_optioned_input()));
}
}
