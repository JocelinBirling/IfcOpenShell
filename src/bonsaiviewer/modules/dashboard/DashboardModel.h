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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDMODEL_H
#define IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDMODEL_H

#include "Chart.h"

#include <QJsonObject>
#include <QString>
#include <vector>

namespace bonsaiviewer::modules::dashboard {

// BonsaiViewer25 — the Dashboards tree: folders, dashboards and charts.
// Only configurations are stored, never model data.

struct ChartDocument {
    QString id;        // stable within the tree (QUuid)
    QString folder_id; // empty = tree root
    ChartDefinition definition;
};

// One row of a dashboard: one chart on the full width, two side by side
// (50 / 50), or a large one (2/3) and a small one (1/3).
struct DashboardRow {
    enum class Layout {
        One,
        Two,
        TwoOne,
    };
    Layout layout = Layout::One;
    std::vector<QString> chart_ids; // at most capacity(layout)

    static int capacity(Layout layout) { return layout == Layout::One ? 1 : 2; }
};

struct DashboardDefinition {
    QString name;
    QString title;
    QString subtitle;
    std::vector<DashboardRow> rows;
};

struct DashboardDocument {
    QString id;
    QString folder_id;
    DashboardDefinition definition;
};

struct DashboardFolder {
    QString id;
    QString name;
    QString parent_id; // empty = tree root
};

// The whole tree, as stored (dashboards.json, the project) and exchanged
// (Export / Import JSON of a node).
struct DashboardTree {
    std::vector<DashboardFolder> folders;
    std::vector<DashboardDocument> dashboards;
    std::vector<ChartDocument> charts;

    const DashboardFolder* folder(const QString& id) const;
    const DashboardDocument* dashboard(const QString& id) const;
    const ChartDocument* chart(const QString& id) const;
    DashboardDocument* dashboard(const QString& id);
    ChartDocument* chart(const QString& id);
    bool empty() const { return folders.empty() && dashboards.empty() && charts.empty(); }

    // `candidate` is `root` or one of its sub-folders.
    bool folderIsInSubtree(const QString& candidate, const QString& root) const;
    // A chart or dashboard name already used in the folder (by another node).
    bool nameTaken(const QString& folder_id, const QString& name, const QString& except_id = {}) const;
    // "<base>", else "<base> 2", "<base> 3"... free in the folder.
    QString uniqueName(const QString& folder_id, const QString& base) const;
    // Removes a node; a folder takes its subtree, a chart leaves the rows
    // of the dashboards that showed it.
    void remove(const QString& id);
    // Removes a chart from the rows of every dashboard (the rows stay).
    void unlinkChart(const QString& chart_id);
};

QString layoutKey(DashboardRow::Layout layout);
DashboardRow::Layout layoutFromKey(const QString& key);
QString layoutLabel(DashboardRow::Layout layout);

QJsonObject chartToJson(const ChartDocument& chart);
ChartDocument chartFromJson(const QJsonObject& json);
QJsonObject dashboardToJson(const DashboardDocument& dashboard);
DashboardDocument dashboardFromJson(const QJsonObject& json);

// The tree as one JSON object ("format", "version", "folders", "dashboards",
// "charts"). treeFromJson returns false with `error` set on a file that is
// not a dashboards file or comes from a newer version.
QJsonObject treeToJson(const DashboardTree& tree);
bool treeFromJson(const QJsonObject& json, DashboardTree& tree, QString& error);

// Export (JSON) of a node: the node and its children, plus the charts the
// exported dashboards show that are not among them (so the file stands on
// its own). The node becomes a root of the exported tree.
DashboardTree extractNode(const DashboardTree& tree, const QString& node_id);
// Import: adds `imported` under `folder_id` with new ids (references kept
// consistent); its roots go into the folder. Returns the new ids of the roots.
std::vector<QString> mergeTree(DashboardTree& tree, const DashboardTree& imported, const QString& folder_id);

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDMODEL_H
