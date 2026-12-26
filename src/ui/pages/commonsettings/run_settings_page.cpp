#include "run_settings_page.hpp"

#include <QAbstractItemView>
#include <QCheckBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QProcess>
#include <QPushButton>
#include <QToolTip>
#include <QVBoxLayout>
#include <algorithm>

using namespace Qt::StringLiterals;
using namespace kisel;

RunSettingsPage::RunSettingsPage(BaseSettings* settings, QWidget* parent)
    : QWidget(parent)
    , m_settings(settings)
    , m_customRunCommandEdit(new QLineEdit(this))
    , m_tableWidget(new QTableWidget(this))
{
    auto* layout = new QVBoxLayout(this);
    layout->setAlignment(Qt::AlignTop);

    auto* commandEditLabel = new QLabel(tr("Launch command"), this);
    layout->addWidget(commandEditLabel);

    m_normalEditPalette = m_customRunCommandEdit->palette();
    m_errorEditPalette = m_customRunCommandEdit->palette();
    m_errorEditPalette.setColor(QPalette::Text, Qt::red);

    m_customRunCommandEdit->setClearButtonEnabled(true);
    m_customRunCommandEdit->setToolTip(tr("Edit the launch command"));
    m_customRunCommandEdit->setPlaceholderText("%command%"_L1);
    m_customRunCommandEdit->setText(m_settings->getCustomRunCommand());
    connect(m_customRunCommandEdit, &QLineEdit::textEdited, this, &RunSettingsPage::onCustomRunCommandEdit);
    connect(m_customRunCommandEdit, &QLineEdit::editingFinished, this, [this] {
        m_customRunCommandEdit->setText(m_settings->getCustomRunCommand());
        clearCustomRunCommandEditError();
    });
    layout->addWidget(m_customRunCommandEdit);

    auto* variablesLabel = new QLabel(tr("Environment variables"), this);
    layout->addWidget(variablesLabel);

    m_tableWidget->setColumnCount(2);
    m_tableWidget->setHorizontalHeaderLabels({ tr("Variable"), tr("Value") });
    m_tableWidget->horizontalHeader()->setStretchLastSection(true);
    m_tableWidget->verticalHeader()->setVisible(false);
    m_tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableWidget->setEditTriggers(QAbstractItemView::DoubleClicked
        | QAbstractItemView::EditKeyPressed
        | QAbstractItemView::AnyKeyPressed);
    m_tableWidget->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tableWidget, &QTableWidget::customContextMenuRequested, this, &RunSettingsPage::onContextMenuRequested);
    layout->addWidget(m_tableWidget);

    auto* delegate = new EnvDelegate(m_tableWidget);
    m_tableWidget->setItemDelegate(delegate);

    connect(delegate, &EnvDelegate::editFinished, this, &RunSettingsPage::onEnvEditFinished, Qt::QueuedConnection);

    auto* addVarButton = new QPushButton(QIcon::fromTheme("list-add"), tr("Add"), this);
    connect(addVarButton, &QPushButton::clicked, this, &RunSettingsPage::addEditRow);
    layout->addWidget(addVarButton);

    loadVariables();
}

void RunSettingsPage::loadVariables()
{
    const QMap<QString, QVariant> map = m_settings->envMap();
    int row = -1;
    m_tableWidget->setRowCount(0);
    for (auto [key, value] : map.asKeyValueRange()) {
        m_tableWidget->insertRow(++row);
        auto* keyItem = new QTableWidgetItem(key);
        keyItem->setData(Qt::UserRole, key);
        m_tableWidget->setItem(row, 0, keyItem);
        m_tableWidget->setItem(row, 1, new QTableWidgetItem(value.toString()));
    }
    if (row >= 0) {
        m_tableWidget->setCurrentCell(row, 0);
    }
}

void RunSettingsPage::onCustomRunCommandEdit(QString text)
{
    text = text.trimmed();

    if (text.isEmpty()) {
        clearCustomRunCommandEditError();
        return;
    }

    const QStringList tokens = QProcess::splitCommand(text);

    // 1. %command%
    if (!tokens.contains("%command%"_L1)) {
        setCustomRunCommandEditError(tr("The string must contain %command%"));
        return;
    }

    // 2. Multiple %command%
    const qsizetype count = tokens.count("%command%"_L1);
    if (count > 1) {
        setCustomRunCommandEditError(tr("Multiple %command% found — only one is allowed"));
        return;
    }

    // 3. KEY=VALUE
    static const QRegularExpression envPattern(
        R"(^[\p{L}_][\p{L}\p{N}_]*=)"_L1,
        QRegularExpression::UseUnicodePropertiesOption);

    for (const QString& token : tokens) {
        if (token == "%command%"_L1) {
            continue;
        }

        if (envPattern.match(token).hasMatch()) {
            setCustomRunCommandEditError(tr("Environment variables (KEY=VALUE) are not allowed — use the table below"));
            return;
        }
    }

    clearCustomRunCommandEditError();
}

void RunSettingsPage::setCustomRunCommandEditError(const QString& message)
{
    m_customRunCommandEdit->setPalette(m_errorEditPalette);
    m_customRunCommandEdit->setToolTip(message);

    if (m_customRunCommandEdit->hasFocus()) {
        QToolTip::showText(mapToGlobal(m_customRunCommandEdit->pos()), message, m_customRunCommandEdit);
    }
}

void RunSettingsPage::clearCustomRunCommandEditError()
{
    m_customRunCommandEdit->setPalette(m_normalEditPalette);
    m_customRunCommandEdit->setToolTip(tr("Edit the launch command"));
    QToolTip::hideText();
    m_settings->setCustomRunCommand(m_customRunCommandEdit->text().trimmed());
}

void RunSettingsPage::onContextMenuRequested(const QPoint& pos)
{
    QModelIndex index = m_tableWidget->indexAt(pos);

    if (!index.isValid()) {
        return;
    }

    QMenu menu(this);

    QAction* deleteAction = menu.addAction(QIcon::fromTheme("entry-delete"), tr("Delete"));
    connect(deleteAction, &QAction::triggered, this, [this] {
        removeSelectedRows();
    });

    menu.exec(m_tableWidget->viewport()->mapToGlobal(pos));
}

void RunSettingsPage::addEditRow()
{
    const int row = m_tableWidget->rowCount();
    m_tableWidget->insertRow(row);
    m_tableWidget->setItem(row, 0, new QTableWidgetItem(QString()));
    m_tableWidget->setItem(row, 1, new QTableWidgetItem(QString()));
    m_tableWidget->setCurrentCell(row, 0);
    m_tableWidget->editItem(m_tableWidget->item(row, 0));
}

void RunSettingsPage::removeSelectedRows()
{
    const QModelIndexList rows = m_tableWidget->selectionModel()->selectedRows();

    QList<QPair<int, QString>> items;
    items.reserve(rows.size());
    for (const QModelIndex& idx : rows) {
        const int row = idx.row();
        const QTableWidgetItem* keyItem = m_tableWidget->item(row, 0);
        if (keyItem == nullptr) {
            continue;
        }
        const QString key = keyItem->data(Qt::UserRole).toString();
        items.append({ row, key.isEmpty() ? keyItem->text().trimmed() : key });
    }

    std::ranges::sort(items, [](const auto& a, const auto& b) {
        return a.first > b.first;
    });

    for (const auto& [row, key] : std::as_const(items)) {
        if (!key.isEmpty()) {
            m_settings->removeEnvVariable(key);
        }
        if (row >= 0 && row < m_tableWidget->rowCount()) {
            m_tableWidget->removeRow(row);
        }
    }
}

QWidget* EnvDelegate::createEditor(QWidget* parent, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    auto* lineEdit = new QLineEdit(parent);

    if (index.column() == 0) {
        static QRegularExpression exp("[A-Za-z_][A-Za-z0-9_]*"_L1);
        lineEdit->setValidator(new QRegularExpressionValidator(exp, lineEdit));
    }

    return lineEdit;
}

void RunSettingsPage::onEnvEditFinished(const QPersistentModelIndex& persistentIndex)
{
    if (!persistentIndex.isValid()) {
        return;
    }

    const QModelIndex index(persistentIndex);
    const int row = index.row();
    QTableWidgetItem* keyItem = m_tableWidget->item(row, 0);
    QTableWidgetItem* valueItem = m_tableWidget->item(row, 1);
    if (keyItem == nullptr || valueItem == nullptr) {
        return;
    }

    const QString oldKey = keyItem->data(Qt::UserRole).toString();
    const QString newKey = keyItem->text().trimmed();
    const QString value = valueItem->text();

    if (newKey.isEmpty()) {
        if (!oldKey.isEmpty()) {
            m_settings->removeEnvVariable(oldKey);
        }
        m_tableWidget->removeRow(row);
        return;
    }

    if (!oldKey.isEmpty() && oldKey != newKey) {
        m_settings->removeEnvVariable(oldKey);
    }
    m_settings->insertEnvVariable(newKey, value);
    keyItem->setData(Qt::UserRole, newKey);
}

void EnvDelegate::setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const
{
    auto* edit = dynamic_cast<QLineEdit*>(editor);
    if (edit == nullptr) {
        return;
    }

    const QString text = edit->text().trimmed();

    if (index.column() == 0) {
        static const QRegularExpression keyPattern("[A-Za-z_][A-Za-z0-9_]*"_L1);
        if (!text.isEmpty() && !keyPattern.match(text).hasMatch()) {
            return;
        }
        for (int row = 0; row < model->rowCount(); ++row) {
            if (row != index.row() && model->index(row, 0).data().toString() == text && !text.isEmpty()) {
                return;
            }
        }
        model->setData(index, text, Qt::EditRole);
        emit editFinished(QPersistentModelIndex(index));
        return;
    }

    model->setData(index, text, Qt::EditRole);
    if (!model->index(index.row(), 0).data().toString().isEmpty()) {
        emit editFinished(QPersistentModelIndex(index));
    }
}
