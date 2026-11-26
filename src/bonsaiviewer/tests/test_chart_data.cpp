// This file was generated with the assistance of an AI coding tool.
// The aggregation of the charts of the dashboards (target bonsaiviewer_chart_data_tests).
#include "modules/dashboard/ChartData.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <QLocale>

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

bool near(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

ChartField property(const QString& pset, const QString& name) {
    ChartField field;
    field.source = ChartField::Source::Property;
    field.pset = pset;
    field.property = name;
    return field;
}

ChartField category(ChartField::Source source) {
    ChartField field;
    field.source = source;
    return field;
}

// Walls and slabs on two storeys, with an area (one text, one missing).
std::vector<ChartRecord> sample() {
    // values: class, storey, area
    return {
        {1, {QString("IfcWall"), QString("Level 1"), 10.0}},
        {2, {QString("IfcWall"), QString("Level 1"), QString("2,5")}},
        {3, {QString("IfcWall"), QString("Level 2"), 4.0}},
        {4, {QString("IfcSlab"), QString("Level 1"), 50.0}},
        {5, {QString("IfcSlab"), QString("Level 2"), QString("n/a")}},
        {6, {QString("IfcDoor"), QString(), QVariant()}},
    };
}

const ChartItem* find(const ChartResult& result, const QString& key, const QString& sub_key = {}) {
    for (const ChartItem& item : result.items) {
        if (item.key == key && item.sub_key == sub_key) {
            return &item;
        }
    }
    return nullptr;
}

} // namespace

int main() {
    QLocale::setDefault(QLocale::c());
    const std::vector<QString> roles{"dimension", "subdimension", "metric"};

    // Numbers.
    check(toNumber(QVariant(3.5)).value_or(-1) == 3.5, "a double is a number");
    check(toNumber(QVariant(qlonglong(7))).value_or(-1) == 7, "an integer is a number");
    check(toNumber(QString(" 2,5 ")).value_or(-1) == 2.5, "a text with a comma decimal is a number");
    check(!toNumber(QString("1.000,5")).has_value(), "a text with both separators is not a number");
    check(!toNumber(QString("abc")).has_value(), "a word is not a number");
    check(!toNumber(QVariant()).has_value(), "no value is not a number");
    check(dimensionLabel(QVariant()) == "(empty)" && dimensionLabel(QString("  ")) == "(empty)",
          "an empty dimension value has a label");

    // Pie by class, count.
    ChartDefinition pie;
    pie.type = ChartType::Pie;
    pie.fields.insert("dimension", category(ChartField::Source::IfcClass));
    {
        const auto r = computeChart(pie, {"dimension"}, {{1, {QString("IfcWall")}}, {2, {QString("IfcWall")}}, {3, {QString("IfcSlab")}}});
        check(r.hasData() && r.items.size() == 2, "the pie has one slice per class");
        check(r.items.front().key == "IfcWall" && r.items.front().count == 2, "descending: the biggest slice first");
        check(r.items.front().objects == std::vector<std::uint32_t>({1, 2}), "a slice keeps its objects");
        check(near(r.total, 3), "the pie total is the element count");
    }
    check(recordRoles(pie) == std::vector<QString>({"dimension"}), "the record roles are the set fields");
    pie.sort = SortOrder::Ascending;
    {
        const auto r = computeChart(pie, {"dimension"}, {{1, {QString("IfcWall")}}, {2, {QString("IfcWall")}}, {3, {QString("IfcSlab")}}});
        check(r.items.front().key == "IfcSlab", "ascending: the smallest slice first");
    }

    // Table by class and storey, sum of the area.
    ChartDefinition table;
    table.type = ChartType::Table;
    table.fields.insert("dimension", category(ChartField::Source::IfcClass));
    table.fields.insert("subdimension", category(ChartField::Source::IfcBuildingStorey));
    table.fields.insert("metric", property("Qto", "Area"));
    table.aggregation = Aggregation::Sum;
    {
        const auto r = computeChart(table, roles, sample());
        check(r.items.size() == 5, "one row per (class, storey)");
        const ChartItem* walls1 = find(r, "IfcWall", "Level 1");
        check(walls1 && near(walls1->values.front(), 12.5) && walls1->count == 2,
              "the sum reads the text numbers");
        const ChartItem* door = find(r, "IfcDoor", "(empty)");
        check(door && near(door->values.front(), 0), "a group without numbers sums to zero");
        check(r.non_numeric == 2, "the elements without a numeric value are counted");
        check(r.items.front().key == "IfcSlab" && r.items.front().sub_key == "Level 1", "sorted on the value");
    }
    table.aggregation = Aggregation::Average;
    {
        const auto r = computeChart(table, roles, sample());
        const ChartItem* walls1 = find(r, "IfcWall", "Level 1");
        check(walls1 && near(walls1->values.front(), 6.25), "the average skips nothing numeric");
    }
    table.aggregation = Aggregation::Max;
    {
        const auto r = computeChart(table, roles, sample());
        check(near(find(r, "IfcWall", "Level 1")->values.front(), 10), "the maximum");
    }
    table.aggregation = Aggregation::Min;
    {
        const auto r = computeChart(table, roles, sample());
        check(near(find(r, "IfcWall", "Level 1")->values.front(), 2.5), "the minimum");
    }

    // Pivot table: rows by storey total, columns sorted.
    ChartDefinition pivot;
    pivot.type = ChartType::PivotTable;
    pivot.fields.insert("rows", category(ChartField::Source::IfcClass));
    pivot.fields.insert("columns", category(ChartField::Source::IfcBuildingStorey));
    {
        const auto r = computeChart(pivot, {"rows", "columns"}, {{1, {QString("IfcWall"), QString("B")}}, {2, {QString("IfcWall"), QString("A")}}, {3, {QString("IfcWall"), QString("A")}}, {4, {QString("IfcSlab"), QString("B")}}});
        check(r.column_keys == QStringList({"A", "B"}), "the pivot columns are sorted");
        check(r.items.front().key == "IfcWall", "the pivot rows follow their total");
        check(find(r, "IfcWall", "A")->count == 2, "a pivot cell counts its elements");
    }

    // Big number and gauge: one value over all the elements.
    ChartDefinition big;
    big.type = ChartType::BigNumber;
    {
        const auto r = computeChart(big, {}, sample());
        check(near(r.total, 6) && r.items.size() == 1 && r.items.front().objects.size() == 6,
              "the big number without a metric counts the elements");
    }
    big.fields.insert("metric", property("Qto", "Area"));
    big.aggregation = Aggregation::Sum;
    {
        const auto r = computeChart(big, {"metric"}, {{1, {10.0}}, {2, {QString("5")}}, {3, {QString("x")}}});
        check(near(r.total, 15) && r.non_numeric == 1, "the big number sums the metric");
    }

    // Histogram: bins over the range, the maximum in the last bin.
    ChartDefinition histogram;
    histogram.type = ChartType::Histogram;
    histogram.fields.insert("value", property("Qto", "Length"));
    histogram.bins = 4;
    {
        const auto r = computeChart(histogram, {"value"}, {{1, {0.0}}, {2, {1.0}}, {3, {2.5}}, {4, {4.0}}, {5, {QString("?")}}});
        check(r.items.size() == 4, "one item per bin");
        check(r.items[0].count == 1 && r.items[1].count == 1 && r.items[2].count == 1 && r.items[3].count == 1,
              "each value in its bin");
        check(near(r.items[0].low, 0) && near(r.items[3].high, 4), "the bins cover the range");
        check(r.non_numeric == 1, "a non-numeric value is skipped");
    }
    {
        const auto r = computeChart(histogram, {"value"}, {{1, {3.0}}, {2, {3.0}}});
        check(r.items.size() == 1 && r.items.front().count == 2, "a single value is one bin");
    }
    {
        const auto r = computeChart(histogram, {"value"}, {{1, {QString("a")}}});
        check(!r.hasData(), "no numeric value: a message");
    }

    // Bubble: one bubble per entity, size defaults to the count.
    ChartDefinition bubble;
    bubble.type = ChartType::Bubble;
    bubble.fields.insert("entity", category(ChartField::Source::IfcClass));
    bubble.fields.insert("x", property("Qto", "Area"));
    bubble.fields.insert("y", property("Qto", "Volume"));
    bubble.fields.insert("group", category(ChartField::Source::IfcBuildingStorey));
    bubble.aggregation = Aggregation::Sum;
    {
        const auto r = computeChart(bubble, recordRoles(bubble), {{1, {QString("IfcWall"), 2.0, 1.0, QString("L1")}}, {2, {QString("IfcWall"), 3.0, 1.0, QString("L1")}}, {3, {QString("IfcSlab"), 9.0, 4.0, QString("L2")}}});
        const ChartItem* walls = find(r, "IfcWall", "L1");
        check(walls && near(walls->values[0], 5) && near(walls->values[1], 2) && near(walls->values[2], 2),
              "the bubble aggregates x, y and counts its size");
        check(r.column_keys == QStringList({"L1", "L2"}), "the colour groups of the bubbles");
    }

    // Filter: values listed alphabetically.
    ChartDefinition filter;
    filter.type = ChartType::Filter;
    filter.sort = SortOrder::Ascending;
    filter.fields.insert("dimension", category(ChartField::Source::IfcBuildingStorey));
    {
        const auto r = computeChart(filter, {"dimension"}, {{1, {QString("B")}}, {2, {QString("A")}}, {3, {QString("B")}}});
        check(r.items.size() == 2 && r.items.front().key == "A", "the filter values are sorted by name");
    }

    // Tree map: groups by total, the sub-groups inside.
    ChartDefinition treemap;
    treemap.type = ChartType::TreeMap;
    treemap.fields.insert("dimension", category(ChartField::Source::IfcBuildingStorey));
    treemap.fields.insert("subdimension", category(ChartField::Source::IfcClass));
    {
        const auto r = computeChart(treemap, {"dimension", "subdimension"}, {{1, {QString("L1"), QString("Wall")}}, {2, {QString("L2"), QString("Wall")}}, {3, {QString("L2"), QString("Slab")}}});
        check(r.column_keys == QStringList({"L2", "L1"}), "the tree map groups by total");
        check(r.items.size() == 3 && r.items.front().key == "L2", "the leaves follow their group");
    }

    // Empty scope and text.
    check(computeChart(pie, {"dimension"}, {}).message == "No element", "no element: a message");
    ChartDefinition text;
    text.type = ChartType::Text;
    check(computeChart(text, {}, {}).hasData(), "a text chart needs no element");

    // Required fields.
    ChartDefinition incomplete;
    incomplete.type = ChartType::Bubble;
    check(!missingField(incomplete).isEmpty(), "a bubble chart needs its fields");
    check(missingField(bubble).isEmpty(), "a complete bubble chart");

    // Clear Selection: the elements holding selected objects, and their objects.
    {
        const auto r = computeChart(pie, {"dimension"}, {{1, {QString("IfcWall")}}, {2, {QString("IfcWall")}}, {3, {QString("IfcSlab")}}, {4, {QString("IfcDoor")}}});
        check(selectedItems(r, {}).empty(), "nothing selected: no element to clear");
        const auto items = selectedItems(r, {2, 4});
        check(items.size() == 2, "the elements holding a selected object");
        auto objects = objectsOfItems(r, items);
        std::sort(objects.begin(), objects.end());
        check(objects == std::vector<std::uint32_t>({1, 2, 4}), "Clear Selection removes all the objects of the selected elements");
        check(objectsOfItems(r, {99}).empty(), "an unknown element has no object");
    }
    // Display: the value, its share of the total (one decimal), or both.
    {
        check(displayValue(ValueDisplay::Value, 12.5, 50) == "12.5", "Display Value");
        check(displayValue(ValueDisplay::Percentage, 12.5, 50) == "25.0 %", "Display Percentage of total, one decimal");
        check(displayValue(ValueDisplay::ValueAndPercentage, 1, 3) == "1 (33.3 %)", "Display Value and percentage");
        check(displayValue(ValueDisplay::Percentage, 5, 0) == "0.0 %", "a zero total gives 0 %");
        // The total of a chart: its items on the filtered scope.
        ChartDefinition shares;
        shares.type = ChartType::Pie;
        shares.fields.insert("dimension", category(ChartField::Source::IfcClass));
        const auto r = computeChart(shares, {"dimension"}, {{1, {QString("IfcWall")}}, {2, {QString("IfcWall")}}, {3, {QString("IfcWall")}}, {4, {QString("IfcSlab")}}});
        check(near(displayTotal(shares, r), 4) && displayValue(ValueDisplay::Percentage, r.items.front().values.front(), displayTotal(shares, r)) == "75.0 %",
              "the share of a slice in the chart");
        const auto filtered = computeChart(shares, {"dimension"}, {{1, {QString("IfcWall")}}, {4, {QString("IfcSlab")}}});
        check(near(displayTotal(shares, filtered), 2), "the total follows the filtered scope");
        const auto bubbles = computeChart(bubble, recordRoles(bubble), {{1, {QString("A"), 1.0, 1.0, QString("g")}}, {2, {QString("A"), 1.0, 1.0, QString("g")}}, {3, {QString("B"), 1.0, 1.0, QString("g")}}});
        check(near(displayTotal(bubble, bubbles), 3), "the total of a bubble chart is its sizes");
        ChartDefinition gauge;
        gauge.type = ChartType::Gauge;
        gauge.target = 200;
        check(near(displayTotal(gauge, ChartResult()), 200), "a gauge shares its target");
        check(!usesValueDisplay(ChartType::Text) && !usesValueDisplay(ChartType::Filter) && !usesValueDisplay(ChartType::BigNumber) &&
                  usesValueDisplay(ChartType::Pie) && usesValueDisplay(ChartType::Gauge),
              "Display applies where a share makes sense");
    }
    check(formatNumber(2.5) == "2.5" && formatNumber(3) == "3" && formatNumber(0.1234) == "0.123",
          "numbers are formatted without trailing zeros");

    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
