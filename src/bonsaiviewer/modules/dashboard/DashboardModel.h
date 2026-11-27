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
#include <QRectF>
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

// One row of a dashboard: 1 to 4 charts side by side, in one of the
// layouts below (the relative widths of the charts, left to right).
struct DashboardRow {
    enum class Layout {
        One,       // 1
        Two,       // 1 : 1
        TwoOne,    // 2 : 1
        OneTwo,    // 1 : 2
        Three,     // 1 : 1 : 1
        Four,      // 1 : 1 : 1 : 1
        OneOneTwo, // 1 : 1 : 2
        OneTwoOne, // 1 : 2 : 1
        TwoOneOne, // 2 : 1 : 1
    };
    Layout layout = Layout::One;
    std::vector<QString> chart_ids; // at most capacity(layout)

    // The relative widths of the charts of a layout.
    static std::vector<int> weights(Layout layout) {
        switch (layout) {
        case Layout::One:
            return {1};
        case Layout::Two:
            return {1, 1};
        case Layout::TwoOne:
            return {2, 1};
        case Layout::OneTwo:
            return {1, 2};
        case Layout::Three:
            return {1, 1, 1};
        case Layout::Four:
            return {1, 1, 1, 1};
        case Layout::OneOneTwo:
            return {1, 1, 2};
        case Layout::OneTwoOne:
            return {1, 2, 1};
        case Layout::TwoOneOne:
            return {2, 1, 1};
        }
        return {1};
    }
    static int capacity(Layout layout) { return static_cast<int>(weights(layout).size()); }
};

// The cells of a row of `layout` in `row` (screen or PDF), `gap` between two.
inline std::vector<QRectF> rowCells(DashboardRow::Layout layout, const QRectF& row, double gap) {
    const std::vector<int> weights = DashboardRow::weights(layout);
    int total = 0;
    for (int weight : weights) {
        total += weight;
    }
    std::vector<QRectF> cells;
    double x = row.left();
    for (int weight : weights) {
        const double width = row.width() * weight / total;
        cells.emplace_back(x + gap / 2, row.top(), width - gap, row.height());
        x += width;
    }
    return cells;
}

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
// The layouts of the Set Layout menu, in menu order.
std::vector<DashboardRow::Layout> allLayouts();
// A full row receiving one more chart: the layout of equal widths with one
// more place (1 → 2 → 3 → 4). False on a row of 4.
bool growLayout(DashboardRow& row);
// A chart dropped on a row: in a free place, else the row grows (above).
// False on a full row of 4.
bool addToRow(DashboardRow& row, const QString& chart_id);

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
