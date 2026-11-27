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

#include "Chart.h"

namespace bonsaiviewer::modules::dashboard {

QString ChartField::label() const {
    if (source == Source::Property) {
        return property;
    }
    return fieldSourceLabel(source);
}

std::vector<ChartType> allChartTypes() {
    return {ChartType::Bubble, ChartType::Histogram, ChartType::BigNumber, ChartType::Gauge, ChartType::Pie, ChartType::TreeMap, ChartType::PivotTable, ChartType::Table, ChartType::Text, ChartType::Filter};
}

QString chartTypeLabel(ChartType type) {
    switch (type) {
    case ChartType::Bubble:
        return "Correlation — Bubble Chart";
    case ChartType::Histogram:
        return "Distribution — Histogram";
    case ChartType::BigNumber:
        return "KPI — Big Number";
    case ChartType::Gauge:
        return "KPI — Gauge Chart";
    case ChartType::Pie:
        return "Part of Whole — Pie Chart";
    case ChartType::TreeMap:
        return "Part of Whole — Tree Map";
    case ChartType::PivotTable:
        return "Table — Pivot Table";
    case ChartType::Table:
        return "Table — Table";
    case ChartType::Text:
        return "Text Chart";
    case ChartType::Filter:
        return "Filter Chart";
    }
    return {};
}

QString chartTypeKey(ChartType type) {
    switch (type) {
    case ChartType::Bubble:
        return "bubble";
    case ChartType::Histogram:
        return "histogram";
    case ChartType::BigNumber:
        return "big_number";
    case ChartType::Gauge:
        return "gauge";
    case ChartType::Pie:
        return "pie";
    case ChartType::TreeMap:
        return "tree_map";
    case ChartType::PivotTable:
        return "pivot_table";
    case ChartType::Table:
        return "table";
    case ChartType::Text:
        return "text";
    case ChartType::Filter:
        return "filter";
    }
    return "pie";
}

ChartType chartTypeFromKey(const QString& key, ChartType fallback) {
    for (ChartType type : allChartTypes()) {
        if (chartTypeKey(type) == key) {
            return type;
        }
    }
    return fallback;
}

QString aggregationLabel(Aggregation aggregation) {
    switch (aggregation) {
    case Aggregation::Count:
        return "Count";
    case Aggregation::Sum:
        return "Sum";
    case Aggregation::Average:
        return "Average";
    case Aggregation::Min:
        return "Min";
    case Aggregation::Max:
        return "Max";
    }
    return {};
}

QString aggregationKey(Aggregation aggregation) {
    return aggregationLabel(aggregation).toLower();
}

Aggregation aggregationFromKey(const QString& key) {
    for (Aggregation aggregation :
         {Aggregation::Count, Aggregation::Sum, Aggregation::Average, Aggregation::Min, Aggregation::Max}) {
        if (aggregationKey(aggregation) == key) {
            return aggregation;
        }
    }
    return Aggregation::Count;
}

QString fieldSourceLabel(ChartField::Source source) {
    switch (source) {
    case ChartField::Source::None:
        return "—";
    case ChartField::Source::Property:
        return "Property";
    case ChartField::Source::IfcClass:
        return "IfcClass";
    case ChartField::Source::IfcSite:
        return "IfcSite";
    case ChartField::Source::IfcBuilding:
        return "IfcBuilding";
    case ChartField::Source::IfcBuildingStorey:
        return "IfcBuildingStorey";
    }
    return {};
}

QString valueDisplayLabel(ValueDisplay display) {
    switch (display) {
    case ValueDisplay::Value:
        return "Value";
    case ValueDisplay::Percentage:
        return "Percentage of total";
    case ValueDisplay::ValueAndPercentage:
        return "Value and percentage";
    }
    return {};
}

QString valueDisplayKey(ValueDisplay display) {
    switch (display) {
    case ValueDisplay::Value:
        return "value";
    case ValueDisplay::Percentage:
        return "percentage";
    case ValueDisplay::ValueAndPercentage:
        return "value_percentage";
    }
    return "value";
}

ValueDisplay valueDisplayFromKey(const QString& key) {
    if (key == QLatin1String("percentage")) {
        return ValueDisplay::Percentage;
    }
    if (key == QLatin1String("value_percentage")) {
        return ValueDisplay::ValueAndPercentage;
    }
    return ValueDisplay::Value;
}

bool usesValueDisplay(ChartType type) {
    return type != ChartType::Text && type != ChartType::Filter && type != ChartType::BigNumber;
}

QString fieldSourceKey(ChartField::Source source) {
    switch (source) {
    case ChartField::Source::None:
        return "none";
    case ChartField::Source::Property:
        return "property";
    case ChartField::Source::IfcClass:
        return "class";
    case ChartField::Source::IfcSite:
        return "site";
    case ChartField::Source::IfcBuilding:
        return "building";
    case ChartField::Source::IfcBuildingStorey:
        return "storey";
    }
    return "none";
}

ChartField::Source fieldSourceFromKey(const QString& key) {
    using Source = ChartField::Source;
    for (Source source : {Source::Property, Source::IfcClass, Source::IfcSite, Source::IfcBuilding, Source::IfcBuildingStorey}) {
        if (fieldSourceKey(source) == key) {
            return source;
        }
    }
    return Source::None;
}

std::vector<FieldSpec> fieldSpecs(ChartType type) {
    switch (type) {
    case ChartType::Bubble:
        return {{"entity", "Bubble (one per value)", false, true},
                {"x", "X axis", true, true},
                {"y", "Y axis", true, true},
                {"size", "Bubble size", true, false},
                {"group", "Colour group", false, false}};
    case ChartType::Histogram:
        return {{"value", "Value", true, true}};
    case ChartType::BigNumber:
    case ChartType::Gauge:
        return {{"metric", "Metric", true, false}};
    case ChartType::Pie:
        return {{"dimension", "Slices", false, true}, {"metric", "Metric", true, false}};
    case ChartType::TreeMap:
        return {{"dimension", "Groups", false, true},
                {"subdimension", "Sub-groups", false, false},
                {"metric", "Metric (area)", true, false}};
    case ChartType::PivotTable:
        return {{"rows", "Rows", false, true}, {"columns", "Columns", false, true}, {"metric", "Values", true, false}};
    case ChartType::Table:
        return {{"dimension", "Rows", false, true},
                {"subdimension", "Second grouping", false, false},
                {"metric", "Value", true, false}};
    case ChartType::Text:
        return {};
    case ChartType::Filter:
        return {{"dimension", "Filter on", false, true}};
    }
    return {};
}

bool usesAggregation(ChartType type) {
    for (const FieldSpec& spec : fieldSpecs(type)) {
        if (spec.role == QLatin1String("metric") || spec.role == QLatin1String("x")) {
            return true;
        }
    }
    return false;
}

QString missingField(const ChartDefinition& definition) {
    for (const FieldSpec& spec : fieldSpecs(definition.type)) {
        if (spec.required && !definition.field(spec.role).isSet()) {
            return spec.label;
        }
    }
    return {};
}

QStringList paletteIds() {
    return {"superset", "bold", "pastel", "blues", "warm"};
}

QString paletteLabel(const QString& id) {
    if (id == QLatin1String("bold")) {
        return "Bold";
    }
    if (id == QLatin1String("pastel")) {
        return "Pastel";
    }
    if (id == QLatin1String("blues")) {
        return "Blues";
    }
    if (id == QLatin1String("warm")) {
        return "Warm";
    }
    return "Superset";
}

} // namespace bonsaiviewer::modules::dashboard
