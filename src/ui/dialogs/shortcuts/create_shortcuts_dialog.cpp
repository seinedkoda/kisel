#include "create_shortcuts_dialog.hpp"

#include <QDialogButtonBox>
#include <QGroupBox>
#include <QLabel>
#include <QMessageBox>
#include <QVBoxLayout>

#include "core/appsystem/app_system.hpp"

using namespace kisel;

CreateShortcutsDialog::CreateShortcutsDialog(const QString& exeFilePath, const QModelIndex& parentIndex, QWidget* parent)
    : QDialog(parent)
    , m_parentIndex(parentIndex)
    , m_editWidget(nullptr)
    , m_startMenuCheckBox(new QCheckBox(tr("Start menu"), this))
    , m_desktopCheckBox(new QCheckBox(tr("Desktop"), this))
    , m_libraryCheckBox(new QCheckBox(tr("Library"), this))
{
    m_shortcut.setExeFilePath(exeFilePath);

    setupUi();
}

CreateShortcutsDialog::CreateShortcutsDialog(const RunItem& runItem, QWidget* parent)
    : QDialog(parent)
    , m_editWidget(nullptr)
    , m_startMenuCheckBox(new QCheckBox(tr("Start menu"), this))
    , m_desktopCheckBox(new QCheckBox(tr("Desktop"), this))
    , m_libraryCheckBox(new QCheckBox(tr("Library"), this))
{
    m_shortcut.setExeFilePath(runItem.exePath());
    m_shortcut.setPrefixPath(runItem.prefixPath());

    setupUi();
}

void CreateShortcutsDialog::setupUi()
{
    setWindowTitle(tr("Create shortcuts"));
    setWindowModality(Qt::ApplicationModal);

    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignTop);

    auto* titleLabel = new QLabel(tr("<h3>Create shortcuts</h3>"));
    layout->addWidget(titleLabel);

    layout->addWidget(m_desktopCheckBox);
    m_desktopCheckBox->setIcon(QIcon::fromTheme("user-desktop-symbolic"));

    layout->addWidget(m_startMenuCheckBox);
    m_startMenuCheckBox->setIcon(QIcon::fromTheme("start-here-symbolic"));

    layout->addWidget(m_libraryCheckBox);
    m_libraryCheckBox->setIcon(AppSettings::defaultThemeIcon());

    if (m_parentIndex == SHORTCUT_MODEL->desktopIndex()) {
        m_desktopCheckBox->setChecked(true);
        m_desktopCheckBox->setDisabled(true);
    } else if (m_parentIndex == SHORTCUT_MODEL->startMenuIndex()) {
        m_startMenuCheckBox->setChecked(true);
        m_startMenuCheckBox->setDisabled(true);
    } else if (m_parentIndex.isValid()) {
        m_libraryCheckBox->setText(tr("Library (%1)").arg(m_parentIndex.data().toString()));
        m_libraryCheckBox->setChecked(true);
        m_libraryCheckBox->setDisabled(true);
    }

    auto* parametersGroupBox = new QGroupBox(tr("Parameters"), this);
    layout->addWidget(parametersGroupBox);

    auto* parametersLayout = new QVBoxLayout(parametersGroupBox);

    m_editWidget = new EditShortcutWidget(&m_shortcut, this);
    parametersLayout->addWidget(m_editWidget);

    layout->addStretch();

    auto* buttonBox = new QDialogButtonBox(this);
    layout->addWidget(buttonBox);
    buttonBox->setStandardButtons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    connect(buttonBox, &QDialogButtonBox::rejected, this, &QDialog::close);
    connect(buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
}

void CreateShortcutsDialog::accept()
{
    m_editWidget->apply();

    if (m_desktopCheckBox->isChecked()) {
        SHORTCUT_MODEL->saveShortcut(m_shortcut, SHORTCUT_MODEL->desktopIndex());
    }

    if (m_startMenuCheckBox->isChecked()) {
        SHORTCUT_MODEL->saveShortcut(m_shortcut, SHORTCUT_MODEL->startMenuIndex());
    }

    if (m_libraryCheckBox->isChecked()) {
        bool isLibraryChild = m_parentIndex.isValid()
            && m_parentIndex != SHORTCUT_MODEL->desktopIndex()
            && m_parentIndex != SHORTCUT_MODEL->startMenuIndex();
        if (isLibraryChild) {
            SHORTCUT_MODEL->saveShortcut(m_shortcut, m_parentIndex);
        } else {
            SHORTCUT_MODEL->saveShortcut(m_shortcut, SHORTCUT_MODEL->libraryIndex());
        }
    }

    QDialog::accept();
}

const Shortcut& CreateShortcutsDialog::shortcut() const
{
    return m_shortcut;
}