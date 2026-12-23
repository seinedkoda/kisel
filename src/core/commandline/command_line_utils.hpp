#pragma once

#include "core/run/run_item.hpp"

namespace kisel {
[[nodiscard]] QPointer<RunItem> parseCommandLine(const QStringList& args);
}