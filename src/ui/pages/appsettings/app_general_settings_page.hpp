#pragma once

#include <QComboBox>
#include <QPushButton>
#include <QToolButton>

namespace kisel {
class AppSettingsGeneralPage : public QWidget {
    Q_OBJECT

public:
    explicit AppSettingsGeneralPage(QWidget* parent = nullptr);

    void setupStyleItems();

private:
    const QString& m_logFilePath;
    QPushButton* m_openLogFileButton;
    QToolButton* m_deleteLogFileButton;
    QComboBox* m_styleComboBox;
};
}