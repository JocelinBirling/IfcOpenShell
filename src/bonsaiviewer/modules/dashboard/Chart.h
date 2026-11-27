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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_CHART_H
#define IFCINTERFACE_MODULES_DASHBOARD_CHART_H

#include "../../services/IdsBridge.h"

#include <QMap>
#include <QString>
#include <QStringList>
#include <vector>

namespace bonsaiviewer::modules::dashboard {

// BonsaiViewer25 — the chart types (Apache Superset catalogue, phase 1).
enum class ChartType {
    Bubble,
    Histogram,
    BigNumber,
    Gauge,
    Pie,
    TreeMap,
    PivotTable,
    Table,
    Text,
    Filter,
};

// How the values of a metric field are combined over a group of elements.
// Count counts the elements (the metric field may then be empty).
enum class Aggregation {
    Count,
    Sum,
    Average,
    Min,
    Max,
};

enum class SortOrder {
    Descending,
    Ascending,
};

// How the values are shown (labels, tooltips, PDF): the value, its share of
// the total of the chart (one decimal), or both. Presentation only.
enum class ValueDisplay {
    Value,
    Percentage,
    ValueAndPercentage,
};

// One field of a chart: an IFC property (BonsaiViewer26) or a category
// (the IFC class or the spatial structure holding the element).
struct ChartField {
    enum class Source {
        None,
        Property,
        IfcClass,
        IfcSite,
        IfcBuilding,
        IfcBuildingStorey,
    };
    Source source = Source::None;
    QString pset;
    QString property;

    bool isSet() const { return source != Source::None && (source != Source::Property || !property.isEmpty()); }
    // The property name, or the category ("IfcBuildingStorey").
    QString label() const;
    bool operator==(const ChartField& other) const {
        return source == other.source && pset == other.pset && property == other.property;
    }
};

// One input of a chart type: its role key (shared between the types, so a
// type change keeps the fields that still apply), label and constraints.
struct FieldSpec {
    QString role;
    QString label;
    bool numeric = false;  // a metric: only properties that evaluate to a number
    bool required = false; // an optional metric defaults to the element count
};

// A chart: a type, fields bound to IFC properties or categories, an optional
// IDS filter and the display options. Evaluated on all the loaded models.
struct ChartDefinition {
    QString name;
    QString description;
    ChartType type = ChartType::Pie;
    QMap<QString, ChartField> fields; // role -> field
    Aggregation aggregation = Aggregation::Count;
    SortOrder sort = SortOrder::Descending;
    QString x_title; // empty = automatic, derived from the field
    QString y_title;
    QString palette = QStringLiteral("superset");
    int bins = 10; // Histogram
    // Histogram: one colour per bar, else the first colour of the palette
    // for all of them.
    bool colour_per_bar = false;
    ValueDisplay display = ValueDisplay::Value;
    double target = 100; // Gauge: the end of the dial
    QString text;        // Text chart
    // Empty = no filter: all the elements of the loaded models.
    bonsaiviewer::services::IdsBridge::SelectionFields selection;

    ChartField field(const QString& role) const { return fields.value(role); }
};

// The chart types, in catalogue order, and their labels.
std::vector<ChartType> allChartTypes();
QString chartTypeLabel(ChartType type);
QString chartTypeKey(ChartType type);
ChartType chartTypeFromKey(const QString& key, ChartType fallback = ChartType::Pie);
QString aggregationLabel(Aggregation aggregation);
QString aggregationKey(Aggregation aggregation);
Aggregation aggregationFromKey(const QString& key);
QString fieldSourceLabel(ChartField::Source source);
QString valueDisplayLabel(ValueDisplay display);
QString valueDisplayKey(ValueDisplay display);
ValueDisplay valueDisplayFromKey(const QString& key);
// The types where Display applies (not Text, Filter and Big Number).
bool usesValueDisplay(ChartType type);
QString fieldSourceKey(ChartField::Source source);
ChartField::Source fieldSourceFromKey(const QString& key);

// The fields of a chart type, in form order.
std::vector<FieldSpec> fieldSpecs(ChartType type);
// The type has a metric combined with an aggregation.
bool usesAggregation(ChartType type);
// Empty when every required field of the type is set, else what is missing.
QString missingField(const ChartDefinition& definition);

// The predefined colour palettes: ids (saved) and labels.
QStringList paletteIds();
QString paletteLabel(const QString& id);

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_CHART_H
