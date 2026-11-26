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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDSVIEW_H
#define IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDSVIEW_H

#include "../../services/TreePanelFramework.h"
#include "EditDialogs.h"

#include <QString>
#include <vector>

class QLabel;
class QToolButton;
class QTreeWidget;

namespace bonsaiviewer {
class SessionState;
}
namespace bonsaiviewer::components {
class Panel;
}

namespace bonsaiviewer::modules::dashboard {

class DashboardStore;

// BonsaiViewer25 — the Dashboards panel: a toolbar (Add Folder, Add
// Dashboard, Add Chart, Import, Refresh) above the B12 tree of folders,
// dashboards and charts, with their right-click menus and drag and drop.
// A double click shows a dashboard or a chart in the Dashboard View. The
// tree is also written into the project (.ifcfed section
// "bonsaiviewer_dashboards") on save, and a project that has one brings
// it back on open.
class DashboardsView : public bonsaiviewer::services::tree::TreeDataSource {
    Q_OBJECT

  public:
    DashboardsView(components::Panel* panel,
                   SessionState& session,
                   DashboardStore& store,
                   bonsaiviewer::services::IdsBridge& bridge,
                   bonsaiviewer::services::PropertyCatalog& catalog,
                   QObject* parent = nullptr);

    QTreeWidget* treeWidget() const { return tree_; }
    // The edition windows, shared with the Dashboard View.
    EditContext editContext() const;
    QString editChart(const QString& chart_id, const QString& folder_id = {});
    QString editDashboard(const QString& dashboard_id, const QString& folder_id = {});

    // tree::TreeDataSource
    std::vector<bonsaiviewer::services::tree::TreeNode> topLevelNodes() override;
    std::vector<bonsaiviewer::services::tree::TreeNode> childrenOf(const QString& key) override;
    void populateContextMenu(const QString& key, bonsaiviewer::services::ContextMenuBuilder& menu) override;
    void onVisibilityToggled(const QString& key, bool visible) override;
    void onNodeDoubleClicked(const QString& key) override;
    void onNodeMoved(const QString& key, const QString& new_parent) override;

  signals:
    void showDashboardRequested(const QString& dashboard_id);
    void showChartRequested(const QString& chart_id);
    void refreshRequested();

  private:
    std::vector<bonsaiviewer::services::tree::TreeNode> nodesIn(const QString& folder_id) const;
    QString currentKey() const;
    // The folder new nodes go into: the selected folder, or the folder of
    // the selected node, or the root.
    QString targetFolder() const;
    void addFolder(const QString& parent_id);
    void addDashboard(const QString& folder_id);
    void addChart(const QString& folder_id);
    void renameFolder(const QString& folder_id);
    void deleteNode(const QString& id);
    void duplicateChart(const QString& chart_id);
    void exportNode(const QString& id);
    void importFile(const QString& folder_id);
    void selectKey(const QString& key);
    void updateActions();
    void saveToProject();
    void restoreFromProject();

    components::Panel* panel_ = nullptr;
    SessionState& session_;
    DashboardStore& store_;
    bonsaiviewer::services::IdsBridge& bridge_;
    bonsaiviewer::services::PropertyCatalog& catalog_;
    QTreeWidget* tree_ = nullptr;
    QLabel* empty_label_ = nullptr;
    QToolButton* refresh_button_ = nullptr;
    bool restoring_ = false;
    bool refresh_pending_ = false;
    QString select_after_refresh_;
    bonsaiviewer::services::tree::TreePanelWidget* tree_panel_ = nullptr;
};

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDSVIEW_H
