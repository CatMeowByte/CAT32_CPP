#pragma once

#include "core/constant.hpp" // IWYU pragma: keep

namespace log_ops {
 void push(string text, bool is_error, u8 severity, bool is_flush);
}