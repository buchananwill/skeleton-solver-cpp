#include "demo_case_fixtures.h"
#include "interactive_demo_rows.h"
#include "solve_input_bits.h"
#include "test_registry.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <functional>
#include <ios>
#include <iterator>
#include <optional>
#include <skeleton_solver_demo/input_file.h>
#include <skeleton_solver_demo/source_failure.h>
#include <string>
#include <system_error>
#include <variant>
#include <vector>

namespace skeleton_solver_tests::detail
{
// A directory made for one row and removed with it; its name is taken with the directory, so that no other run of the
// same row can share it.
struct scratch_directory
{
    std::filesystem::path path; // empty where no directory could be made

    explicit scratch_directory(std::string const& row);
    scratch_directory(scratch_directory const&) = delete;
    scratch_directory& operator=(scratch_directory const&) = delete;
    ~scratch_directory();
};

using saving_body = std::function<void(std::filesystem::path const& directory)>;

struct saving_row
{
    std::string name;
    saving_body body;
};

[[nodiscard]] std::vector<saving_row> make_saving_rows();
[[nodiscard]] std::string get_message(std::optional<skeleton_solver_demo::source_failure> const& refusal);
[[nodiscard]] std::string read_back(std::filesystem::path const& path);
void write_out(std::filesystem::path const& path, std::string const& text);
void run_saving_row(saving_row const& row);
void check_created_file(std::filesystem::path const& directory);
void check_options_written_out(std::filesystem::path const& directory);
void check_input_file_replaced(std::filesystem::path const& directory);
void check_oracle_record_kept(std::filesystem::path const& directory);
void check_unrelated_file_kept(std::filesystem::path const& directory);
void check_empty_file_kept(std::filesystem::path const& directory);
void check_directory_refused(std::filesystem::path const& directory);
void check_missing_directory_not_written(std::filesystem::path const& directory);
void check_failed_write_keeps_the_file(std::filesystem::path const& directory);
void check_saved_input_read_back(std::filesystem::path const& directory);

void add_input_saving_rows()
{
    for (auto const& row : make_saving_rows())
    {
        add_test("skeleton.interactive_demo.input_saving." + row.name, [row] { run_saving_row(row); });
    }
}

std::vector<saving_row> make_saving_rows()
{
    return {
        {.name = "creates_a_file", .body = check_created_file},
        {.name = "writes_every_option_out", .body = check_options_written_out},
        {.name = "replaces_an_input_file", .body = check_input_file_replaced},
        {.name = "keeps_an_oracle_record", .body = check_oracle_record_kept},
        {.name = "keeps_an_unrelated_file", .body = check_unrelated_file_kept},
        {.name = "keeps_an_empty_file", .body = check_empty_file_kept},
        {.name = "refuses_a_directory", .body = check_directory_refused},
        {.name = "reports_a_missing_directory", .body = check_missing_directory_not_written},
        {.name = "keeps_the_file_where_the_write_fails", .body = check_failed_write_keeps_the_file},
        {.name = "reads_back_as_saved", .body = check_saved_input_read_back},
    };
}

scratch_directory::scratch_directory(std::string const& row)
{
    constexpr int attempts = 1000;
    std::error_code error;
    std::filesystem::path const parent = std::filesystem::temp_directory_path(error);
    if (error)
    {
        ADD_FAILURE() << "no temporary directory: " << error.message();
        return;
    }
    for (int attempt = 0; attempt < attempts; ++attempt)
    {
        std::filesystem::path const candidate =
            parent / ("skeleton_solver_input_saving_" + row + "_" + std::to_string(attempt));
        // Making the directory is what takes its name: it reports false where the name was taken.
        if (std::filesystem::create_directory(candidate, error))
        {
            path = candidate;
            return;
        }
        if (error)
        {
            ADD_FAILURE() << candidate.string() << ": " << error.message();
            return;
        }
    }
    ADD_FAILURE() << "every name of a scratch directory for " << row << " was taken";
}

scratch_directory::~scratch_directory()
{
    if (!path.empty())
    {
        std::error_code error;
        std::filesystem::remove_all(path, error);
    }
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

void run_saving_row(saving_row const& row)
{
    scratch_directory const scratch{row.name};
    ASSERT_FALSE(scratch.path.empty());
    row.body(scratch.path);
}

void check_created_file(std::filesystem::path const& directory)
{
    std::string const path = (directory / "new.case").string();
    EXPECT_FALSE(skeleton_solver_demo::write_solve_input(path, make_base_input()).has_value());
    EXPECT_EQ(read_back(path),
              "skeleton_case 1\nloops 1\nloop 0 3\nvertex 0 0 0 0\nvertex 0 1 4 0\nvertex 0 2 0 3\nweights 0 -\n"
              "option perceptual_floor -\noption noise_floor -\noption winding normalise\nend\n");
    std::error_code error;
    EXPECT_FALSE(std::filesystem::exists(directory / "new.case.saving", error)) << "the staged file was left behind";
}

// A floor and a winding are written even where they are the default's, and a number in its shortest form.
void check_options_written_out(std::filesystem::path const& directory)
{
    std::string const path = (directory / "options.case").string();
    EXPECT_FALSE(skeleton_solver_demo::write_solve_input(path, make_given_input()).has_value());
    EXPECT_EQ(read_back(path), "skeleton_case 1\nloops 1\nloop 0 3\nvertex 0 0 0 0\nvertex 0 1 4 0\nvertex 0 2 0 3\n"
                               "weights 0 3 1 2 1.5\noption perceptual_floor 0.5\noption noise_floor 1.5e-07\n"
                               "option winding as_given\nend\n");
}

void check_input_file_replaced(std::filesystem::path const& directory)
{
    std::filesystem::path const file = directory / "kept.case";
    write_out(file, skeleton_solver_demo::format_solve_input(make_base_input()));
    EXPECT_FALSE(skeleton_solver_demo::write_solve_input(file.string(), make_given_input()).has_value());
    EXPECT_EQ(read_back(file), skeleton_solver_demo::format_solve_input(make_given_input()));
}

void check_oracle_record_kept(std::filesystem::path const& directory)
{
    std::filesystem::path const file = directory / "record.case";
    std::string text = skeleton_solver_demo::format_solve_input(make_base_input());
    text.replace(text.rfind("end\n"), 4, "outcome solved\ncomplete 1\nend\n");
    write_out(file, text);
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(file.string(), make_given_input());
    EXPECT_EQ(get_message(refusal), file.string() + ": not replaced, it holds an outcome");
    EXPECT_EQ(read_back(file), text);
}

void check_unrelated_file_kept(std::filesystem::path const& directory)
{
    std::filesystem::path const file = directory / "notes.txt";
    write_out(file, "shopping list\n");
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(file.string(), make_base_input());
    EXPECT_EQ(get_message(refusal), file.string() + ": not replaced, it is no input file");
    EXPECT_EQ(read_back(file), "shopping list\n");
}

void check_empty_file_kept(std::filesystem::path const& directory)
{
    std::filesystem::path const file = directory / "empty.case";
    write_out(file, "");
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(file.string(), make_base_input());
    EXPECT_EQ(get_message(refusal), file.string() + ": not replaced, it is no input file");
    EXPECT_EQ(read_back(file), "");
}

void check_directory_refused(std::filesystem::path const& directory)
{
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(directory.string(), make_base_input());
    EXPECT_EQ(get_message(refusal), directory.string() + ": not replaced, it is no file that can be read");
}

void check_missing_directory_not_written(std::filesystem::path const& directory)
{
    std::string const path = (directory / "absent" / "new.case").string();
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(path, make_base_input());
    EXPECT_EQ(get_message(refusal), path + ": not written");
}

// The text goes to `<path>.saving` first, which a directory with something in it makes unwritable.
void check_failed_write_keeps_the_file(std::filesystem::path const& directory)
{
    std::filesystem::path const file = directory / "kept.case";
    std::string const kept = skeleton_solver_demo::format_solve_input(make_base_input());
    write_out(file, kept);
    std::error_code error;
    std::filesystem::create_directories(directory / "kept.case.saving" / "inside", error);
    ASSERT_FALSE(error) << error.message();
    std::optional<skeleton_solver_demo::source_failure> const refusal =
        skeleton_solver_demo::write_solve_input(file.string(), make_given_input());
    EXPECT_EQ(get_message(refusal), file.string() + ": not written");
    EXPECT_EQ(read_back(file), kept);
}

void check_saved_input_read_back(std::filesystem::path const& directory)
{
    std::string const path = (directory / "saved.case").string();
    EXPECT_FALSE(skeleton_solver_demo::write_solve_input(path, make_given_input()).has_value());
    EXPECT_FALSE(skeleton_solver_demo::write_solve_input(path, make_given_input()).has_value())
        << "a saved file is replaced by the next save";
    std::variant<skeleton_solver_demo::parsed_case, skeleton_solver_demo::source_failure> const read =
        skeleton_solver_demo::read_case_file(path);
    ASSERT_TRUE(std::holds_alternative<skeleton_solver_demo::parsed_case>(read));
    auto const& parsed = std::get<skeleton_solver_demo::parsed_case>(read);
    EXPECT_EQ(parsed.ending, skeleton_solver_demo::case_ending::input_only);
    EXPECT_TRUE(have_same_input(parsed.input, make_given_input()));
}
}
