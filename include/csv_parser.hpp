#pragma once

#include "matching_engine.hpp"

#include <optional>
#include <string_view>

std::optional<OrderCommand> parse_command(
    std::string_view line
);

