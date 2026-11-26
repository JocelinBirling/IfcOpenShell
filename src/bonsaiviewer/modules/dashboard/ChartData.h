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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_CHARTDATA_H
#define IFCINTERFACE_MODULES_DASHBOARD_CHARTDATA_H

#include "Chart.h"

#include <cstdint>
#include <optional>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <unordered_set>
#include <vector>

namespace bonsaiviewer::modules::dashboard {

// BonsaiViewer25 — the aggregation of a chart, independent of the IFC
// access: the evaluator reads the field values of each element once
// (ChartRecord), computeChart groups them in a single pass.

// The values of one element, in the order of the roles given to computeChart.
struct ChartRecord {
    std::uint32_t object_id = 0;
    std::vector<QVariant> values;
};

// One element of a chart (slice, bar, bubble, cell, row...): its keys, its
// values and the objects that compose it (selected / isolated on a click).
struct ChartItem {
    QString key;     // the dimension value; a histogram bin label
    QString sub_key; // the second dimension (tree map, table, pivot column, bubble group)
    // Pie, tree map, table, pivot, filter, histogram, big number: {value};
    // bubble: {x, y, size}.
    std::vector<double> values;
    int count = 0; // elements in the item
    std::vector<std::uint32_t> objects;
    double low = 0, high = 0; // histogram bin range
};

struct ChartResult {
    // A message instead of the chart ("No model loaded", "No element"...).
    QString message;
    std::vector<ChartItem> items;
    // Pivot table: the column keys, in display order. Tree map: the groups.
    QStringList column_keys;
    double total = 0;      // the metric over all the elements (big number, gauge)
    int element_count = 0; // elements in the chart scope
    int non_numeric = 0;   // elements whose metric value is not a number (skipped)

    bool hasData() const { return message.isEmpty(); }
};

// A number, or nothing: numbers stay numbers, texts that read as numbers
// ("." or "," decimals, the AutoConvertTextToNumeric rule of the Table) too.
std::optional<double> toNumber(const QVariant& value);
// The label of a dimension value ("(empty)" for no value).
QString dimensionLabel(const QVariant& value);

// The roles whose values computeChart reads from the records, in order:
// the fields of the chart type that are set.
std::vector<QString> recordRoles(const ChartDefinition& definition);

// Groups the records by the dimensions of the chart, aggregates the metrics
// and sorts the items. `roles` gives the role of each record value.
ChartResult computeChart(const ChartDefinition& definition, const std::vector<QString>& roles, const std::vector<ChartRecord>& records);

// The items holding objects of the 3D selection (highlighted in the chart).
std::unordered_set<int> selectedItems(const ChartResult& result, const std::unordered_set<std::uint32_t>& selection);
// The objects of some items (Clear Selection removes them from the 3D selection).
std::vector<std::uint32_t> objectsOfItems(const ChartResult& result, const std::unordered_set<int>& items);

// A value as Display asks: "12.5", "25.0 %" or "12.5 (25.0 %)"; the share
// is of `total` (the chart's, on its filtered scope), with one decimal.
QString displayValue(ValueDisplay display, double value, double total);
// The share of a value in a total, in percent (0 for a zero total).
double percentOf(double value, double total);
// The total the shares of a chart are taken of: the sum of its items' main
// value (sizes for a bubble chart); the target for a gauge.
double displayTotal(const ChartDefinition& definition, const ChartResult& result);

// The formatted value of a number (no trailing zeros, thousands separators).
QString formatNumber(double value);

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_CHARTDATA_H
