#pragma once

#include <QDialog>

#include "core/prefixes/prefix.hpp"
#include "core/settings/prefix_settings.hpp"

namespace kisel {
class PrefixSettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit PrefixSettingsDialog(const Prefix& prefix, QWidget* parent = nullptr);

private:
    PrefixSettings m_settings;
};
}