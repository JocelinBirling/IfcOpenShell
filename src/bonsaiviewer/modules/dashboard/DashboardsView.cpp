// This file was generated with the assistance of an AI coding tool.
/********************************************************************************
 *                                                                              *
 * This file is part of Bonsai.                                                 *
 *                                                                              *
 * Bonsai is free software: you can redistribute it and/or modify               *
 * it under the terms of the GNU General Public License as published by         *
 * the Free Software Foundation, either version 3.0 of the License, or          *
 * (at your option) any later version.                                           *
 *                                                                              *
 ********************************************************************************/

#include "DashboardsView.h"

#include "../../../ifcviewer/Federation.h"
#include "../../../ifcviewer/SceneLoader.h"
#include "../../components/Panel.h"
#include "../../components/SvgIcon.h"
#include "../../services/ContextMenuBuilder.h"
#include "../../services/PopupService.h"
#include "../../SessionState.h"
#include "DashboardStore.h"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QRegularExpression>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QTreeWidgetItemIterator>
#include <QVBoxLayout>

namespace bonsaiviewer::modules::dashboard {

using bonsaiviewer::services::ContextMenuBuilder;
using bonsaiviewer::services::tree::TreeNode;

namespace {

constexpr auto kProjectSection = "bonsaiviewer_dashboards";

QToolButton* makeToolButton(const QString& text, const QString& icon_path, const QString& tooltip, QWidget* parent) {
    auto* button = new QToolButton(parent);
    button->setIcon(components::icons::makeAccentSvgIcon(icon_path));
    button->setIconSize(QSize(16, 16));
    button->setText(text);
    button->setToolTip(tooltip);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setAutoRaise(true);
    return button;
}

QString safeFileName(QString name) {
    name.replace(QRegularExpression(R"([\\/:*?"<>|])"), "_");
    return name.isEmpty() ? QStringLiteral("dashboards") : name;
}

} // namespace

DashboardsView::DashboardsView(components::Panel* panel,
                               SessionState& session,
                               DashboardStore& store,
                               services::IdsBridge& bridge,
                               services::PropertyCatalog& catalog,
                               QObject* parent)
    : TreeDataSource(parent), panel_(panel), session_(session), store_(store), bridge_(bridge), catalog_(catalog) {
    auto* body = new QWidget(panel_);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);
    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(2);
    auto* folder_button = makeToolButton("Folder", ":/icons/folder-plus.svg", "Add a folder (in the selected folder)", body);
    auto* dashboard_button = makeToolButton("Dashboard", ":/icons/dashboard.svg", "Add a dashboard", body);
    auto* chart_button = makeToolButton("Chart", ":/icons/chart-bars.svg", "Add a chart", body);
    auto* import_button = makeToolButton("Import", ":/icons/floppy-disk-arrow-in.svg", "Import a JSON file", body);
    refresh_button_ = makeToolButton("Refresh", ":/icons/refresh-double.svg", "Evaluate again the charts of the displayed dashboard", body);
    for (QToolButton* button : {folder_button, dashboard_button, chart_button, import_button, refresh_button_}) {
        toolbar->addWidget(button);
    }
    toolbar->addStretch(1);
    layout->addLayout(toolbar);
    empty_label_ = new QLabel("No dashboard yet. Right-click to add a folder, a dashboard or a chart.", body);
    empty_label_->setWordWrap(true);
    empty_label_->setAlignment(Qt::AlignCenter);
    layout->addWidget(empty_label_);
    tree_ = new QTreeWidget(body);
    tree_->setHeaderHidden(true);
    tree_->setSelectionMode(QAbstractItemView::SingleSelection);
    layout->addWidget(tree_, 1);
    panel_->addBodyWidget(body);

    tree_panel_ = new services::tree::TreePanelWidget(tree_, this, this);
    connect(&store_, &DashboardStore::changed, this, [this] {
        // The tree is rebuilt from the event loop: a drop in the tree moves
        // the node in the store while QTreeWidget::dropEvent still uses its
        // items, which a rebuild at once would destroy (crash).
        if (!refresh_pending_) {
            refresh_pending_ = true;
            QTimer::singleShot(0, this, [this] {
                refresh_pending_ = false;
                emit nodesChanged();
                if (!select_after_refresh_.isEmpty()) {
                    selectKey(select_after_refresh_);
                    select_after_refresh_.clear();
                }
            });
        }
        updateActions();
        // A change of the dashboards is a change of the project.
        auto* federation = session_.federation();
        if (!restoring_ && federation != nullptr && !federation->filePath().isEmpty()) {
            federation->markDirty();
        }
    });
    connect(folder_button, &QToolButton::clicked, this, [this] { addFolder(targetFolder()); });
    connect(dashboard_button, &QToolButton::clicked, this, [this] { addDashboard(targetFolder()); });
    connect(chart_button, &QToolButton::clicked, this, [this] { addChart(targetFolder()); });
    connect(import_button, &QToolButton::clicked, this, [this] { importFile(targetFolder()); });
    connect(refresh_button_, &QToolButton::clicked, this, &DashboardsView::refreshRequested);
    connect(&session_, &SessionState::modelsChanged, this, &DashboardsView::updateActions);
    // Opening a project loads its models without modelsChanged.
    connect(&session_, &SessionState::modelGeometryReady, this, &DashboardsView::updateActions);
    connect(&session_, &SessionState::projectReset, this, &DashboardsView::updateActions);
    connect(&session_, &SessionState::projectAboutToSave, this, &DashboardsView::saveToProject);
    connect(&session_, &SessionState::projectOpened, this, [this](const QString&) { restoreFromProject(); });

    emit nodesChanged();
    updateActions();
}

EditContext DashboardsView::editContext() const {
    EditContext context{panel_, store_, bridge_, catalog_, {}};
    SessionState* session = &session_;
    context.ifc_path = [session]() -> QString {
        const QString model_id = session->activeModelId();
        const std::uint32_t id = model_id.isEmpty() ? 0 : session->sessionModelIdForModelId(model_id);
        auto* loader = session->loader();
        return loader != nullptr && id != 0 ? loader->filePath(id) : QString();
    };
    return context;
}

QString DashboardsView::editChart(const QString& chart_id, const QString& folder_id) {
    const QString id = dashboard::editChart(editContext(), chart_id, folder_id);
    if (!id.isEmpty()) {
        selectKey(id);
    }
    return id;
}

QString DashboardsView::editDashboard(const QString& dashboard_id, const QString& folder_id) {
    const QString id = dashboard::editDashboard(editContext(), dashboard_id, folder_id);
    if (!id.isEmpty()) {
        selectKey(id);
    }
    return id;
}

std::vector<TreeNode> DashboardsView::nodesIn(const QString& folder_id) const {
    std::vector<TreeNode> nodes;
    const DashboardTree& tree = store_.tree();
    for (const auto& entry : tree.folders) {
        if (entry.parent_id != folder_id) {
            continue;
        }
        TreeNode node;
        node.key = entry.id;
        node.label = entry.name;
        node.icon = ":/icons/folder.svg";
        node.is_folder = true;
        node.accepts_children = true;
        nodes.push_back(node);
    }
    for (const auto& entry : tree.dashboards) {
        if (entry.folder_id != folder_id) {
            continue;
        }
        TreeNode node;
        node.key = entry.id;
        node.label = entry.definition.name;
        node.icon = ":/icons/dashboard.svg";
        node.tooltip = entry.definition.title;
        nodes.push_back(node);
    }
    for (const auto& entry : tree.charts) {
        if (entry.folder_id != folder_id) {
            continue;
        }
        TreeNode node;
        node.key = entry.id;
        node.label = entry.definition.name;
        node.icon = ":/icons/chart-bars.svg";
        node.tooltip = QString("%1%2").arg(chartTypeLabel(entry.definition.type),
                                           entry.definition.description.isEmpty() ? QString()
                                                                                  : "\n" + entry.definition.description);
        nodes.push_back(node);
    }
    return nodes;
}

std::vector<TreeNode> DashboardsView::topLevelNodes() {
    return nodesIn({});
}

std::vector<TreeNode> DashboardsView::childrenOf(const QString& key) {
    return nodesIn(key);
}

void DashboardsView::populateContextMenu(const QString& key, ContextMenuBuilder& menu) {
    const DashboardTree& tree = store_.tree();
    if (key.isEmpty() || tree.folder(key) != nullptr) {
        menu.addItem("add-folder", "Add Folder…", [this, key]() { addFolder(key); });
        menu.addItem("add-dashboard", "Add Dashboard…", [this, key]() { addDashboard(key); });
        menu.addItem("add-chart", "Add Chart…", [this, key]() { addChart(key); });
        if (key.isEmpty()) {
            menu.addSeparator();
            menu.addItem("import", "Import…", [this]() { importFile(QString()); });
            return;
        }
        menu.addSeparator();
        menu.addItem("rename", "Rename…", [this, key]() { renameFolder(key); });
        menu.addItem("export", "Export (JSON)…", [this, key]() { exportNode(key); });
        menu.addSeparator();
        menu.addItem("delete", "Delete", [this, key]() { deleteNode(key); });
        return;
    }
    if (tree.chart(key) != nullptr) {
        menu.addItem("edit", "Edit…", [this, key]() { editChart(key); });
        menu.addItem("show", "Show", [this, key]() { emit showChartRequested(key); });
        menu.addItem("duplicate", "Duplicate", [this, key]() { duplicateChart(key); });
        menu.addItem("export", "Export (JSON)…", [this, key]() { exportNode(key); });
        menu.addSeparator();
        menu.addItem("delete", "Delete", [this, key]() { deleteNode(key); });
        return;
    }
    if (tree.dashboard(key) != nullptr) {
        menu.addItem("edit", "Edit…", [this, key]() { editDashboard(key); });
        menu.addItem("show", "Show", [this, key]() { emit showDashboardRequested(key); });
        menu.addItem("export", "Export (JSON)…", [this, key]() { exportNode(key); });
        menu.addSeparator();
        menu.addItem("delete", "Delete", [this, key]() { deleteNode(key); });
    }
}

void DashboardsView::onVisibilityToggled(const QString&, bool) {
    // The tree has no visibility column.
}

void DashboardsView::onNodeDoubleClicked(const QString& key) {
    // A folder opens and closes with the tree's own double click.
    if (store_.tree().chart(key) != nullptr) {
        emit showChartRequested(key);
    } else if (store_.tree().dashboard(key) != nullptr) {
        emit showDashboardRequested(key);
    }
}

void DashboardsView::onNodeMoved(const QString& key, const QString& new_parent) {
    store_.moveNode(key, new_parent);
}

QString DashboardsView::currentKey() const {
    const QTreeWidgetItem* item = tree_->currentItem();
    return item != nullptr ? item->data(0, Qt::UserRole).toString() : QString();
}

QString DashboardsView::targetFolder() const {
    const QString key = currentKey();
    const DashboardTree& tree = store_.tree();
    if (key.isEmpty() || tree.folder(key) != nullptr) {
        return key;
    }
    if (const ChartDocument* chart = tree.chart(key)) {
        return chart->folder_id;
    }
    if (const DashboardDocument* dashboard = tree.dashboard(key)) {
        return dashboard->folder_id;
    }
    return {};
}

void DashboardsView::selectKey(const QString& key) {
    // A node just added appears with the next rebuild of the tree.
    if (refresh_pending_) {
        select_after_refresh_ = key;
        return;
    }
    for (QTreeWidgetItemIterator it(tree_); *it; ++it) {
        if ((*it)->data(0, Qt::UserRole).toString() == key) {
            tree_->setCurrentItem(*it);
            return;
        }
    }
}

void DashboardsView::addFolder(const QString& parent_id) {
    const QString name = QInputDialog::getText(panel_, "New Folder", "Folder name").trimmed();
    if (!name.isEmpty()) {
        selectKey(store_.addFolder(name, parent_id));
    }
}

void DashboardsView::addDashboard(const QString& folder_id) {
    const QString id = editDashboard({}, folder_id);
    if (!id.isEmpty()) {
        emit showDashboardRequested(id);
    }
}

void DashboardsView::addChart(const QString& folder_id) {
    editChart({}, folder_id);
}

void DashboardsView::renameFolder(const QString& folder_id) {
    const DashboardFolder* folder = store_.tree().folder(folder_id);
    if (folder == nullptr) {
        return;
    }
    const QString name =
        QInputDialog::getText(panel_, "Rename Folder", "Folder name", QLineEdit::Normal, folder->name).trimmed();
    if (!name.isEmpty()) {
        store_.renameFolder(folder_id, name);
    }
}

void DashboardsView::deleteNode(const QString& id) {
    const DashboardTree& tree = store_.tree();
    QString text;
    if (const DashboardFolder* folder = tree.folder(id)) {
        text = QString("Delete the folder “%1” and everything in it?").arg(folder->name);
    } else if (const DashboardDocument* dashboard = tree.dashboard(id)) {
        text = QString("Delete the dashboard “%1”? Its charts stay in the tree.").arg(dashboard->definition.name);
    } else if (const ChartDocument* chart = tree.chart(id)) {
        text = QString("Delete the chart “%1”? The dashboards showing it lose it.").arg(chart->definition.name);
    } else {
        return;
    }
    if (services::popup::confirmation(panel_, text)) {
        store_.removeNode(id);
    }
}

void DashboardsView::duplicateChart(const QString& chart_id) {
    const ChartDocument* chart = store_.tree().chart(chart_id);
    if (chart == nullptr) {
        return;
    }
    ChartDocument copy = *chart;
    copy.definition.name = store_.tree().uniqueName(chart->folder_id, chart->definition.name + " (copy)");
    selectKey(store_.addChart(copy, chart->folder_id));
}

void DashboardsView::exportNode(const QString& id) {
    const DashboardTree& tree = store_.tree();
    QString name;
    if (const DashboardFolder* folder = tree.folder(id)) {
        name = folder->name;
    } else if (const DashboardDocument* dashboard = tree.dashboard(id)) {
        name = dashboard->definition.name;
    } else if (const ChartDocument* chart = tree.chart(id)) {
        name = chart->definition.name;
    }
    const QString path = QFileDialog::getSaveFileName(panel_, "Export (JSON)", safeFileName(name) + ".json", "Dashboard files (*.json)");
    if (path.isEmpty()) {
        return;
    }
    QString error;
    if (!store_.exportNode(id, path, error)) {
        services::popup::information(panel_, QString("Cannot write %1: %2").arg(QFileInfo(path).fileName(), error));
    }
}

void DashboardsView::importFile(const QString& folder_id) {
    const QString path = QFileDialog::getOpenFileName(panel_, "Import (JSON)", {}, "Dashboard files (*.json)");
    if (path.isEmpty()) {
        return;
    }
    QString error;
    const auto roots = store_.importFile(path, folder_id, error);
    if (roots.empty()) {
        services::popup::information(panel_, QString("The file could not be imported: %1").arg(error));
        return;
    }
    selectKey(roots.front());
}

void DashboardsView::updateActions() {
    refresh_button_->setEnabled(!session_.sessionModelIds().isEmpty());
    empty_label_->setVisible(store_.tree().empty());
}

void DashboardsView::saveToProject() {
    Federation* federation = session_.federation();
    if (federation == nullptr) {
        return;
    }
    federation->setExtension(QLatin1String(kProjectSection),
                             store_.tree().empty() ? QJsonValue() : QJsonValue(treeToJson(store_.tree())));
}

// A project saved with its dashboards brings them back: they replace the
// tree (also kept in dashboards.json). A project without any keeps the tree.
void DashboardsView::restoreFromProject() {
    Federation* federation = session_.federation();
    if (federation == nullptr) {
        return;
    }
    const QJsonValue section = federation->extension(QLatin1String(kProjectSection));
    if (!section.isObject()) {
        return;
    }
    DashboardTree tree;
    QString error;
    if (!treeFromJson(section.toObject(), tree, error)) {
        session_.setStatusMessage("Dashboards", QString("The dashboards of the project cannot be read: %1").arg(error));
        return;
    }
    // Reading the project is not a change of it.
    restoring_ = true;
    store_.replaceTree(tree);
    restoring_ = false;
    session_.setStatusMessage("Dashboards", "Dashboards of the project loaded");
}

} // namespace bonsaiviewer::modules::dashboard
