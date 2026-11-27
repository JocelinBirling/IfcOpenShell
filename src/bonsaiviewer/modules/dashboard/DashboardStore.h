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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDSTORE_H
#define IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDSTORE_H

#include "DashboardModel.h"

#include <QObject>
#include <QString>
#include <vector>

class QTimer;

namespace bonsaiviewer::modules::dashboard {

// BonsaiViewer25 — the Dashboards tree, persisted like the tables
// (BonsaiViewer07): one PersistenceService document (dashboards.json),
// loaded at start-up. The project keeps a copy too (see DashboardsView).
class DashboardStore : public QObject {
    Q_OBJECT

  public:
    explicit DashboardStore(QObject* parent = nullptr);
    ~DashboardStore() override;

    const DashboardTree& tree() const { return tree_; }

    // Mutations emit changed() and persist (the write is debounced).
    QString addFolder(const QString& name, const QString& parent_id);
    void renameFolder(const QString& id, const QString& name);
    // The id of `document` is ignored: returns the new one.
    QString addChart(const ChartDocument& document, const QString& folder_id);
    void updateChart(const QString& id, const ChartDefinition& definition);
    QString addDashboard(const DashboardDocument& document, const QString& folder_id);
    void updateDashboard(const QString& id, const DashboardDefinition& definition);
    // A folder takes its subtree; a chart leaves the dashboards showing it.
    void removeNode(const QString& id);
    // Drag and drop in the tree; empty new_parent is the root. No-op on a cycle.
    void moveNode(const QString& id, const QString& new_parent);
    // The whole tree at once (a project opened with its own dashboards).
    void replaceTree(const DashboardTree& tree);

    // Export (JSON) of a node and its children; Import of such a file into
    // a folder. Import returns the new root ids, empty with `error` set.
    bool exportNode(const QString& id, const QString& file_path, QString& error) const;
    std::vector<QString> importFile(const QString& file_path, const QString& folder_id, QString& error);

  signals:
    // A chart was modified or deleted: its evaluated results are stale.
    // Emitted before changed().
    void chartChanged(const QString& chart_id);
    void changed();

  private:
    void load();
    void save() const;
    void commit();

    DashboardTree tree_;
    QTimer* save_timer_ = nullptr;
};

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDSTORE_H
