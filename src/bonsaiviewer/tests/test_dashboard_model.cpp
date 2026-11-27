// This file was generated with the assistance of an AI coding tool.
// The Dashboards tree and its JSON (target bonsaiviewer_dashboard_model_tests).
#include "modules/dashboard/ChartCache.h"
#include "modules/dashboard/DashboardModel.h"
#include "modules/dashboard/DashboardStore.h"

#include <cmath>
#include <iostream>
#include <numeric>
#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStandardPaths>

using namespace bonsaiviewer::modules::dashboard;

namespace {

int failures = 0, checks = 0;

void check(bool ok, const QString& what) {
    ++checks;
    if (!ok) {
        ++failures;
        std::cerr << "FAILED: " << what.toStdString() << "\n";
    }
}

ChartDocument chart(const QString& id, const QString& folder, const QString& name) {
    ChartDocument document;
    document.id = id;
    document.folder_id = folder;
    document.definition.name = name;
    document.definition.type = ChartType::PivotTable;
    ChartField rows;
    rows.source = ChartField::Source::IfcBuildingStorey;
    ChartField columns;
    columns.source = ChartField::Source::IfcClass;
    ChartField metric;
    metric.source = ChartField::Source::Property;
    metric.pset = "Qto_WallBaseQuantities";
    metric.property = "NetSideArea";
    document.definition.fields.insert("rows", rows);
    document.definition.fields.insert("columns", columns);
    document.definition.fields.insert("metric", metric);
    document.definition.aggregation = Aggregation::Average;
    document.definition.sort = SortOrder::Ascending;
    document.definition.x_title = "Storeys";
    document.definition.palette = "warm";
    document.definition.bins = 12;
    document.definition.colour_per_bar = true;
    document.definition.display = ValueDisplay::ValueAndPercentage;
    document.definition.target = 250;
    document.definition.text = "Note";
    document.definition.selection.facets.push_back(bonsaiviewer::services::IdsFacet::entity("IFCWALL"));
    return document;
}

DashboardDocument dashboard(const QString& id, const QString& folder, const QString& name, const std::vector<std::vector<QString>>& rows) {
    DashboardDocument document;
    document.id = id;
    document.folder_id = folder;
    document.definition.name = name;
    document.definition.title = name + " title";
    document.definition.subtitle = "A subtitle";
    for (const auto& charts : rows) {
        DashboardRow row;
        row.layout = charts.size() > 1 ? DashboardRow::Layout::TwoOne : DashboardRow::Layout::One;
        row.chart_ids = charts;
        document.definition.rows.push_back(row);
    }
    return document;
}

// root: f1 { c1, d1 [c1 | c1, c3], f2 { c2 } }, c3
DashboardTree sampleTree() {
    DashboardTree tree;
    tree.folders.push_back({"f1", "Folder", ""});
    tree.folders.push_back({"f2", "Sub", "f1"});
    tree.charts.push_back(chart("c1", "f1", "Areas"));
    tree.charts.push_back(chart("c2", "f2", "Counts"));
    tree.charts.push_back(chart("c3", "", "Root chart"));
    tree.dashboards.push_back(dashboard("d1", "f1", "Board", {{"c1"}, {"c1", "c3"}}));
    return tree;
}

} // namespace

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    // The store persists its tree: in a test location, never the user's.
    QStandardPaths::setTestModeEnabled(true);
    const DashboardTree tree = sampleTree();

    // JSON round trip of the whole tree.
    {
        const QJsonObject json = treeToJson(tree);
        DashboardTree back;
        QString error;
        check(treeFromJson(QJsonDocument::fromJson(QJsonDocument(json).toJson()).object(), back, error),
              "the tree reads back");
        check(back.folders.size() == 2 && back.charts.size() == 3 && back.dashboards.size() == 1,
              "every node reads back");
        const ChartDocument* c1 = back.chart("c1");
        check(c1 != nullptr && c1->definition.type == ChartType::PivotTable, "the chart type reads back");
        check(c1 && c1->definition.field("metric").property == "NetSideArea" &&
                  c1->definition.field("metric").pset == "Qto_WallBaseQuantities",
              "a property field reads back");
        check(c1 && c1->definition.field("rows").source == ChartField::Source::IfcBuildingStorey,
              "a category field reads back");
        check(c1 && c1->definition.aggregation == Aggregation::Average && c1->definition.sort == SortOrder::Ascending,
              "the aggregation and the sort read back");
        check(c1 && c1->definition.x_title == "Storeys" && c1->definition.palette == "warm" &&
                  c1->definition.bins == 12 && c1->definition.target == 250 && c1->definition.text == "Note",
              "the options read back");
        check(c1 && c1->definition.colour_per_bar, "the bar colours of a histogram read back");
        check(c1 && c1->definition.display == ValueDisplay::ValueAndPercentage, "the Display option reads back");
        check(c1 && c1->definition.selection.facets.size() == 1 &&
                  c1->definition.selection.facets.front().name.simple == "IFCWALL",
              "the IDS filter reads back");
        const DashboardDocument* d1 = back.dashboard("d1");
        check(d1 && d1->definition.rows.size() == 2 && d1->definition.rows[1].layout == DashboardRow::Layout::TwoOne &&
                  d1->definition.rows[1].chart_ids == std::vector<QString>({"c1", "c3"}),
              "the rows of a dashboard read back");
        check(d1 && d1->definition.subtitle == "A subtitle", "the subtitle reads back");
        check(back.folder("f2") && back.folder("f2")->parent_id == "f1", "the folder parents read back");
    }
    {
        DashboardTree back;
        QString error;
        check(!treeFromJson(QJsonObject{{"format", "bonsaiviewer-table"}}, back, error) && !error.isEmpty(),
              "another format is refused");
        check(!treeFromJson(QJsonObject{{"format", "bonsaiviewer-dashboards"}, {"version", 99}}, back, error),
              "a newer version is refused");
    }
    {
        // Default: one colour for all the bars (a file without the option too).
        ChartDocument plain = chart("p", "", "Plain");
        plain.definition.colour_per_bar = false;
        plain.definition.display = ValueDisplay::Value;
        QJsonObject json = chartToJson(plain);
        check(json["bar_colours"].toString() == "single" && !chartFromJson(json).definition.colour_per_bar,
              "one colour for the bars by default");
        check(json["display"].toString() == "value", "Display is written");
        json.remove("display");
        check(chartFromJson(json).definition.display == ValueDisplay::Value, "a chart saved before Display shows the values");
        json.remove("bar_colours");
        check(!chartFromJson(json).definition.colour_per_bar && !ChartDefinition().colour_per_bar,
              "a chart saved before the option has one colour");
        // The picked values of a Filter Chart are a run state: never written.
        DashboardTree tree;
        tree.dashboards.push_back(dashboard("d", "", "B", {{"p"}}));
        const QStringList keys = dashboardToJson(tree.dashboards.front()).keys();
        check(keys == QStringList({"folder", "id", "name", "rows", "subtitle", "title"}),
              "a dashboard holds no filter values");
    }
    // The layouts of Set Layout.
    {
        using Layout = DashboardRow::Layout;
        const std::vector<std::pair<Layout, std::vector<int>>> expected{
            {Layout::One, {1}}, {Layout::Two, {1, 1}}, {Layout::TwoOne, {2, 1}}, {Layout::OneTwo, {1, 2}}, {Layout::Three, {1, 1, 1}}, {Layout::Four, {1, 1, 1, 1}}, {Layout::OneOneTwo, {1, 1, 2}}, {Layout::OneTwoOne, {1, 2, 1}}, {Layout::TwoOneOne, {2, 1, 1}}};
        check(allLayouts().size() == expected.size(), "nine layouts in the menu");
        QStringList keys;
        for (const auto& [layout, weights] : expected) {
            const QString key = layoutKey(layout);
            keys << key;
            check(DashboardRow::weights(layout) == weights && DashboardRow::capacity(layout) == static_cast<int>(weights.size()),
                  QString("the widths of the layout %1").arg(key));
            check(layoutFromKey(key) == layout && !layoutLabel(layout).isEmpty(), QString("the layout %1 reads back").arg(key));
            // A row of the layout, full, saved and reloaded.
            DashboardDocument board = dashboard("d", "", "B", {});
            DashboardRow row;
            row.layout = layout;
            for (size_t c = 0; c < weights.size(); ++c) {
                row.chart_ids.push_back(QString("c%1").arg(c));
            }
            board.definition.rows.push_back(row);
            const DashboardDocument back =
                dashboardFromJson(QJsonDocument::fromJson(QJsonDocument(dashboardToJson(board)).toJson()).object());
            check(back.definition.rows.size() == 1 && back.definition.rows[0].layout == layout &&
                      back.definition.rows[0].chart_ids == row.chart_ids,
                  QString("a row of the layout %1 is saved and reloaded").arg(key));
            // The cells cover the row in proportion of the widths.
            const auto cells = rowCells(layout, QRectF(0, 0, 1200, 300), 0);
            double covered = 0;
            for (size_t c = 0; c < cells.size(); ++c) {
                covered += cells[c].width();
                check(std::abs(cells[c].width() - 1200.0 * weights[c] / std::accumulate(weights.begin(), weights.end(), 0)) < 1e-6,
                      QString("the cell %1 of the layout %2 has its width").arg(c).arg(key));
            }
            check(std::abs(covered - 1200) < 1e-6, QString("the layout %1 fills the row").arg(key));
        }
        check(keys == QStringList({"1", "2", "2:1", "1:2", "3", "4", "1:1:2", "1:2:1", "2:1:1"}), "the keys of the layouts");
        check(layoutFromKey("5") == Layout::One, "an unknown layout is one chart");
    }
    {
        // A dashboard saved before the new layouts loads as it was.
        const QJsonObject old{{"id", "d"},
                              {"name", "Old"},
                              {"rows", QJsonArray{QJsonObject{{"layout", "1"}, {"charts", QJsonArray{"a"}}}, QJsonObject{{"layout", "2"}, {"charts", QJsonArray{"b", "c"}}}, QJsonObject{{"layout", "2:1"}, {"charts", QJsonArray{"d", "e"}}}}}};
        const auto rows = dashboardFromJson(old).definition.rows;
        check(rows.size() == 3 && rows[0].layout == DashboardRow::Layout::One && rows[1].layout == DashboardRow::Layout::Two &&
                  rows[2].layout == DashboardRow::Layout::TwoOne && rows[2].chart_ids == std::vector<QString>({"d", "e"}),
              "an old dashboard loads with its layouts and charts");
    }
    {
        // Drag and drop on a row: a free place, else the row grows, up to 4.
        DashboardRow row;
        row.layout = DashboardRow::Layout::OneTwoOne;
        row.chart_ids = {"a"};
        check(addToRow(row, "b") && row.layout == DashboardRow::Layout::OneTwoOne && row.chart_ids.size() == 2,
              "a free place keeps the layout");
        check(addToRow(row, "c") && row.layout == DashboardRow::Layout::OneTwoOne, "the last place");
        check(addToRow(row, "d") && row.layout == DashboardRow::Layout::Four && row.chart_ids.size() == 4,
              "a full row of 3 becomes 4 equal charts");
        check(!addToRow(row, "e") && row.chart_ids.size() == 4, "a row holds 4 charts at most");
        DashboardRow one;
        one.chart_ids = {"a"};
        check(addToRow(one, "b") && one.layout == DashboardRow::Layout::Two, "a full row of 1 becomes 2 charts");
        DashboardRow two;
        two.layout = DashboardRow::Layout::TwoOne;
        two.chart_ids = {"a", "b"};
        check(addToRow(two, "c") && two.layout == DashboardRow::Layout::Three, "a full row of 2 becomes 3 equal charts");
    }
    {
        // A row cannot hold more charts than its layout.
        DashboardDocument board = dashboard("d", "", "B", {});
        DashboardRow row;
        row.layout = DashboardRow::Layout::One;
        row.chart_ids = {"a", "b"};
        board.definition.rows.push_back(row);
        const DashboardDocument back = dashboardFromJson(dashboardToJson(board));
        check(back.definition.rows.front().chart_ids.size() == 1, "a one-chart row keeps one chart");
    }

    // Names.
    check(tree.nameTaken("f1", "areas"), "names are unique in a folder, whatever the case");
    check(!tree.nameTaken("f2", "Areas"), "the same name in another folder is free");
    check(!tree.nameTaken("f1", "Areas", "c1"), "a node does not collide with itself");
    check(tree.uniqueName("f1", "Areas") == "Areas 2", "a free name is proposed");

    // Removal.
    {
        DashboardTree copy = tree;
        copy.remove("c1");
        check(copy.chart("c1") == nullptr, "a chart is removed");
        const auto& rows = copy.dashboard("d1")->definition.rows;
        check(rows.size() == 2 && rows[0].chart_ids.empty() && rows[1].chart_ids == std::vector<QString>({"c3"}),
              "a removed chart leaves the rows, the rows stay");
    }
    {
        DashboardTree copy = tree;
        copy.remove("f1");
        check(copy.folders.empty() && copy.dashboards.empty() && copy.charts.size() == 1 && copy.chart("c3"),
              "a folder takes its subtree");
    }
    check(tree.folderIsInSubtree("f2", "f1") && !tree.folderIsInSubtree("f1", "f2"), "the folder subtree");

    // Export of a node.
    {
        const DashboardTree node = extractNode(tree, "f1");
        check(node.folders.size() == 2 && node.folder("f1")->parent_id.isEmpty(), "the exported folder is a root");
        check(node.charts.size() == 3, "the export holds the charts of the subtree and the ones the dashboards show");
        check(node.chart("c3") && node.chart("c3")->folder_id == "f1", "a linked chart goes beside its dashboard");
    }
    {
        const DashboardTree node = extractNode(tree, "d1");
        check(node.dashboards.size() == 1 && node.charts.size() == 2 && node.folders.empty(),
              "a dashboard is exported with its charts");
        check(node.dashboard("d1")->folder_id.isEmpty(), "the exported dashboard is a root");
    }
    {
        const DashboardTree node = extractNode(tree, "c2");
        check(node.charts.size() == 1 && node.chart("c2")->folder_id.isEmpty(), "a chart alone");
    }

    // Import: new ids, references kept, roots in the target folder.
    {
        DashboardTree target = tree;
        const DashboardTree node = extractNode(tree, "d1");
        const auto roots = mergeTree(target, node, "f2");
        check(target.dashboards.size() == 2 && target.charts.size() == 5, "the import adds the nodes");
        check(roots.size() == 3, "the roots of the import");
        const DashboardDocument* imported = nullptr;
        for (const auto& entry : target.dashboards) {
            if (entry.id != "d1") {
                imported = &entry;
            }
        }
        check(imported && imported->folder_id == "f2", "the imported dashboard is in the target folder");
        bool remapped = imported != nullptr;
        for (const auto& row : imported ? imported->definition.rows : std::vector<DashboardRow>{}) {
            for (const QString& id : row.chart_ids) {
                const ChartDocument* linked = target.chart(id);
                remapped = remapped && id != "c1" && id != "c3" && linked && linked->folder_id == "f2";
            }
        }
        check(remapped, "the imported dashboard shows the imported charts");
    }
    {
        DashboardTree target = tree;
        mergeTree(target, extractNode(tree, "c1"), "f1");
        int areas = 0;
        for (const auto& entry : target.charts) {
            if (entry.folder_id == "f1" && entry.definition.name.startsWith("Areas")) {
                ++areas;
            }
        }
        check(areas == 2 && target.nameTaken("f1", "Areas 2"), "an imported name stays unique in its folder");
    }

    // A chart changed in a dashboard: the store says so (before "changed")
    // and the results of the chart are dropped in every dashboard.
    {
        DashboardStore store;
        store.replaceTree(sampleTree());
        ChartCache cache;
        const auto result = std::make_shared<const ChartResult>();
        cache.insert("d1/c1", "sig", result);
        cache.insert("chart/c1", "sig", result);
        cache.insert("d1/c3", "sig", result);
        QStringList order;
        QObject::connect(&store, &DashboardStore::chartChanged, [&](const QString& id) {
            order << "chartChanged:" + id;
            cache.invalidateChart(id);
        });
        QObject::connect(&store, &DashboardStore::changed, [&]() { order << "changed"; });
        ChartDefinition definition = store.tree().chart("c1")->definition;
        definition.type = ChartType::Pie;
        store.updateChart("c1", definition);
        check(order == QStringList({"chartChanged:c1", "changed"}), "a modified chart is signalled before the tree change");
        check(!cache.contains("d1/c1") && !cache.contains("chart/c1") && cache.contains("d1/c3"),
              "its results are dropped in every dashboard, the others kept");
        check(cache.find("d1/c3", "sig") == result && cache.find("d1/c3", "other") == nullptr,
              "a result is found for its signature only");
        order.clear();
        store.removeNode("c3");
        check(order == QStringList({"chartChanged:c3", "changed"}) && cache.size() == 0, "a deleted chart drops its results");
        order.clear();
        store.removeNode("f1");
        check(order.contains("chartChanged:c1") && order.contains("chartChanged:c2"), "a deleted folder signals its charts");
        check(ChartCache::chartOfKey("{d}/{c}") == "{c}" && ChartCache::chartOfKey("chart/{c}") == "{c}", "the chart of a key");
    }

    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
