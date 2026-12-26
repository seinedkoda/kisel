#include "proton_list_widget.hpp"

#include <QApplication>
#include <QDesktopServices>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMessageBox>
#include <QVBoxLayout>
#include <QPushButton>

#include "core/appsystem/app_system.hpp"
#include "core/compatibilitytools/proton_installation_model.hpp"
#include "core/compatibilitytools/proton_installation_process.hpp"
#include "ui/dialogs/compatibilitytools/new_proton_dialog.hpp"
#include "ui/primitives/line.hpp"

using namespace kisel;

ProtonListWidget::ProtonListWidget(QWidget* parent)
    : QWidget(parent)
    , m_protonListView(new QListView(this))
    , m_protonInstallTableView(new QTableView(this))
{
    setWindowTitle(tr("Compatibility Tools"));
    setAttribute(Qt::WA_DeleteOnClose);

    auto* layout = new QVBoxLayout(this);

    if (parent == nullptr) {
        auto* listLabel = new QLabel(tr("<h3>Compatibility Tools</h3>"), this);
        layout->addWidget(listLabel);
    }

    auto* installedProtonsLabel = new QLabel(tr("Installed"), this);
    layout->addWidget(installedProtonsLabel);

    m_protonListView->setModel(PROTON_MODEL);
    m_protonListView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_protonListView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    layout->addWidget(m_protonListView);
    connect(m_protonListView, &QListView::customContextMenuRequested, this, &ProtonListWidget::onInstalledListContextMenuRequested);

    layout->addWidget(new Line(this));

    auto* installationProcessLabel = new QLabel(tr("Installation processes"), this);
    layout->addWidget(installationProcessLabel);

    m_protonInstallTableView->setModel(PROTON_INSTALLATION_MODEL);
    auto* delegate = new ProgressBarDelegate(m_protonInstallTableView);
    m_protonInstallTableView->setItemDelegateForColumn(1, delegate);
    m_protonInstallTableView->resizeColumnsToContents();
    m_protonInstallTableView->horizontalHeader()->setSectionResizeMode(ProtonModel::NameColumn, QHeaderView::Stretch);
    m_protonInstallTableView->horizontalHeader()->setSectionResizeMode(ProtonModel::StatusColumn, QHeaderView::ResizeToContents);
    m_protonInstallTableView->verticalHeader()->hide();
    m_protonInstallTableView->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_protonInstallTableView->setContextMenuPolicy(Qt::CustomContextMenu);
    layout->addWidget(m_protonInstallTableView);
    connect(m_protonInstallTableView, &QListView::customContextMenuRequested, this, &ProtonListWidget::onInstallationProcessContextMenuRequested);

    auto* addNewProtonDialogButton = new QPushButton(QIcon::fromTheme("list-add"), tr("Install a new one"), this);
    connect(addNewProtonDialogButton, &QPushButton::clicked, this, &ProtonListWidget::openAddNewProtonDialog);
    layout->addWidget(addNewProtonDialogButton);

    connect(PROTON_INSTALLATION_MODEL, &ProtonInstallationModel::installationError, this, &ProtonListWidget::onInstallationError);
}

void ProtonListWidget::openAddNewProtonDialog()
{
    auto* addNewProtonDialog = new NewProtonDialog(this);
    addNewProtonDialog->exec();
}

void ProtonListWidget::onInstallationError(const QString& errorText)
{
    QMessageBox::critical(this, tr("Installation error"), errorText);
}

void ProtonListWidget::onInstalledListContextMenuRequested(const QPoint& pos)
{
    const QModelIndex selectedIndex = m_protonListView->indexAt(pos);
    if (!selectedIndex.isValid()) {
        return;
    }

    const Proton* currentProton = PROTON_MODEL->protonAtRow(selectedIndex.row());
    if (currentProton == nullptr) {
        return;
    }

    const QModelIndexList selectedIndexes = m_protonListView->selectionModel()->selection().indexes();
    QList<QPersistentModelIndex> persistentIndexes;
    for (const QModelIndex& idx : selectedIndexes) {
        if (idx.isValid()) {
            persistentIndexes.append(QPersistentModelIndex(idx));
        }
    }
    const QString protonPath = currentProton->path();

    QMenu menu(this);

    QAction* openAction = menu.addAction(QIcon::fromTheme("document-open-folder"), tr("Open in files"));
    connect(openAction, &QAction::triggered, this, [protonPath] { QDesktopServices::openUrl(QUrl::fromLocalFile(protonPath)); });

    QAction* deleteAction = menu.addAction(QIcon::fromTheme("entry-delete"), tr("Delete"));
    connect(deleteAction, &QAction::triggered, this, [this, persistentIndexes] {
        if (QMessageBox::question(this, tr("Confirmation required"), tr("Delete selected items?")) == QMessageBox::Yes) {
            QModelIndexList currentIndexes;
            for (const QPersistentModelIndex& persistentIndex : persistentIndexes) {
                if (persistentIndex.isValid()) {
                    currentIndexes.append(QModelIndex(persistentIndex));
                }
            }
            PROTON_MODEL->removeIndexes(currentIndexes);
        }
    });

    menu.exec(m_protonListView->mapToGlobal(pos));
}

void ProtonListWidget::onInstallationProcessContextMenuRequested(const QPoint& pos)
{
    const QModelIndexList selectedIndexes = m_protonInstallTableView->selectionModel()->selection().indexes();
    QList<QPersistentModelIndex> persistentIndexes;
    for (const QModelIndex& idx : selectedIndexes) {
        if (idx.isValid()) {
            persistentIndexes.append(QPersistentModelIndex(idx));
        }
    }

    QMenu menu(this);

    QAction* stopAction = menu.addAction(QIcon::fromTheme("media-playback-stop"), tr("Cancel"));
    connect(stopAction, &QAction::triggered, this, [this, persistentIndexes] {
        auto answer = QMessageBox::question(this, tr("Confirmation required"), tr("Cancel the selected installation processes?"));
        if (answer == QMessageBox::Yes) {
            QModelIndexList currentIndexes;
            for (const QPersistentModelIndex& persistentIndex : persistentIndexes) {
                if (persistentIndex.isValid()) {
                    currentIndexes.append(QModelIndex(persistentIndex));
                }
            }
            PROTON_INSTALLATION_MODEL->removeIndexes(currentIndexes);
        }
    });

    menu.exec(m_protonInstallTableView->mapToGlobal(pos));
}

void ProgressBarDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    if (index.column() == ProtonInstallationModel::StatusColumn) {
        auto status = index.data(ProtonInstallationModel::StatusRole).value<ProtonInstallationProcess::Status>();
        if (status == ProtonInstallationProcess::Downloading) {
            int progress = index.data(ProtonInstallationModel::ProgressRole).toInt();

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
