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

#include "DashboardModel.h"

#include <algorithm>
#include <QHash>
#include <QJsonArray>
#include <QSet>
#include <QUuid>

namespace bonsaiviewer::modules::dashboard {

namespace {

constexpr auto kFormat = "bonsaiviewer-dashboards";
constexpr int kFormatVersion = 1;

QString newId() {
    return QUuid::createUuid().toString();
}

QJsonObject fieldToJson(const ChartField& field) {
    QJsonObject json;
    json["source"] = fieldSourceKey(field.source);
    if (field.source == ChartField::Source::Property) {
        json["pset"] = field.pset;
        json["property"] = field.property;
    }
    return json;
}

ChartField fieldFromJson(const QJsonObject& json) {
    ChartField field;
    field.source = fieldSourceFromKey(json["source"].toString());
    field.pset = json["pset"].toString();
    field.property = json["property"].toString();
    return field;
}

} // namespace

const DashboardFolder* DashboardTree::folder(const QString& id) const {
    for (const auto& entry : folders) {
        if (entry.id == id) {
            return &entry;
        }
    }
    return nullptr;
}

const DashboardDocument* DashboardTree::dashboard(const QString& id) const {
    for (const auto& entry : dashboards) {
        if (entry.id == id) {
            return &entry;
        }
    }
    return nullptr;
}

const ChartDocument* DashboardTree::chart(const QString& id) const {
    for (const auto& entry : charts) {
        if (entry.id == id) {
            return &entry;
        }
    }
    return nullptr;
}

DashboardDocument* DashboardTree::dashboard(const QString& id) {
    for (auto& entry : dashboards) {
        if (entry.id == id) {
            return &entry;
        }
    }
    return nullptr;
}

ChartDocument* DashboardTree::chart(const QString& id) {
    for (auto& entry : charts) {
        if (entry.id == id) {
            return &entry;
        }
    }
    return nullptr;
}

bool DashboardTree::folderIsInSubtree(const QString& candidate, const QString& root) const {
    QString current = candidate;
    // The depth bound guards against a cycle in a hand-edited file.
    for (size_t depth = 0; !current.isEmpty() && depth <= folders.size(); ++depth) {
        if (current == root) {
            return true;
        }
        const DashboardFolder* entry = folder(current);
        if (entry == nullptr) {
            return false;
        }
        current = entry->parent_id;
    }
    return false;
}

bool DashboardTree::nameTaken(const QString& folder_id, const QString& name, const QString& except_id) const {
    const QString wanted = name.trimmed();
    for (const auto& entry : charts) {
        if (entry.id != except_id && entry.folder_id == folder_id &&
            entry.definition.name.trimmed().compare(wanted, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    for (const auto& entry : dashboards) {
        if (entry.id != except_id && entry.folder_id == folder_id &&
            entry.definition.name.trimmed().compare(wanted, Qt::CaseInsensitive) == 0) {
            return true;
        }
    }
    return false;
}

QString DashboardTree::uniqueName(const QString& folder_id, const QString& base) const {
    if (!nameTaken(folder_id, base)) {
        return base;
    }
    for (int number = 2;; ++number) {
        const QString candidate = QString("%1 %2").arg(base).arg(number);
        if (!nameTaken(folder_id, candidate)) {
            return candidate;
        }
    }
}

void DashboardTree::unlinkChart(const QString& chart_id) {
    for (auto& entry : dashboards) {
        for (auto& row : entry.definition.rows) {
            row.chart_ids.erase(std::remove(row.chart_ids.begin(), row.chart_ids.end(), chart_id),
                                row.chart_ids.end());
        }
    }
}

void DashboardTree::remove(const QString& id) {
    if (folder(id) != nullptr) {
        QSet<QString> doomed{id};
        bool grew = true;
        while (grew) {
            grew = false;
            for (const auto& entry : folders) {
                if (doomed.contains(entry.parent_id) && !doomed.contains(entry.id)) {
                    doomed.insert(entry.id);
                    grew = true;
                }
            }
        }
        std::vector<QString> charts_gone;
        for (const auto& entry : charts) {
            if (doomed.contains(entry.folder_id)) {
                charts_gone.push_back(entry.id);
            }
        }
        folders.erase(std::remove_if(folders.begin(), folders.end(), [&doomed](const DashboardFolder& entry) { return doomed.contains(entry.id); }),
                      folders.end());
        dashboards.erase(std::remove_if(dashboards.begin(), dashboards.end(), [&doomed](const DashboardDocument& entry) {
                             return doomed.contains(entry.folder_id);
                         }),
                         dashboards.end());
        for (const QString& chart_id : charts_gone) {
            remove(chart_id);
        }
        return;
    }
    if (chart(id) != nullptr) {
        charts.erase(std::remove_if(charts.begin(), charts.end(), [&id](const ChartDocument& entry) { return entry.id == id; }),
                     charts.end());
        unlinkChart(id);
        return;
    }
    dashboards.erase(std::remove_if(dashboards.begin(), dashboards.end(), [&id](const DashboardDocument& entry) { return entry.id == id; }),
                     dashboards.end());
}

QString layoutKey(DashboardRow::Layout layout) {
    switch (layout) {
    case DashboardRow::Layout::One:
        return "1";
    case DashboardRow::Layout::Two:
        return "2";
    case DashboardRow::Layout::TwoOne:
        return "2:1";
    case DashboardRow::Layout::OneTwo:
        return "1:2";
    case DashboardRow::Layout::Three:
        return "3";
    case DashboardRow::Layout::Four:
        return "4";
    case DashboardRow::Layout::OneOneTwo:
        return "1:1:2";
    case DashboardRow::Layout::OneTwoOne:
        return "1:2:1";
    case DashboardRow::Layout::TwoOneOne:
        return "2:1:1";
    }
    return "1";
}

DashboardRow::Layout layoutFromKey(const QString& key) {
    for (DashboardRow::Layout layout : allLayouts()) {
        if (layoutKey(layout) == key) {
            return layout;
        }
    }
    return DashboardRow::Layout::One;
}

QString layoutLabel(DashboardRow::Layout layout) {
    switch (layout) {
    case DashboardRow::Layout::One:
        return "1 Chart";
    case DashboardRow::Layout::Two:
        return "2 Charts (50 / 50)";
    case DashboardRow::Layout::TwoOne:
        return "2:1 (2/3 + 1/3)";
    case DashboardRow::Layout::OneTwo:
        return "1:2 (1/3 + 2/3)";
    case DashboardRow::Layout::Three:
        return "3 Equal Charts";
    case DashboardRow::Layout::Four:
        return "4 Equal Charts";
    case DashboardRow::Layout::OneOneTwo:
        return "1:1:2 (1/4 + 1/4 + 1/2)";
    case DashboardRow::Layout::OneTwoOne:
        return "1:2:1 (1/4 + 1/2 + 1/4)";
    case DashboardRow::Layout::TwoOneOne:
        return "2:1:1 (1/2 + 1/4 + 1/4)";
    }
    return {};
}

std::vector<DashboardRow::Layout> allLayouts() {
    using Layout = DashboardRow::Layout;
    return {Layout::One, Layout::Two, Layout::TwoOne, Layout::OneTwo, Layout::Three, Layout::Four, Layout::OneOneTwo, Layout::OneTwoOne, Layout::TwoOneOne};
}

bool growLayout(DashboardRow& row) {
    switch (DashboardRow::capacity(row.layout)) {
    case 1:
        row.layout = DashboardRow::Layout::Two;
        return true;
    case 2:
        row.layout = DashboardRow::Layout::Three;
        return true;
    case 3:
        row.layout = DashboardRow::Layout::Four;
        return true;
    default:
        return false;
    }
}
bool addToRow(DashboardRow& row, const QString& chart_id) {
    if (static_cast<int>(row.chart_ids.size()) >= DashboardRow::capacity(row.layout) && !growLayout(row)) {
        return false;
    }
    row.chart_ids.push_back(chart_id);
    return true;
}

QJsonObject chartToJson(const ChartDocument& chart) {
    const ChartDefinition& definition = chart.definition;
    QJsonObject json;
    json["id"] = chart.id;
    json["folder"] = chart.folder_id;
    json["name"] = definition.name;
    json["description"] = definition.description;
    json["type"] = chartTypeKey(definition.type);
    QJsonObject fields;
    for (auto it = definition.fields.cbegin(); it != definition.fields.cend(); ++it) {
        if (it.value().isSet()) {
            fields[it.key()] = fieldToJson(it.value());
        }
    }
    json["fields"] = fields;
    json["aggregation"] = aggregationKey(definition.aggregation);
    json["sort"] = definition.sort == SortOrder::Ascending ? "ascending" : "descending";
    json["x_title"] = definition.x_title;
    json["y_title"] = definition.y_title;
    json["palette"] = definition.palette;
    json["bins"] = definition.bins;
    json["bar_colours"] = definition.colour_per_bar ? "per_bar" : "single";
    json["display"] = valueDisplayKey(definition.display);
    json["target"] = definition.target;
    json["text"] = definition.text;
    QJsonArray facets;
    for (const auto& facet : definition.selection.facets) {
        facets.append(facet.toJson());
    }
    json["filter"] = facets;
    return json;
}

ChartDocument chartFromJson(const QJsonObject& json) {
    ChartDocument chart;
    chart.id = json["id"].toString();
    chart.folder_id = json["folder"].toString();
    ChartDefinition& definition = chart.definition;
    definition.name = json["name"].toString();
    definition.description = json["description"].toString();
    definition.type = chartTypeFromKey(json["type"].toString());
    const QJsonObject fields = json["fields"].toObject();
    for (auto it = fields.begin(); it != fields.end(); ++it) {
        const ChartField field = fieldFromJson(it.value().toObject());
        if (field.isSet()) {
            definition.fields.insert(it.key(), field);
        }
    }
    definition.aggregation = aggregationFromKey(json["aggregation"].toString());
    definition.sort = json["sort"].toString() == QLatin1String("ascending") ? SortOrder::Ascending
                                                                            : SortOrder::Descending;
    definition.x_title = json["x_title"].toString();
    definition.y_title = json["y_title"].toString();
    definition.palette = json["palette"].toString(QStringLiteral("superset"));
    definition.bins = std::clamp(json["bins"].toInt(10), 1, 200);
    definition.colour_per_bar = json["bar_colours"].toString() == QLatin1String("per_bar");
    // A chart saved before the option shows the values.
    definition.display = valueDisplayFromKey(json["display"].toString());
    definition.target = json["target"].toDouble(100);
    definition.text = json["text"].toString();
    for (const auto& value : json["filter"].toArray()) {
        definition.selection.facets.push_back(bonsaiviewer::services::IdsFacet::fromJson(value.toObject()));
    }
    return chart;
}

QJsonObject dashboardToJson(const DashboardDocument& dashboard) {
    QJsonObject json;
    json["id"] = dashboard.id;
    json["folder"] = dashboard.folder_id;
    json["name"] = dashboard.definition.name;
    json["title"] = dashboard.definition.title;
    json["subtitle"] = dashboard.definition.subtitle;
    QJsonArray rows;
    for (const auto& row : dashboard.definition.rows) {
        QJsonObject entry;
        entry["layout"] = layoutKey(row.layout);
        QJsonArray charts;
        for (const QString& chart_id : row.chart_ids) {
            charts.append(chart_id);
        }
        entry["charts"] = charts;
        rows.append(entry);
    }
    json["rows"] = rows;
    return json;
}

DashboardDocument dashboardFromJson(const QJsonObject& json) {
    DashboardDocument dashboard;
    dashboard.id = json["id"].toString();
    dashboard.folder_id = json["folder"].toString();
    dashboard.definition.name = json["name"].toString();
    dashboard.definition.title = json["title"].toString();
    dashboard.definition.subtitle = json["subtitle"].toString();
    for (const auto& value : json["rows"].toArray()) {
        const QJsonObject entry = value.toObject();
        DashboardRow row;
        row.layout = layoutFromKey(entry["layout"].toString());
        for (const auto& chart_id : entry["charts"].toArray()) {
            if (static_cast<int>(row.chart_ids.size()) < DashboardRow::capacity(row.layout)) {
                row.chart_ids.push_back(chart_id.toString());
            }
        }
        dashboard.definition.rows.push_back(row);
    }
    return dashboard;
}

QJsonObject treeToJson(const DashboardTree& tree) {
    QJsonObject root;
    root["format"] = QString::fromLatin1(kFormat);
    root["version"] = kFormatVersion;
    QJsonArray folders;
    for (const auto& entry : tree.folders) {
        QJsonObject json;
        json["id"] = entry.id;
        json["name"] = entry.name;
        json["parent"] = entry.parent_id;
        folders.append(json);
    }
    root["folders"] = folders;
    QJsonArray dashboards;
    for (const auto& entry : tree.dashboards) {
        dashboards.append(dashboardToJson(entry));
    }
    root["dashboards"] = dashboards;
    QJsonArray charts;
    for (const auto& entry : tree.charts) {
        charts.append(chartToJson(entry));
    }
    root["charts"] = charts;
    return root;
}

bool treeFromJson(const QJsonObject& json, DashboardTree& tree, QString& error) {
    if (json["format"].toString() != QLatin1String(kFormat)) {
        error = "not a dashboards file";
        return false;
    }
    if (json["version"].toInt(kFormatVersion) > kFormatVersion) {
        error = "the file was written by a newer Bonsai Viewer";
        return false;
    }
    tree = DashboardTree();
    for (const auto& value : json["folders"].toArray()) {
        const QJsonObject entry = value.toObject();
        tree.folders.push_back({entry["id"].toString(), entry["name"].toString(), entry["parent"].toString()});
    }
    for (const auto& value : json["dashboards"].toArray()) {
        tree.dashboards.push_back(dashboardFromJson(value.toObject()));
    }
    for (const auto& value : json["charts"].toArray()) {
        tree.charts.push_back(chartFromJson(value.toObject()));
    }
    // A parent that is not in the file makes the node a root.
    for (auto& entry : tree.folders) {
        if (!entry.parent_id.isEmpty() && (tree.folder(entry.parent_id) == nullptr || entry.parent_id == entry.id)) {
            entry.parent_id.clear();
        }
    }
    for (auto& entry : tree.dashboards) {
        if (tree.folder(entry.folder_id) == nullptr) {
            entry.folder_id.clear();
        }
    }
    for (auto& entry : tree.charts) {
        if (tree.folder(entry.folder_id) == nullptr) {
            entry.folder_id.clear();
        }
    }
    return true;
}

DashboardTree extractNode(const DashboardTree& tree, const QString& node_id) {
    DashboardTree result;
    QSet<QString> folders;
    if (const DashboardFolder* root = tree.folder(node_id)) {
        for (const auto& entry : tree.folders) {
            if (tree.folderIsInSubtree(entry.id, root->id)) {
                DashboardFolder copy = entry;
                if (copy.id == root->id) {
                    copy.parent_id.clear();
                }
                result.folders.push_back(copy);
                folders.insert(copy.id);
            }
        }
    }
    QSet<QString> charts;
    for (const auto& entry : tree.charts) {
        if (entry.id == node_id || folders.contains(entry.folder_id)) {
            ChartDocument copy = entry;
            if (!folders.contains(copy.folder_id)) {
                copy.folder_id.clear();
            }
            result.charts.push_back(copy);
            charts.insert(copy.id);
        }
    }
    for (const auto& entry : tree.dashboards) {
        if (entry.id != node_id && !folders.contains(entry.folder_id)) {
            continue;
        }
        DashboardDocument copy = entry;
        if (!folders.contains(copy.folder_id)) {
            copy.folder_id.clear();
        }
        result.dashboards.push_back(copy);
        // The charts it shows, beside it in the file.
        for (const auto& row : entry.definition.rows) {
            for (const QString& chart_id : row.chart_ids) {
                const ChartDocument* chart = tree.chart(chart_id);
                if (chart == nullptr || charts.contains(chart_id)) {
                    continue;
                }
                ChartDocument linked = *chart;
                linked.folder_id = copy.folder_id;
                result.charts.push_back(linked);
                charts.insert(chart_id);
            }
        }
    }
    return result;
}

std::vector<QString> mergeTree(DashboardTree& tree, const DashboardTree& imported, const QString& folder_id) {
    QHash<QString, QString> ids; // imported id -> new id
    for (const auto& entry : imported.folders) {
        ids.insert(entry.id, newId());
    }
    for (const auto& entry : imported.dashboards) {
        ids.insert(entry.id, newId());
    }
    for (const auto& entry : imported.charts) {
        ids.insert(entry.id, newId());
    }
    const auto parent = [&ids, &folder_id](const QString& old_parent) {
        return old_parent.isEmpty() ? folder_id : ids.value(old_parent, folder_id);
    };

    std::vector<QString> roots;
    for (const auto& entry : imported.folders) {
        DashboardFolder copy = entry;
        copy.id = ids.value(entry.id);
        copy.parent_id = parent(entry.parent_id);
        if (entry.parent_id.isEmpty()) {
            roots.push_back(copy.id);
        }
        tree.folders.push_back(copy);
    }
    for (const auto& entry : imported.charts) {
        ChartDocument copy = entry;
        copy.id = ids.value(entry.id);
        copy.folder_id = parent(entry.folder_id);
        copy.definition.name = tree.uniqueName(copy.folder_id, entry.definition.name);
        if (entry.folder_id.isEmpty()) {
            roots.push_back(copy.id);
        }
        tree.charts.push_back(copy);
    }
    for (const auto& entry : imported.dashboards) {
        DashboardDocument copy = entry;
        copy.id = ids.value(entry.id);
        copy.folder_id = parent(entry.folder_id);
        copy.definition.name = tree.uniqueName(copy.folder_id, entry.definition.name);
        for (auto& row : copy.definition.rows) {
            std::vector<QString> charts;
            for (const QString& chart_id : row.chart_ids) {
                if (ids.contains(chart_id)) {
                    charts.push_back(ids.value(chart_id));
                }
            }
            row.chart_ids = charts;
        }
        if (entry.folder_id.isEmpty()) {
            roots.push_back(copy.id);
        }
        tree.dashboards.push_back(copy);
    }
    return roots;
}

} // namespace bonsaiviewer::modules::dashboard
