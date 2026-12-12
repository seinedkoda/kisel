#include "edit_shortcut_widget.hpp"

#include <QActionGroup>
#include <QFileDialog>
#include <QLabel>
#include <QMenu>
#include <QToolButton>
#include <QVBoxLayout>

#include "core/appsystem/app_system.hpp"
#include "ui/primitives/line.hpp"

using namespace Qt::StringLiterals;
using namespace kisel;

EditShortcutWidget::EditShortcutWidget(Shortcut* shortcut, QWidget* parent)
    : QWidget(parent)
    , m_exeIconActionGroup(new QActionGroup(this))
    , m_runItem(new RunItem(this))
    , m_shortcut(shortcut)
    , m_nameLineEdit(new QLineEdit(shortcut->name(), this))
    , m_iconToolButton(new QToolButton(this))
    , m_fixedIconSize(64, 64)
    , m_iconMenu(new QMenu(this))
    , m_categoryComboBox(new QComboBox(this))
    , m_prefixTypeComboBox(new QComboBox(this))
    , m_prefixComboBox(new QComboBox(this))
{
    m_runItem->setExecutablePath(m_shortcut->exeFilePath());
    connect(m_runItem, &RunItem::prefixChanged, this, &EditShortcutWidget::onPrefixChanged);

    setupUi();

    if (m_shortcut->prefixPath().isEmpty()) {
        m_runItem->setPreferredPrefix();
    } else {
        m_runItem->setPrefixPath(m_shortcut->prefixPath());
    }
}

void EditShortcutWidget::apply()
{
    QString iconPath = AppSettings::defaultThemeIcon().name();
    if (!m_customIconPath.isEmpty()) {
        iconPath = m_customIconPath;
    } else if (!m_runItem->exeIcon().isNull()) {
        iconPath = m_runItem->exeFile().saveIcon(m_runItem->prefix().iconsDir(), m_currentIconSize);
    }

    QString name = m_nameLineEdit->text();
    if (name.isEmpty()) {
        name = m_nameLineEdit->placeholderText();
    }

    m_shortcut->setIconPath(iconPath);
    m_shortcut->setName(name);
    m_shortcut->setCategory(m_categoryComboBox->currentData().toString());
    m_shortcut->setPrefixPath(m_runItem->prefixPath());
}

void EditShortcutWidget::setupUi()
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setAlignment(Qt::AlignTop);

    auto* appearanceWidget = new QWidget(this);
    layout->addWidget(appearanceWidget);

    auto* appearanceLayout = new QHBoxLayout(appearanceWidget);
    appearanceLayout->setContentsMargins(0, 0, 0, 0);
    appearanceLayout->setSpacing(6);

    appearanceLayout->addWidget(m_iconToolButton);
    m_iconToolButton->setIconSize(QSize(64, 64));
    m_iconToolButton->setPopupMode(QToolButton::MenuButtonPopup);
    m_iconToolButton->setMenu(m_iconMenu);

    // First come icons of various sizes from the executable file
    const QIcon& exeIcon = m_runItem->exeFile().icon();
    updateIconSizes(exeIcon);
    m_exeIconActionGroup->setExclusive(true);
    for (const QSize& size : std::as_const(m_iconSizes)) {
        auto* action = m_iconMenu->addAction(exeIcon.pixmap(size), QStringLiteral("%1x%2").arg(size.width()).arg(size.height()));
        m_exeIconActionGroup->addAction(action);
        action->setData(size);
    }
    connect(m_exeIconActionGroup, &QActionGroup::triggered, this, &EditShortcutWidget::onExeIconSizeTriggered);

    m_iconMenu->addSeparator();

    QAction* customIconAction = m_iconMenu->addAction(QIcon::fromTheme("document-open"), tr("Custom..."));
    connect(customIconAction, &QAction::triggered, this, &EditShortcutWidget::onCustomIconTriggered);

    QAction* defaultIconAction = m_iconMenu->addAction(AppSettings::defaultThemeIcon(), tr("Default icon"));
    connect(defaultIconAction, &QAction::triggered, this, &EditShortcutWidget::onDefaultIconTriggered);

    const QIcon& shortcutIcon = m_shortcut->icon();
    if (!shortcutIcon.isNull()) {
        m_customIconPath = m_shortcut->iconPath();
        m_iconToolButton->setIcon(shortcutIcon.pixmap(m_fixedIconSize).scaled(m_fixedIconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else if (!exeIcon.isNull()) {
        // Set the highest-quality icon as the default
        m_iconToolButton->setIcon(exeIcon.pixmap(m_currentIconSize).scaled(m_fixedIconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_iconToolButton->setIcon(AppSettings::defaultThemeIcon());
    }

    auto* nameWidget = new QWidget(this);
    appearanceLayout->addWidget(nameWidget);

    auto* nameLayout = new QVBoxLayout(nameWidget);
    nameLayout->setContentsMargins(0, 0, 0, 0);
    nameLayout->setAlignment(Qt::AlignVCenter);

    auto* nameLabel = new QLabel(tr("Shortcut name"), this);
    nameLayout->addWidget(nameLabel);

    const QString shortcutName = m_shortcut->name();
    const QString exeBaseName = m_runItem->exeFile().baseName();
    m_nameLineEdit->setPlaceholderText(exeBaseName);
    m_nameLineEdit->setText(shortcutName.isEmpty() ? exeBaseName : shortcutName);
    m_nameLineEdit->setCursorPosition(0);
    nameLayout->addWidget(m_nameLineEdit);

    layout->addWidget(new Line(this));

    auto* categoryLabel = new QLabel(tr("Category"), this);
    layout->addWidget(categoryLabel);

    layout->addWidget(m_categoryComboBox);
    // Add categories
    for (auto [key, translated] : categoryMap().asKeyValueRange()) {
        m_categoryComboBox->addItem(translated, key);
    }
    if (m_shortcut->category().isEmpty()) {
        m_categoryComboBox->setCurrentText(categoryMap().value("Game"_L1));
    } else {
        m_categoryComboBox->setCurrentText(categoryMap().value(m_shortcut->category()));
    }

    layout->addWidget(new Line(this));

    auto* prefixLabel = new QLabel(tr("Prefix"), this);
    layout->addWidget(prefixLabel);

    layout->addWidget(m_prefixTypeComboBox);
    m_prefixTypeComboBox->addItems({ tr("Shared"), tr("Individual"), tr("Portable") });
    connect(m_prefixTypeComboBox, &QComboBox::currentIndexChanged, this, [this](int indexType) {
        m_runItem->setPrefixByType(static_cast<Prefix::StorageType>(indexType));
    });

    layout->addWidget(m_prefixComboBox);
    m_prefixComboBox->setModel(PREFIX_MODEL);
    connect(m_prefixComboBox, &QComboBox::activated, this, [this](int index) {
        QString prefixPath = PREFIX_MODEL->pathAtRow(index);
        m_runItem->setPrefixPath(prefixPath);
    });
}

void EditShortcutWidget::updateIconSizes(const QIcon& icon)
{
    m_iconSizes = icon.availableSizes();
    std::ranges::sort(m_iconSizes,
        [](const QSize& a, const QSize& b) {
            return (a.width() * a.height()) > (b.width() * b.height());
        });

    if (!m_iconSizes.isEmpty()) {
        m_currentIconSize = m_iconSizes.first();
    }
}

void EditShortcutWidget::onPrefixChanged(const Prefix& prefix)
{
    const QString prefixName = prefix.name();
    Prefix::StorageType type = m_runItem->prefixType();

    switch (type) {
    case Prefix::StorageType::Individual:
        m_prefixTypeComboBox->setCurrentIndex(Prefix::StorageType::Individual);
        m_prefixComboBox->setPlaceholderText(prefixName);
        m_prefixComboBox->setCurrentIndex(-1);
        m_prefixComboBox->setDisabled(true);
        break;
    case Prefix::StorageType::Portable:
        m_prefixTypeComboBox->setCurrentIndex(Prefix::StorageType::Portable);
        m_prefixComboBox->setPlaceholderText(AppSettings::PortablePrefixName);
        m_prefixComboBox->setCurrentIndex(-1);
        m_prefixComboBox->setDisabled(true);
        break;
    default:
        m_prefixTypeComboBox->setCurrentIndex(Prefix::StorageType::Shared);
        m_prefixComboBox->setPlaceholderText(QString());
        m_prefixComboBox->setCurrentText(prefixName);
        m_prefixComboBox->setEnabled(true);
    }
}

void EditShortcutWidget::onExeIconSizeTriggered(QAction* action)
{
    m_customIconPath.clear();
    m_currentIconSize = action->data().toSize();
    m_iconToolButton->setIcon(action->icon().pixmap(m_currentIconSize).scaled(m_fixedIconSize, Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void EditShortcutWidget::onCustomIconTriggered()
{
    QString iconPath = QFileDialog::getOpenFileName(
        this,
        tr("Select an icon file"),
        QString(),
        tr("Icon files (*.png *.ico *.svg *.xpm *.jpg *.jpeg);;All files (*)"));

    if (!iconPath.isEmpty()) {
        m_customIconPath = iconPath;
        QIcon customIcon(iconPath);
        m_currentIconSize = customIcon.actualSize(m_fixedIconSize);
        m_iconToolButton->setIcon(customIcon);
    }
}

void EditShortcutWidget::onDefaultIconTriggered()
{
    m_customIconPath = AppSettings::defaultThemeIcon().name();
    m_currentIconSize = QSize(256, 256);
    m_iconToolButton->setIcon(AppSettings::defaultThemeIcon());
}

const QMap<QString, QString>& EditShortcutWidget::categoryMap()
{
    static const QMap<QString, QString> categoryMap {
        { "Other"_L1, tr("Other") },
        { "AudioVideo"_L1, tr("AudioVideo") },
        { "Audio"_L1, tr("Audio") },
        { "Video"_L1, tr("Video") },
        { "Development"_L1, tr("Development") },
        { "Education"_L1, tr("Education") },
        { "HealthFitness"_L1, tr("HealthFitness") },
        { "Game"_L1, tr("Game") },
        { "Graphics"_L1, tr("Graphics") },
        { "Network"_L1, tr("Network") },
        { "Office"_L1, tr("Office") },
        { "Science"_L1, tr("Science") },
        { "Settings"_L1, tr("Settings") },
        { "System"_L1, tr("System") },
        { "Utility"_L1, tr("Utility") },
    };

    return categoryMap;
}
