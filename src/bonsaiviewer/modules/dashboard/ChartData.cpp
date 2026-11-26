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

#include "ChartData.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <QHash>
#include <QLocale>

namespace bonsaiviewer::modules::dashboard {

namespace {

// The running aggregate of one metric over a group.
struct Accumulator {
    int numeric = 0;
    double sum = 0;
    double min = std::numeric_limits<double>::infinity();
    double max = -std::numeric_limits<double>::infinity();

    void add(double value) {
        ++numeric;
        sum += value;
        min = std::min(min, value);
        max = std::max(max, value);
    }

    double value(Aggregation aggregation, int count) const {
        switch (aggregation) {
        case Aggregation::Count:
            return count;
        case Aggregation::Sum:
            return sum;
        case Aggregation::Average:
            return numeric > 0 ? sum / numeric : 0;
        case Aggregation::Min:
            return numeric > 0 ? min : 0;
        case Aggregation::Max:
            return numeric > 0 ? max : 0;
        }
        return count;
    }
};

struct Group {
    ChartItem item;
    std::vector<Accumulator> metrics;
};

int indexOf(const std::vector<QString>& roles, const QString& role) {
    const auto found = std::find(roles.begin(), roles.end(), role);
    return found == roles.end() ? -1 : static_cast<int>(found - roles.begin());
}

QVariant valueAt(const ChartRecord& record, int index) {
    return index >= 0 && index < static_cast<int>(record.values.size()) ? record.values[index] : QVariant();
}

// Main-value order, ties by key, so equal charts always look the same.
bool before(const ChartItem& a, const ChartItem& b, SortOrder sort) {
    const double va = a.values.empty() ? 0 : a.values.front();
    const double vb = b.values.empty() ? 0 : b.values.front();
    if (va != vb) {
        return sort == SortOrder::Descending ? va > vb : va < vb;
    }
    if (a.key != b.key) {
        return QString::localeAwareCompare(a.key, b.key) < 0;
    }
    return QString::localeAwareCompare(a.sub_key, b.sub_key) < 0;
}

bool keyBefore(const QString& a, const QString& b, SortOrder sort) {
    const int order = QString::localeAwareCompare(a, b);
    return sort == SortOrder::Ascending ? order < 0 : order > 0;
}

void computeHistogram(const ChartDefinition& definition, int value_index, const std::vector<ChartRecord>& records, ChartResult& result) {
    std::vector<std::pair<double, std::uint32_t>> values;
    values.reserve(records.size());
    for (const ChartRecord& record : records) {
        if (const auto number = toNumber(valueAt(record, value_index))) {
            values.emplace_back(*number, record.object_id);
        } else {
            ++result.non_numeric;
        }
    }
    if (values.empty()) {
        result.message = "No numeric value";
        return;
    }
    double low = values.front().first, high = low;
    for (const auto& [value, object] : values) {
        low = std::min(low, value);
        high = std::max(high, value);
    }
    const int bins = high > low ? std::max(1, definition.bins) : 1;
    const double width = bins > 1 ? (high - low) / bins : std::max(1.0, high - low);
    result.items.resize(static_cast<size_t>(bins));
    for (int bin = 0; bin < bins; ++bin) {
        ChartItem& item = result.items[static_cast<size_t>(bin)];
        item.low = low + width * bin;
        item.high = bin == bins - 1 ? std::max(high, item.low) : low + width * (bin + 1);
        item.key = QString("%1 – %2").arg(formatNumber(item.low), formatNumber(item.high));
    }
    for (const auto& [value, object] : values) {
        int bin = bins > 1 ? static_cast<int>(std::floor((value - low) / width)) : 0;
        bin = std::clamp(bin, 0, bins - 1); // the maximum belongs to the last bin
        ChartItem& item = result.items[static_cast<size_t>(bin)];
        ++item.count;
        item.objects.push_back(object);
    }
    for (ChartItem& item : result.items) {
        item.values = {static_cast<double>(item.count)};
    }
}

} // namespace

std::optional<double> toNumber(const QVariant& value) {
    switch (value.typeId()) {
    case QMetaType::Double:
    case QMetaType::Float:
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
        return value.toDouble();
    case QMetaType::QString: {
        const QString trimmed = value.toString().trimmed();
        if (trimmed.isEmpty() || (trimmed.contains('.') && trimmed.contains(','))) {
            return std::nullopt;
        }
        bool ok = false;
        const double number = QString(trimmed).replace(',', '.').toDouble(&ok);
        if (ok && std::isfinite(number)) {
            return number;
        }
        return std::nullopt;
    }
    default:
        return std::nullopt;
    }
}

QString dimensionLabel(const QVariant& value) {
    if (!value.isValid()) {
        return QStringLiteral("(empty)");
    }
    if (const auto number = toNumber(value); number && value.typeId() != QMetaType::QString) {
        return formatNumber(*number);
    }
    const QString text = value.toString().trimmed();
    return text.isEmpty() ? QStringLiteral("(empty)") : text;
}

std::vector<QString> recordRoles(const ChartDefinition& definition) {
    std::vector<QString> roles;
    for (const FieldSpec& spec : fieldSpecs(definition.type)) {
        if (definition.field(spec.role).isSet()) {
            roles.push_back(spec.role);
        }
    }
    return roles;
}

ChartResult computeChart(const ChartDefinition& definition, const std::vector<QString>& roles, const std::vector<ChartRecord>& records) {
    ChartResult result;
    result.element_count = static_cast<int>(records.size());
    if (definition.type == ChartType::Text) {
        return result;
    }
    if (records.empty()) {
        result.message = "No element";
        return result;
    }

    if (definition.type == ChartType::Histogram) {
        computeHistogram(definition, indexOf(roles, "value"), records, result);
        return result;
    }

    // The dimensions (item keys) and metrics (item values) of the type.
    QString key_role, sub_role;
    std::vector<QString> metric_roles;
    switch (definition.type) {
    case ChartType::Bubble:
        key_role = "entity";
        sub_role = "group";
        metric_roles = {"x", "y", "size"};
        break;
    case ChartType::PivotTable:
        key_role = "rows";
        sub_role = "columns";
        metric_roles = {"metric"};
        break;
    case ChartType::TreeMap:
    case ChartType::Table:
        key_role = "dimension";
        sub_role = "subdimension";
        metric_roles = {"metric"};
        break;
    case ChartType::Pie:
        key_role = "dimension";
        metric_roles = {"metric"};
        break;
    case ChartType::Filter:
        key_role = "dimension";
        break;
    case ChartType::BigNumber:
    case ChartType::Gauge:
        metric_roles = {"metric"};
        break;
    default:
        break;
    }
    const int key_index = key_role.isEmpty() ? -1 : indexOf(roles, key_role);
    const int sub_index = sub_role.isEmpty() ? -1 : indexOf(roles, sub_role);
    std::vector<int> metric_index;
    for (const QString& role : metric_roles) {
        metric_index.push_back(indexOf(roles, role));
    }

    // The single pass: one group per distinct (key, sub key).
    std::vector<Group> groups;
    QHash<QString, size_t> group_of;
    for (const ChartRecord& record : records) {
        const QString key = key_index >= 0 ? dimensionLabel(valueAt(record, key_index)) : QString();
        const QString sub_key = sub_index >= 0 ? dimensionLabel(valueAt(record, sub_index)) : QString();
        const QString hash_key = key + QChar(0x1F) + sub_key;
        auto found = group_of.constFind(hash_key);
        size_t at;
        if (found == group_of.constEnd()) {
            at = groups.size();
            group_of.insert(hash_key, at);
            Group group;
            group.item.key = key;
            group.item.sub_key = sub_key;
            group.metrics.resize(metric_index.size());
            groups.push_back(std::move(group));
        } else {
            at = found.value();
        }
        Group& group = groups[at];
        ++group.item.count;
        group.item.objects.push_back(record.object_id);
        bool skipped = false;
        for (size_t m = 0; m < metric_index.size(); ++m) {
            if (metric_index[m] < 0) {
                continue;
            }
            if (const auto number = toNumber(valueAt(record, metric_index[m]))) {
                group.metrics[m].add(*number);
            } else {
                skipped = true;
            }
        }
        if (skipped) {
            ++result.non_numeric;
        }
    }

    for (Group& group : groups) {
        for (size_t m = 0; m < metric_index.size(); ++m) {
            // An unset optional metric (size, metric) is the element count.
            const Aggregation aggregation = metric_index[m] >= 0 ? definition.aggregation : Aggregation::Count;
            group.item.values.push_back(group.metrics[m].value(aggregation, group.item.count));
        }
        if (metric_index.empty()) {
            group.item.values.push_back(group.item.count);
        }
        result.items.push_back(std::move(group.item));
    }

    const SortOrder sort = definition.sort;
    switch (definition.type) {
    case ChartType::BigNumber:
    case ChartType::Gauge:
        result.total = result.items.empty() || result.items.front().values.empty() ? 0
                                                                                   : result.items.front().values.front();
        break;
    case ChartType::Filter:
        std::sort(result.items.begin(), result.items.end(), [sort](const ChartItem& a, const ChartItem& b) { return keyBefore(a.key, b.key, sort); });
        break;
    case ChartType::Bubble:
        // Colour groups in a stable order.
        for (const ChartItem& item : result.items) {
            if (!result.column_keys.contains(item.sub_key)) {
                result.column_keys.append(item.sub_key);
            }
        }
        result.column_keys.sort(Qt::CaseInsensitive);
        std::sort(result.items.begin(), result.items.end(), [](const ChartItem& a, const ChartItem& b) { return before(a, b, SortOrder::Descending); });
        break;
    case ChartType::PivotTable:
    case ChartType::TreeMap: {
        // Rows (pivot) / groups (tree map) by their total, then their cells.
        QHash<QString, double> totals;
        QStringList columns;
        for (const ChartItem& item : result.items) {
            totals[item.key] += item.values.front();
            if (!columns.contains(item.sub_key)) {
                columns.append(item.sub_key);
            }
        }
        std::sort(result.items.begin(), result.items.end(), [&totals, sort](const ChartItem& a, const ChartItem& b) {
            const double ta = totals.value(a.key), tb = totals.value(b.key);
            if (ta != tb) {
                return sort == SortOrder::Descending ? ta > tb : ta < tb;
            }
            if (a.key != b.key) {
                return QString::localeAwareCompare(a.key, b.key) < 0;
            }
            return before(a, b, sort);
        });
        if (definition.type == ChartType::PivotTable) {
            columns.sort(Qt::CaseInsensitive);
            result.column_keys = columns;
        } else {
            for (const ChartItem& item : result.items) {
                if (!result.column_keys.contains(item.key)) {
                    result.column_keys.append(item.key);
                }
            }
        }
        break;
    }
    default:
        std::sort(result.items.begin(), result.items.end(), [sort](const ChartItem& a, const ChartItem& b) { return before(a, b, sort); });
        break;
    }
    for (const ChartItem& item : result.items) {
        if (definition.type != ChartType::BigNumber && definition.type != ChartType::Gauge) {
            result.total += item.values.empty() ? 0 : item.values.front();
        }
    }
    return result;
}

std::unordered_set<int> selectedItems(const ChartResult& result, const std::unordered_set<std::uint32_t>& selection) {
    std::unordered_set<int> items;
    if (selection.empty()) {
        return items;
    }
    for (size_t i = 0; i < result.items.size(); ++i) {
        for (std::uint32_t object : result.items[i].objects) {
            if (selection.count(object) > 0) {
                items.insert(static_cast<int>(i));
                break;
            }
        }
    }
    return items;
}

std::vector<std::uint32_t> objectsOfItems(const ChartResult& result, const std::unordered_set<int>& items) {
    std::vector<std::uint32_t> objects;
    for (int item : items) {
        if (item >= 0 && item < static_cast<int>(result.items.size())) {
            const auto& more = result.items[static_cast<size_t>(item)].objects;
            objects.insert(objects.end(), more.begin(), more.end());
        }
    }
    return objects;
}

double percentOf(double value, double total) {
    return total != 0 ? 100.0 * value / total : 0.0;
}

QString displayValue(ValueDisplay display, double value, double total) {
    const QString percent = QLocale().toString(percentOf(value, total), 'f', 1) + QStringLiteral(" %");
    switch (display) {
    case ValueDisplay::Value:
        return formatNumber(value);
    case ValueDisplay::Percentage:
        return percent;
    case ValueDisplay::ValueAndPercentage:
        return QString("%1 (%2)").arg(formatNumber(value), percent);
    }
    return formatNumber(value);
}

double displayTotal(const ChartDefinition& definition, const ChartResult& result) {
    if (definition.type == ChartType::Gauge) {
        return definition.target;
    }
    // The size of the bubbles (their third value); the main value elsewhere.
    const size_t index = definition.type == ChartType::Bubble ? 2 : 0;
    double total = 0;
    for (const ChartItem& item : result.items) {
        total += index < item.values.size() ? item.values[index] : 0;
    }
    return total;
}

QString formatNumber(double value) {
    const QLocale locale;
    if (std::abs(value - std::round(value)) < 1e-9 && std::abs(value) < 1e15) {
        return locale.toString(static_cast<qlonglong>(std::llround(value)));
    }
    const double magnitude = std::abs(value);
    const int decimals = magnitude >= 100 ? 1 : magnitude >= 1 ? 2
                                                               : 3;
    QString text = locale.toString(value, 'f', decimals);
    const QString point = locale.decimalPoint();
    if (text.contains(point)) {
        while (text.endsWith('0')) {
            text.chop(1);
        }
        if (text.endsWith(point)) {
            text.chop(point.size());
        }
    }
    return text;
}

} // namespace bonsaiviewer::modules::dashboard
