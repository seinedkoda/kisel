#include "ct_list_widget.hpp"

#include <QApplication>
#include <QDesktopServices>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QPushButton>

#include "core/appsystem/app_system.hpp"
#include "core/compatibilitytools/ct_installation_model.hpp"
#include "core/compatibilitytools/ct_installation_process.hpp"
#include "ui/dialogs/compatibilitytools/new_ct_dialog.hpp"
#include "ui/primitives/line.hpp"

using namespace kisel;

CtListWidget::CtListWidget(QWidget* parent)
    : QWidget(parent)
    , m_ctListView(new QListView(this))
    , m_ctInstallTableView(new QTableView(this))
{
    setWindowTitle(tr("Compatibility Tools"));
    setAttribute(Qt::WA_DeleteOnClose);

    auto* layout = new QVBoxLayout(this);

    if (parent == nullptr) {
        auto* listLabel = new QLabel(tr("<h3>Compatibility Tools</h3>"), this);
        layout->addWidget(listLabel);
    }

    auto* installedCtsLabel = new QLabel(tr("Installed"), this);
    layout->addWidget(installedCtsLabel);

    m_ctListView->setModel(CT_MODEL);
    m_ctListView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_ctListView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    layout->addWidget(m_ctListView);
    connect(m_ctListView, &QListView::customContextMenuRequested, this, &CtListWidget::onInstalledListContextMenuRequested);

    layout->addWidget(new Line(this));

    auto* installationProcessLabel = new QLabel(tr("Installation processes"), this);
    layout->addWidget(installationProcessLabel);

    m_ctInstallTableView->setModel(CT_INSTALLATION_MODEL);
    auto* delegate = new ProgressBarDelegate(m_ctInstallTableView);
    m_ctInstallTableView->setItemDelegateForColumn(1, delegate);
    m_ctInstallTableView->resizeColumnsToContents();
    m_ctInstallTableView->horizontalHeader()->setSectionResizeMode(CtModel::NameColumn, QHeaderView::Stretch);
    m_ctInstallTableView->horizontalHeader()->setSectionResizeMode(CtModel::StatusColumn, QHeaderView::ResizeToContents);
    m_ctInstallTableView->verticalHeader()->hide();
    m_ctInstallTableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_ctInstallTableView->setContextMenuPolicy(Qt::CustomContextMenu);
    layout->addWidget(m_ctInstallTableView);
    connect(m_ctInstallTableView, &QListView::customContextMenuRequested, this, &CtListWidget::onInstallationProcessContextMenuRequested);

    auto* addNewCtDialogButton = new QPushButton(QIcon::fromTheme("list-add"), tr("Install a new one"), this);
    connect(addNewCtDialogButton, &QPushButton::clicked, this, &CtListWidget::openAddNewCtDialog);
    layout->addWidget(addNewCtDialogButton);

    connect(CT_INSTALLATION_MODEL, &CtInstallationModel::installationError, this, &CtListWidget::onInstallationError);
}

void CtListWidget::openAddNewCtDialog()
{
    auto* addNewCtDialog = new NewCtDialog(this);
    addNewCtDialog->exec();
}

void CtListWidget::onInstallationError(const QString& errorText)
{
    QMessageBox::critical(this, tr("Installation error"), errorText);
}

void CtListWidget::onInstalledListContextMenuRequested(const QPoint& pos)
{
    const QModelIndexList selectedIndexes = m_ctListView->selectionModel()->selection().indexes();
    const Ct* currentCt = CT_MODEL->ctAtRow(m_ctListView->currentIndex().row());

    QMenu menu(this);

    QAction* openAction = menu.addAction(QIcon::fromTheme("document-open-folder"), tr("Open in files"));
    connect(openAction, &QAction::triggered, this, [currentCt] { QDesktopServices::openUrl(QUrl::fromLocalFile(currentCt->path())); });

    QAction* deleteAction = menu.addAction(QIcon::fromTheme("entry-delete"), tr("Delete"));
    connect(deleteAction, &QAction::triggered, this, [this, selectedIndexes] {
        if (QMessageBox::question(this, tr("Confirmation required"), tr("Delete selected items?")) == QMessageBox::Yes) {
            CT_MODEL->removeIndexes(selectedIndexes);
        }
    });

    menu.exec(m_ctListView->mapToGlobal(pos));
}

void CtListWidget::onInstallationProcessContextMenuRequested(const QPoint& pos)
{
    const QModelIndexList selectedIndexes = m_ctInstallTableView->selectionModel()->selection().indexes();

    QMenu menu(this);

    QAction* stopAction = menu.addAction(QIcon::fromTheme("media-playback-stop"), tr("Cancel"));
    connect(stopAction, &QAction::triggered, this, [this, selectedIndexes] {
        auto answer = QMessageBox::question(this, tr("Confirmation required"), tr("Cancel the selected installation processes?"));
        if (answer == QMessageBox::Yes) {
            CT_INSTALLATION_MODEL->removeIndexes(selectedIndexes);
        }
    });

    menu.exec(m_ctInstallTableView->mapToGlobal(pos));
}

void ProgressBarDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    if (index.column() == CtInstallationModel::StatusColumn) {
        auto status = index.data(CtInstallationModel::StatusRole).value<CtInstallationProcess::Status>();
        if (status == CtInstallationProcess::Downloading) {
            int progress = index.data(CtInstallationModel::ProgressRole).toInt();

            QStyleOptionProgressBar progressBarOption;
            progressBarOption.rect = option.rect.adjusted(4, 4, -4, -4);
            progressBarOption.minimum = 0;
            progressBarOption.maximum = 100;
            progressBarOption.progress = progress;
            progressBarOption.text = QString::number(progress) % "%";
            progressBarOption.textVisible = true;
            progressBarOption.textAlignment = Qt::AlignCenter;

            QApplication::style()->drawControl(QStyle::CE_ProgressBar, &progressBarOption, painter);
            return;
        }
    }
    QStyledItemDelegate::paint(painter, option, index);
}
