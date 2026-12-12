#pragma once

#include <QPushButton>
#include <QToolButton>

namespace kisel {
class AppSettingsGeneralPage : public QWidget {
    Q_OBJECT

public:
    explicit AppSettingsGeneralPage(QWidget* parent = nullptr);

private:
    const QString& m_logFilePath;
    QPushButton* m_openLogFileButton;
    QToolButton* m_deleteLogFileButton;
};
}