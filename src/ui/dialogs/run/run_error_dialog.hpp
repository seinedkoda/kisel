#pragma once

#include <QMessageBox>

#include "core/run/run_manager.hpp"

namespace kisel {
void showRunErrorDialog(QWidget* parent, RunManager::RunError error, const QString& errorText = { });
}