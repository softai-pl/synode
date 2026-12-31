#pragma once

#include "pl/softai/synode/cli/teach.hpp"

#include <string>

namespace pl::softai::synode::cli {

Lesson parse_lesson(const std::string& teacher, const TeachRequest& request, const std::string& reply);
std::string json_quote(const std::string& text);
std::string json_field(const std::string& json, const std::string& key);
std::string flatten_row(std::string text);

}  // namespace pl::softai::synode::cli
