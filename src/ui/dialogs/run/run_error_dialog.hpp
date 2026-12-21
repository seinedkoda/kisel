#pragma once

#include <QMessageBox>

#include "core/run/run_manager.hpp"

namespace kisel {
void showRunError(QWidget* parent, RunManager::RunError error, const QString& errorText = { });
}