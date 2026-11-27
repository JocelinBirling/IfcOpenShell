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

#include "ChartPainter.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <QFontMetricsF>
#include <QImage>
#include <QLocale>
#include <QPainter>
#include <QPalette>
#include <QtMath>

namespace bonsaiviewer::modules::dashboard {

namespace {

const std::vector<QColor>& paletteColours(const QString& palette) {
    static const std::vector<QColor> superset{
        "#1FA8C9", "#454E7C", "#5AC189", "#FF7F44", "#666666", "#E04355", "#FCC700", "#A868B7", "#3CCCCB", "#A38F79", "#8FD3E4", "#A1A6BD", "#ACE1C4", "#FEC0A1", "#B2B2B2", "#EFA1AA", "#FDE380", "#D3B3DA", "#9EE5E5", "#D1C6BC"};
    static const std::vector<QColor> bold{"#4E79A7", "#F28E2B", "#E15759", "#76B7B2", "#59A14F", "#EDC948", "#B07AA1", "#FF9DA7", "#9C755F", "#BAB0AC"};
    static const std::vector<QColor> pastel{"#A6CEE3", "#B2DF8A", "#FB9A99", "#FDBF6F", "#CAB2D6", "#FFFF99", "#8DD3C7", "#BEBADA", "#FB8072", "#80B1D3"};
    static const std::vector<QColor> blues{"#08306B", "#08519C", "#2171B5", "#4292C6", "#6BAED6", "#9ECAE1", "#C6DBEF", "#DEEBF7"};
    static const std::vector<QColor> warm{"#7F0000", "#B30000", "#D7301F", "#EF6548", "#FC8D59", "#FDBB84", "#FDD49E", "#FEE8C8"};
    if (palette == QLatin1String("bold")) {
        return bold;
    }
    if (palette == QLatin1String("pastel")) {
        return pastel;
    }
    if (palette == QLatin1String("blues")) {
        return blues;
    }
    if (palette == QLatin1String("warm")) {
        return warm;
    }
    return superset;
}

constexpr double kDimmed = 0.3;

// Dimmed when other items hold the 3D selection; lighter when hovered.
QColor shade(QColor colour, int item, const ChartPaintState& state) {
    if (!state.highlighted.empty() && state.highlighted.count(item) == 0) {
        colour.setAlphaF(kDimmed);
    }
    if (item == state.hovered) {
        colour = colour.lighter(115);
    }
    return colour;
}

bool highlighted(int item, const ChartPaintState& state) {
    return state.highlighted.count(item) > 0;
}

// Dark or light text on a fill, a dimmed (translucent) fill seen over the
// background of the chart.
QColor textOn(const QColor& fill, const QColor& background) {
    const double a = fill.alphaF();
    const QColor seen = QColor::fromRgbF(fill.redF() * a + background.redF() * (1 - a),
                                         fill.greenF() * a + background.greenF() * (1 - a),
                                         fill.blueF() * a + background.blueF() * (1 - a));
    return seen.lightnessF() > 0.6 ? QColor(30, 30, 30) : QColor(250, 250, 250);
}

double itemValue(const ChartItem& item, size_t index = 0) {
    return index < item.values.size() ? item.values[index] : 0;
}

void drawCentredText(QPainter& painter, const QRectF& rect, const QString& text, const QColor& colour) {
    painter.setPen(colour);
    painter.drawText(rect, Qt::AlignCenter | Qt::TextWordWrap, text);
}

// A step of 1, 2 or 5 x 10^n giving about `count` ticks over the range.
double niceStep(double range, int count) {
    if (range <= 0) {
        return 1;
    }
    const double raw = range / std::max(1, count);
    const double magnitude = std::pow(10.0, std::floor(std::log10(raw)));
    const double fraction = raw / magnitude;
    const double nice = fraction <= 1 ? 1 : fraction <= 2 ? 2
                                        : fraction <= 5   ? 5
                                                          : 10;
    return nice * magnitude;
}

QString fieldTitle(const ChartDefinition& definition, const QString& role) {
    return definition.field(role).isSet() ? definition.field(role).label() : QString();
}

// The plot area of an XY chart, its axes, ticks and titles.
struct Axes {
    QRectF plot;
    double x_min = 0, x_max = 1, y_min = 0, y_max = 1;

    double x(double value) const {
        return plot.left() + (x_max > x_min ? (value - x_min) / (x_max - x_min) : 0.5) * plot.width();
    }
    double y(double value) const {
        return plot.bottom() - (y_max > y_min ? (value - y_min) / (y_max - y_min) : 0.5) * plot.height();
    }
};

Axes drawAxes(QPainter& painter, const QRectF& rect, double x_min, double x_max, double y_min, double y_max, const QString& x_title, const QString& y_title, bool x_ticks, const ChartTheme& theme) {
    const QFontMetricsF metrics(painter.font());
    const double line = metrics.height();
    // Room for the y tick labels, as wide as the widest one.
    const double y_step = niceStep(y_max - y_min, 4);
    y_min = std::floor(y_min / y_step) * y_step;
    y_max = std::ceil(y_max / y_step) * y_step;
    if (y_max <= y_min) {
        y_max = y_min + y_step;
    }
    double label_width = 0;
    for (double v = y_min; v <= y_max + y_step / 2; v += y_step) {
        label_width = std::max(label_width, metrics.horizontalAdvance(formatNumber(v)));
    }
    const double left = label_width + 8 + (y_title.isEmpty() ? 0 : line + 2);
    const double bottom = (x_ticks ? line + 4 : 4) + (x_title.isEmpty() ? 0 : line + 2);
    Axes axes;
    axes.plot = rect.adjusted(left, line / 2, -10, -bottom);
    axes.x_min = x_min;
    axes.x_max = x_max;
    axes.y_min = y_min;
    axes.y_max = y_max;
    if (axes.plot.width() < 20 || axes.plot.height() < 20) {
        return axes;
    }

    painter.setPen(QPen(theme.grid, 1));
    for (double v = y_min; v <= y_max + y_step / 2; v += y_step) {
        const double y = axes.y(v);
        painter.drawLine(QPointF(axes.plot.left(), y), QPointF(axes.plot.right(), y));
        painter.setPen(theme.muted);
        painter.drawText(QRectF(rect.left(), y - line / 2, left - 6, line), Qt::AlignRight | Qt::AlignVCenter, formatNumber(v));
        painter.setPen(QPen(theme.grid, 1));
    }
    if (x_ticks) {
        const double x_step = niceStep(x_max - x_min, std::max(2, static_cast<int>(axes.plot.width() / 90)));
        const double first = std::ceil(x_min / x_step) * x_step;
        for (double v = first; v <= x_max + x_step / 1000; v += x_step) {
            const double x = axes.x(v);
            painter.setPen(QPen(theme.grid, 1));
            painter.drawLine(QPointF(x, axes.plot.top()), QPointF(x, axes.plot.bottom()));
            painter.setPen(theme.muted);
            painter.drawText(QRectF(x - 45, axes.plot.bottom() + 2, 90, line), Qt::AlignHCenter | Qt::AlignTop, formatNumber(v));
        }
    }
    painter.setPen(QPen(theme.muted, 1));
    painter.drawLine(axes.plot.bottomLeft(), axes.plot.bottomRight());
    painter.drawLine(axes.plot.bottomLeft(), axes.plot.topLeft());
    if (!x_title.isEmpty()) {
        painter.drawText(QRectF(axes.plot.left(), rect.bottom() - line, axes.plot.width(), line), Qt::AlignCenter, metrics.elidedText(x_title, Qt::ElideRight, axes.plot.width()));
    }
    if (!y_title.isEmpty()) {
        painter.save();
        painter.translate(rect.left() + line / 2 + 1, axes.plot.center().y());
        painter.rotate(-90);
        painter.drawText(QRectF(-axes.plot.height() / 2, -line / 2, axes.plot.height(), line), Qt::AlignCenter, metrics.elidedText(y_title, Qt::ElideRight, axes.plot.height()));
        painter.restore();
    }
    return axes;
}

QString axisTitle(const ChartDefinition& definition, char axis) {
    const QString& custom = axis == 'x' ? definition.x_title : definition.y_title;
    if (!custom.isEmpty()) {
        return custom;
    }
    switch (definition.type) {
    case ChartType::Histogram:
        return axis == 'x' ? fieldTitle(definition, "value") : QStringLiteral("Count");
    case ChartType::Bubble:
        return metricLabel(definition, axis == 'x' ? "x" : "y");
    default:
        return {};
    }
}

// --- Pie -------------------------------------------------------------------

std::vector<ChartHit> paintPie(QPainter& painter, const QRectF& rect, const ChartDefinition& definition, const ChartResult& result, const ChartPaintState& state, const ChartTheme& theme) {
    std::vector<ChartHit> hits;
    const double total = std::accumulate(result.items.begin(), result.items.end(), 0.0, [](double sum, const ChartItem& item) { return sum + std::max(0.0, itemValue(item)); });
    if (total <= 0) {
        drawCentredText(painter, rect, "No value to show", theme.muted);
        return hits;
    }
    const QFontMetricsF metrics(painter.font());
    const double line = metrics.height() + 2;
    const bool legend = rect.width() > 260;
    const double legend_width = legend ? std::min(rect.width() * 0.4, 220.0) : 0;
    const QRectF area = rect.adjusted(4, 4, -legend_width - 4, -4);
    const double diameter = std::min(area.width(), area.height());
    const QRectF circle(area.center().x() - diameter / 2, area.center().y() - diameter / 2, diameter, diameter);

    double start = 90;
    for (size_t i = 0; i < result.items.size(); ++i) {
        const int item = static_cast<int>(i);
        const double span = 360.0 * std::max(0.0, itemValue(result.items[i])) / total;
        QPainterPath slice;
        slice.moveTo(circle.center());
        slice.arcTo(circle, start, -span);
        slice.closeSubpath();
        const QColor colour = shade(itemColour(definition, result, item), item, state);
        painter.setPen(QPen(highlighted(item, state) ? theme.accent : theme.background, highlighted(item, state) ? 2 : 1));
        painter.setBrush(colour);
        painter.drawPath(slice);
        if (span >= 18 && diameter > 120) {
            const double middle = qDegreesToRadians(start - span / 2);
            const QPointF at(circle.center().x() + std::cos(middle) * diameter * 0.32,
                             circle.center().y() - std::sin(middle) * diameter * 0.32);
            painter.setPen(textOn(colour, theme.background));
            painter.drawText(QRectF(at.x() - 50, at.y() - line / 2, 100, line), Qt::AlignCenter, displayValue(definition.display, itemValue(result.items[i]), total));
        }
        hits.push_back({slice, item});
        start -= span;
    }
    if (legend) {
        const QRectF legend_rect(rect.right() - legend_width, rect.top() + 4, legend_width - 4, rect.height() - 8);
        const int rows = std::max(1, static_cast<int>(legend_rect.height() / line));
        const int shown = static_cast<int>(result.items.size()) > rows ? rows - 1 : static_cast<int>(result.items.size());
        for (int i = 0; i < shown; ++i) {
            const QRectF row(legend_rect.left(), legend_rect.top() + i * line, legend_rect.width(), line);
            painter.setPen(Qt::NoPen);
            painter.setBrush(shade(itemColour(definition, result, i), i, state));
            painter.drawRect(QRectF(row.left(), row.center().y() - 5, 10, 10));
            painter.setPen(theme.text);
            const QString text = QString("%1 (%2)").arg(result.items[i].key, displayValue(definition.display, itemValue(result.items[i]), total));
            painter.drawText(row.adjusted(14, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, metrics.elidedText(text, Qt::ElideRight, row.width() - 14));
            QPainterPath hit;
            hit.addRect(row);
            hits.push_back({hit, i});
        }
        if (shown < static_cast<int>(result.items.size())) {
            painter.setPen(theme.muted);
            painter.drawText(QRectF(legend_rect.left(), legend_rect.top() + shown * line, legend_rect.width(), line),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             QString("… %1 more").arg(result.items.size() - static_cast<size_t>(shown)));
        }
    }
    return hits;
}

// --- Tree map ----------------------------------------------------------------

// Squarified tree map (Bruls, Huizing, van Wijk): the rectangles of the
// values (sorted, largest first) in `rect`, as square as possible.
std::vector<QRectF> squarify(const std::vector<double>& values, QRectF rect) {
    std::vector<QRectF> out(values.size());
    double remaining = std::accumulate(values.begin(), values.end(), 0.0);
    size_t start = 0;
    while (start < values.size() && remaining > 0 && rect.width() > 0 && rect.height() > 0) {
        const bool horizontal = rect.width() >= rect.height(); // lay the row along the short side
        const double side = horizontal ? rect.height() : rect.width();
        const double scale = rect.width() * rect.height() / remaining;
        const auto worst = [&](size_t from, size_t to) {
            double sum = 0, mx = 0, mn = std::numeric_limits<double>::max();
            for (size_t i = from; i < to; ++i) {
                const double area = values[i] * scale;
                sum += area;
                mx = std::max(mx, area);
                mn = std::min(mn, area);
            }
            if (sum <= 0 || mn <= 0) {
                return std::numeric_limits<double>::max();
            }
            const double s2 = side * side, sum2 = sum * sum;
            return std::max(s2 * mx / sum2, sum2 / (s2 * mn));
        };
        size_t end = start + 1;
        while (end < values.size() && worst(start, end + 1) <= worst(start, end)) {
            ++end;
        }
        double row_sum = 0;
        for (size_t i = start; i < end; ++i) {
            row_sum += values[i] * scale;
        }
        const double thickness = row_sum / side;
        double offset = 0;
        for (size_t i = start; i < end; ++i) {
            const double length = values[i] * scale / thickness;
            out[i] = horizontal ? QRectF(rect.left(), rect.top() + offset, thickness, length)
                                : QRectF(rect.left() + offset, rect.top(), length, thickness);
            offset += length;
        }
        rect = horizontal ? rect.adjusted(thickness, 0, 0, 0) : rect.adjusted(0, thickness, 0, 0);
        for (size_t i = start; i < end; ++i) {
            remaining -= values[i];
        }
        start = end;
    }
    return out;
}

std::vector<ChartHit> paintTreeMap(QPainter& painter, const QRectF& rect, const ChartDefinition& definition, const ChartResult& result, const ChartPaintState& state, const ChartTheme& theme) {
    std::vector<ChartHit> hits;
    // Groups by total (column_keys), then the leaves of each group.
    std::vector<double> group_totals;
    std::vector<std::vector<int>> leaves;
    for (const QString& group : result.column_keys) {
        double total = 0;
        std::vector<int> members;
        for (size_t i = 0; i < result.items.size(); ++i) {
            if (result.items[i].key == group && itemValue(result.items[i]) > 0) {
                total += itemValue(result.items[i]);
                members.push_back(static_cast<int>(i));
            }
        }
        if (total <= 0) {
            continue;
        }
        std::sort(members.begin(), members.end(), [&result](int a, int b) { return itemValue(result.items[a]) > itemValue(result.items[b]); });
        group_totals.push_back(total);
        leaves.push_back(members);
    }
    if (group_totals.empty()) {
        drawCentredText(painter, rect, "No value to show", theme.muted);
        return hits;
    }
    // Largest groups first for the layout.
    std::vector<size_t> order(group_totals.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&group_totals](size_t a, size_t b) { return group_totals[a] > group_totals[b]; });
    std::vector<double> sorted_totals;
    for (size_t g : order) {
        sorted_totals.push_back(group_totals[g]);
    }
    const auto group_rects = squarify(sorted_totals, rect.adjusted(2, 2, -2, -2));
    const QFontMetricsF metrics(painter.font());
    const bool two_levels = definition.field("subdimension").isSet();
    for (size_t o = 0; o < order.size(); ++o) {
        const auto& members = leaves[order[o]];
        std::vector<double> values;
        for (int member : members) {
            values.push_back(itemValue(result.items[member]));
        }
        QRectF group_rect = group_rects[o];
        if (two_levels && group_rect.height() > 3 * metrics.height()) {
            // The group name above its leaves.
            painter.setPen(theme.text);
            painter.drawText(group_rect.adjusted(3, 0, -3, 0).toRect(), Qt::AlignLeft | Qt::AlignTop, metrics.elidedText(result.items[members.front()].key, Qt::ElideRight, group_rect.width() - 6));
            group_rect.adjust(0, metrics.height(), 0, 0);
        }
        const auto leaf_rects = squarify(values, group_rect);
        for (size_t l = 0; l < members.size(); ++l) {
            const int item = members[l];
            const QRectF box = leaf_rects[l];
            const QColor colour = shade(itemColour(definition, result, item), item, state);
            painter.setPen(QPen(highlighted(item, state) ? theme.accent : theme.background, highlighted(item, state) ? 2 : 1));
            painter.setBrush(colour);
            painter.drawRect(box);
            const ChartItem& entry = result.items[static_cast<size_t>(item)];
            if (box.width() > 40 && box.height() > metrics.height() * 2) {
                painter.setPen(textOn(colour, theme.background));
                const QString label = two_levels ? entry.sub_key : entry.key;
                painter.drawText(box.adjusted(4, 2, -4, -2), Qt::AlignLeft | Qt::AlignTop, metrics.elidedText(label, Qt::ElideRight, box.width() - 8) + "\n" + displayValue(definition.display, itemValue(entry), displayTotal(definition, result)));
            }
            QPainterPath hit;
            hit.addRect(box);
            hits.push_back({hit, item});
        }
    }
    return hits;
}

// --- Histogram ---------------------------------------------------------------

std::vector<ChartHit> paintHistogram(QPainter& painter, const QRectF& rect, const ChartDefinition& definition, const ChartResult& result, const ChartPaintState& state, const ChartTheme& theme) {
    std::vector<ChartHit> hits;
    double top = 0;
    for (const ChartItem& item : result.items) {
        top = std::max(top, itemValue(item));
    }
    const double low = result.items.front().low, high = result.items.back().high;
    const Axes axes = drawAxes(painter, rect, low, high > low ? high : low + 1, 0, std::max(1.0, top), axisTitle(definition, 'x'), axisTitle(definition, 'y'), true, theme);
    const double width = axes.plot.width() / static_cast<double>(result.items.size());
    for (size_t i = 0; i < result.items.size(); ++i) {
        const int item = static_cast<int>(i);
        const double y = axes.y(itemValue(result.items[i]));
        const QRectF bar(axes.plot.left() + i * width + 1, y, std::max(1.0, width - 2), axes.plot.bottom() - y);
        painter.setPen(highlighted(item, state) ? QPen(theme.accent, 2) : Qt::NoPen);
        painter.setBrush(shade(itemColour(definition, result, item), item, state));
        painter.drawRect(bar);
        // The whole column is clickable, even over a short bar.
        QPainterPath hit;
        hit.addRect(QRectF(bar.left(), axes.plot.top(), bar.width(), axes.plot.height()));
        hits.push_back({hit, item});
    }
    return hits;
}

// --- Bubble ------------------------------------------------------------------

std::vector<ChartHit> paintBubble(QPainter& painter, const QRectF& rect, const ChartDefinition& definition, const ChartResult& result, const ChartPaintState& state, const ChartTheme& theme) {
    std::vector<ChartHit> hits;
    double x_min = itemValue(result.items.front(), 0), x_max = x_min;
    double y_min = itemValue(result.items.front(), 1), y_max = y_min;
    double size_max = 0;
    for (const ChartItem& item : result.items) {
        x_min = std::min(x_min, itemValue(item, 0));
        x_max = std::max(x_max, itemValue(item, 0));
        y_min = std::min(y_min, itemValue(item, 1));
        y_max = std::max(y_max, itemValue(item, 1));
        size_max = std::max(size_max, itemValue(item, 2));
    }
    const double x_pad = x_max > x_min ? (x_max - x_min) * 0.08 : std::max(1.0, std::abs(x_min) * 0.1);
    const double y_pad = y_max > y_min ? (y_max - y_min) * 0.08 : std::max(1.0, std::abs(y_min) * 0.1);
    const Axes axes = drawAxes(painter, rect, x_min - x_pad, x_max + x_pad, y_min - y_pad, y_max + y_pad, axisTitle(definition, 'x'), axisTitle(definition, 'y'), true, theme);
    const double max_radius = std::max(4.0, std::min(axes.plot.width(), axes.plot.height()) / 10);
    // The largest bubbles first: the small ones stay on top, clickable.
    std::vector<int> order(result.items.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&result](int a, int b) { return itemValue(result.items[a], 2) > itemValue(result.items[b], 2); });
    painter.save();
    painter.setClipRect(axes.plot);
    for (int item : order) {
        const ChartItem& entry = result.items[static_cast<size_t>(item)];
        const double ratio = size_max > 0 ? std::sqrt(std::max(0.0, itemValue(entry, 2)) / size_max) : 1;
        const double radius = std::max(3.0, ratio * max_radius);
        const QPointF centre(axes.x(itemValue(entry, 0)), axes.y(itemValue(entry, 1)));
        QColor colour = shade(itemColour(definition, result, item), item, state);
        if (state.highlighted.empty() || highlighted(item, state)) {
            colour.setAlphaF(0.75);
        }
        painter.setPen(QPen(highlighted(item, state) ? theme.accent : colour.darker(130), highlighted(item, state) ? 2 : 1));
        painter.setBrush(colour);
        painter.drawEllipse(centre, radius, radius);
        QPainterPath hit;
        hit.addEllipse(centre, radius, radius);
        hits.push_back({hit, item});
    }
    painter.restore();
    // The colour groups, top right.
    if (definition.field("group").isSet() && !result.column_keys.isEmpty()) {
        const QFontMetricsF metrics(painter.font());
        double y = axes.plot.top() + 2;
        for (int g = 0; g < result.column_keys.size() && y + metrics.height() < axes.plot.bottom(); ++g) {
            const QString label = metrics.elidedText(result.column_keys[g], Qt::ElideRight, 140);
            const double w = metrics.horizontalAdvance(label);
            painter.setPen(Qt::NoPen);
            painter.setBrush(paletteColour(definition.palette, g));
            painter.drawEllipse(QPointF(axes.plot.right() - w - 12, y + metrics.height() / 2), 4, 4);
            painter.setPen(theme.text);
            painter.drawText(QRectF(axes.plot.right() - w - 4, y, w + 4, metrics.height()), Qt::AlignLeft, label);
            y += metrics.height();
        }
    }
    return hits;
}

// --- Big number and gauge ----------------------------------------------------

std::vector<ChartHit> paintBigNumber(QPainter& painter, const QRectF& rect, const ChartDefinition& definition, const ChartResult& result, const ChartPaintState& state, const ChartTheme& theme) {
    painter.save();
    QFont font = painter.font();
    font.setPixelSize(std::clamp(static_cast<int>(rect.height() / 3), 14, 96));
    font.setBold(true);
    painter.setFont(font);
    const QColor colour = highlighted(0, state) ? theme.accent : theme.text;
    const QRectF value_rect(rect.left(), rect.top(), rect.width(), rect.height() * 0.65);
    painter.setPen(colour);
    painter.drawText(value_rect, Qt::AlignHCenter | Qt::AlignBottom, formatNumber(result.total));
    painter.restore();
    painter.setPen(theme.muted);
    painter.drawText(QRectF(rect.left(), value_rect.bottom() + 4, rect.width(), rect.height() * 0.3),
                     Qt::AlignHCenter | Qt::AlignTop,
                     QString("%1 — %2 element(s)").arg(metricLabel(definition)).arg(result.element_count));
    QPainterPath hit;
    hit.addRect(rect);
    return {{hit, 0}};
}

std::vector<ChartHit> paintGauge(QPainter& painter, const QRectF& rect, const ChartDefinition& definition, const ChartResult& result, const ChartPaintState& state, const ChartTheme& theme) {
    const QFontMetricsF metrics(painter.font());
    // The half dial, its thickness (width / 9) and three lines of text fit the height.
    const double width = std::min(rect.width() - 16, (rect.height() - 8 - 3 * metrics.height()) / (0.5 + 1.0 / 18));
    if (width < 40) {
        return {};
    }
    const double thickness = std::max(8.0, width / 9);
    const QRectF dial(rect.center().x() - width / 2, rect.top() + 8 + thickness / 2, width, width);
    const QRectF arc_rect = dial.adjusted(thickness / 2, thickness / 2, -thickness / 2, -thickness / 2);
    const double ratio = definition.target != 0 ? std::clamp(result.total / definition.target, 0.0, 1.0) : 0;
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(theme.grid, thickness, Qt::SolidLine, Qt::FlatCap));
    painter.drawArc(arc_rect, 180 * 16, -180 * 16);
    QColor colour = shade(paletteColour(definition.palette, 0), 0, state);
    painter.setPen(QPen(highlighted(0, state) ? theme.accent : colour, thickness, Qt::SolidLine, Qt::FlatCap));
    painter.drawArc(arc_rect, 180 * 16, static_cast<int>(-180 * 16 * ratio));

    const double base = dial.top() + width / 2;
    QFont font = painter.font();
    font.setPixelSize(std::clamp(static_cast<int>(width / 7), 12, 48));
    font.setBold(true);
    painter.save();
    painter.setFont(font);
    painter.setPen(theme.text);
    painter.drawText(QRectF(dial.left(), base - QFontMetricsF(font).height(), dial.width(), QFontMetricsF(font).height()),
                     Qt::AlignCenter,
                     displayValue(definition.display, result.total, definition.target));
    painter.restore();
    painter.setPen(theme.muted);
    painter.drawText(QRectF(rect.left(), base + 2, rect.width(), metrics.height()), Qt::AlignCenter, QString("%1 % of the target %2").arg(QLocale().toString(percentOf(result.total, definition.target), 'f', 1), formatNumber(definition.target)));
    painter.drawText(QRectF(rect.left(), base + 2 + metrics.height(), rect.width(), metrics.height()), Qt::AlignCenter, metricLabel(definition));
    QPainterPath hit;
    hit.addRect(QRectF(dial.left(), dial.top() - thickness / 2, dial.width(), width / 2 + thickness));
    return {{hit, 0}};
}

// The rows of a list that show in `capacity` lines: on screen a window that
// scrolls, in the PDF the first ones and a line "… N more". `first` is the
// first row, `shown` the number of rows drawn, `more` the rows left out.
struct RowWindow {
    int first = 0;
    int shown = 0;
    int more = 0;
};

RowWindow rowWindow(int count, int capacity, const ChartPaintState& state, int* max_first_row) {
    RowWindow window;
    if (count <= capacity) {
        window.shown = count;
        return window;
    }
    if (state.scroll) {
        const int max_first = count - capacity;
        if (max_first_row != nullptr) {
            *max_first_row = max_first;
        }
        window.first = std::clamp(state.first_row, 0, max_first);
        window.shown = capacity;
        return window;
    }
    window.shown = std::max(0, capacity - 1);
    window.more = count - window.shown;
    return window;
}

// A thin scroll bar on the right edge of `track`.
void drawScrollBar(QPainter& painter, const QRectF& track, int first, int visible, int total, const ChartTheme& theme) {
    if (total <= visible || track.height() < 10) {
        return;
    }
    const QRectF bar(track.right() - 4, track.top(), 4, track.height());
    painter.fillRect(bar, theme.grid);
    const double length = std::max(12.0, bar.height() * visible / total);
    const double top = bar.top() + (bar.height() - length) * first / std::max(1, total - visible);
    QColor thumb = theme.muted;
    thumb.setAlphaF(0.7);
    painter.fillRect(QRectF(bar.left(), top, bar.width(), length), thumb);
}

// --- Tables ------------------------------------------------------------------

void drawCell(QPainter& painter, const QRectF& cell, const QString& text, Qt::Alignment alignment, const QColor& colour, const QFontMetricsF& metrics) {
    painter.setPen(colour);
    painter.drawText(cell.adjusted(4, 0, -4, 0), alignment | Qt::AlignVCenter, metrics.elidedText(text, Qt::ElideRight, cell.width() - 8));
}

std::vector<ChartHit> paintTable(QPainter& painter, const QRectF& rect, const ChartDefinition& definition, const ChartResult& result, const ChartPaintState& state, const ChartTheme& theme, int* max_first_row) {
    std::vector<ChartHit> hits;
    const QFontMetricsF metrics(painter.font());
    const double row_height = metrics.height() + 6;
    const bool second = definition.field("subdimension").isSet();
    const bool metric = definition.field("metric").isSet() && definition.aggregation != Aggregation::Count;
    QStringList headers{fieldTitle(definition, "dimension")};
    if (second) {
        headers << fieldTitle(definition, "subdimension");
    }
    if (metric) {
        headers << metricLabel(definition);
    }
    headers << "Count";
    const double column = (rect.width() - 14) / headers.size();
    QFont bold = painter.font();
    bold.setBold(true);
    painter.save();
    painter.setFont(bold);
    for (int c = 0; c < headers.size(); ++c) {
        drawCell(painter, QRectF(rect.left() + 14 + c * column, rect.top(), column, row_height), headers[c], c >= headers.size() - (metric ? 2 : 1) ? Qt::AlignRight : Qt::AlignLeft, theme.text, metrics);
    }
    painter.restore();
    painter.setPen(theme.grid);
    painter.drawLine(QPointF(rect.left(), rect.top() + row_height), QPointF(rect.right(), rect.top() + row_height));
    const int capacity = std::max(0, static_cast<int>((rect.height() - row_height) / row_height));
    const int count = static_cast<int>(result.items.size());
    const RowWindow window = rowWindow(count, capacity, state, max_first_row);
    for (int line = 0; line < window.shown; ++line) {
        const int i = window.first + line;
        const ChartItem& entry = result.items[static_cast<size_t>(i)];
        const QRectF row(rect.left(), rect.top() + row_height * (line + 1), rect.width() - 6, row_height);
        if (highlighted(i, state) || i == state.hovered) {
            QColor back = theme.accent;
            back.setAlphaF(highlighted(i, state) ? 0.25 : 0.12);
            painter.fillRect(row, back);
        }
        painter.fillRect(QRectF(row.left() + 2, row.center().y() - 4, 8, 8), shade(itemColour(definition, result, i), i, state));
        QStringList cells{entry.key};
        if (second) {
            cells << entry.sub_key;
        }
        // Display applies to the value column: the metric, else the count.
        const double total = displayTotal(definition, result);
        if (metric) {
            cells << displayValue(definition.display, itemValue(entry), total);
            cells << QString::number(entry.count);
        } else {
            cells << displayValue(definition.display, entry.count, total);
        }
        const QColor colour = !state.highlighted.empty() && !highlighted(i, state) ? theme.muted : theme.text;
        for (int c = 0; c < cells.size(); ++c) {
            drawCell(painter, QRectF(row.left() + 14 + c * column, row.top(), column, row_height), cells[c], c >= cells.size() - (metric ? 2 : 1) ? Qt::AlignRight : Qt::AlignLeft, colour, metrics);
        }
        QPainterPath hit;
        hit.addRect(row);
        hits.push_back({hit, i});
    }
    if (window.more > 0) {
        painter.setPen(theme.muted);
        painter.drawText(QRectF(rect.left() + 4, rect.top() + row_height * (window.shown + 1), rect.width(), row_height),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QString("… %1 more rows").arg(window.more));
    }
    if (state.scroll) {
        drawScrollBar(painter, QRectF(rect.left(), rect.top() + row_height, rect.width(), row_height * capacity), window.first, capacity, count, theme);
    }
    return hits;
}

std::vector<ChartHit> paintPivot(QPainter& painter, const QRectF& rect, const ChartDefinition& definition, const ChartResult& result, const ChartPaintState& state, const ChartTheme& theme, int* max_first_row) {
    std::vector<ChartHit> hits;
    const QFontMetricsF metrics(painter.font());
    const double row_height = metrics.height() + 6;
    QStringList rows;
    for (const ChartItem& item : result.items) {
        if (!rows.contains(item.key)) {
            rows.append(item.key);
        }
    }
    const QStringList& columns = result.column_keys;
    const double header_width = std::min(rect.width() * 0.3, 160.0);
    const int column_count = static_cast<int>(columns.size()) + 1; // + Total
    const double column = std::max(40.0, (rect.width() - 6 - header_width) / column_count);
    const int fit_columns = std::max(1, static_cast<int>((rect.width() - header_width) / column));
    const int shown_columns = std::min(column_count, fit_columns);
    QFont bold = painter.font();
    bold.setBold(true);
    painter.save();
    painter.setFont(bold);
    drawCell(painter, QRectF(rect.left(), rect.top(), header_width, row_height), fieldTitle(definition, "rows") + " / " + fieldTitle(definition, "columns"), Qt::AlignLeft, theme.muted, metrics);
    for (int c = 0; c < shown_columns; ++c) {
        const bool total = c == column_count - 1 || (c == shown_columns - 1 && shown_columns < column_count);
        drawCell(painter, QRectF(rect.left() + header_width + c * column, rect.top(), column, row_height), total ? QStringLiteral("Total") : columns[c], Qt::AlignRight, theme.text, metrics);
    }
    painter.restore();
    painter.setPen(theme.grid);
    painter.drawLine(QPointF(rect.left(), rect.top() + row_height), QPointF(rect.right(), rect.top() + row_height));

    const int capacity = std::max(0, static_cast<int>((rect.height() - row_height) / row_height));
    const RowWindow window = rowWindow(static_cast<int>(rows.size()), capacity, state, max_first_row);
    for (int line = 0; line < window.shown; ++line) {
        const int r = window.first + line;
        const double top = rect.top() + row_height * (line + 1);
        drawCell(painter, QRectF(rect.left(), top, header_width, row_height), rows[r], Qt::AlignLeft, theme.text, metrics);
        double total = 0;
        for (size_t i = 0; i < result.items.size(); ++i) {
            const ChartItem& entry = result.items[i];
            if (entry.key != rows[r]) {
                continue;
            }
            total += itemValue(entry);
            const int c = static_cast<int>(columns.indexOf(entry.sub_key));
            if (c < 0 || c >= shown_columns - 1) {
                continue;
            }
            const int item = static_cast<int>(i);
            const QRectF cell(rect.left() + header_width + c * column, top, column, row_height);
            painter.fillRect(cell.adjusted(1, 1, -1, -1), shade(itemColour(definition, result, item), item, state));
            if (highlighted(item, state)) {
                painter.setPen(QPen(theme.accent, 2));
                painter.setBrush(Qt::NoBrush);
                painter.drawRect(cell.adjusted(1, 1, -1, -1));
            }
            drawCell(painter, cell, displayValue(definition.display, itemValue(entry), displayTotal(definition, result)), Qt::AlignRight, textOn(shade(itemColour(definition, result, item), item, state), theme.background), metrics);
            QPainterPath hit;
            hit.addRect(cell);
            hits.push_back({hit, item});
        }
        painter.save();
        painter.setFont(bold);
        drawCell(painter, QRectF(rect.left() + header_width + (shown_columns - 1) * column, top, column, row_height), displayValue(definition.display, total, displayTotal(definition, result)), Qt::AlignRight, theme.text, metrics);
        painter.restore();
    }
    if (window.more > 0) {
        painter.setPen(theme.muted);
        painter.drawText(QRectF(rect.left() + 4, rect.top() + row_height * (window.shown + 1), rect.width(), row_height),
                         Qt::AlignLeft | Qt::AlignVCenter,
                         QString("… %1 more rows").arg(window.more));
    }
    if (state.scroll) {
        drawScrollBar(painter, QRectF(rect.left(), rect.top() + row_height, rect.width(), row_height * capacity), window.first, capacity, static_cast<int>(rows.size()), theme);
    }
    if (shown_columns < column_count) {
        painter.setPen(theme.muted);
        painter.drawText(rect.adjusted(0, 0, -4, 0), Qt::AlignRight | Qt::AlignBottom, QString("%1 columns not shown").arg(column_count - shown_columns));
    }
    return hits;
}

// --- Filter and text ---------------------------------------------------------

std::vector<ChartHit> paintFilter(QPainter& painter, const QRectF& rect, const ChartDefinition& definition, const ChartResult& result, const ChartPaintState& state, const ChartTheme& theme, int* max_first_row) {
    std::vector<ChartHit> hits;
    const QFontMetricsF metrics(painter.font());
    const double row_height = metrics.height() + 6;
    painter.setPen(theme.muted);
    painter.drawText(QRectF(rect.left() + 4, rect.top(), rect.width() - 8, row_height), Qt::AlignLeft | Qt::AlignVCenter, state.checked.isEmpty() ? QString("%1: all values (click to filter the dashboard)").arg(fieldTitle(definition, "dimension")) : QString("%1: %2 value(s) picked").arg(fieldTitle(definition, "dimension")).arg(state.checked.size()));
    // As many columns as fit, 160 px each at least.
    const int columns = std::max(1, static_cast<int>(rect.width() / 180));
    // The values fill the lines from left to right; the lines scroll.
    const int lines = std::max(1, static_cast<int>((rect.height() - row_height) / row_height));
    const int count = static_cast<int>(result.items.size());
    const int line_count = (count + columns - 1) / columns;
    const RowWindow window = rowWindow(line_count, lines, state, max_first_row);
    const int first = window.first * columns;
    // Room for the scroll bar on the right.
    const double cell_width = (rect.width() - (state.scroll && line_count > lines ? 6 : 0)) / columns;
    const int last = window.more > 0 ? std::max(0, lines * columns - 1) : std::min(count, first + window.shown * columns);
    for (int i = first; i < last; ++i) {
        const ChartItem& entry = result.items[static_cast<size_t>(i)];
        const int line = (i - first) / columns;
        const QRectF row(rect.left() + ((i - first) % columns) * cell_width, rect.top() + row_height * (1 + line), cell_width, row_height);
        const bool checked = state.checked.contains(entry.key);
        if (i == state.hovered || highlighted(i, state)) {
            QColor back = theme.accent;
            back.setAlphaF(highlighted(i, state) ? 0.25 : 0.12);
            painter.fillRect(row, back);
        }
        const QRectF box(row.left() + 4, row.center().y() - 6, 12, 12);
        painter.setPen(QPen(theme.muted, 1));
        painter.setBrush(checked ? QBrush(paletteColour(definition.palette, 0)) : QBrush(Qt::NoBrush));
        painter.drawRect(box);
        if (checked) {
            painter.setPen(QPen(textOn(paletteColour(definition.palette, 0), theme.background), 2));
            painter.drawLine(QPointF(box.left() + 2.5, box.center().y()), QPointF(box.center().x() - 1, box.bottom() - 3));
            painter.drawLine(QPointF(box.center().x() - 1, box.bottom() - 3), QPointF(box.right() - 2, box.top() + 3));
        }
        const QString count_text = QString::number(entry.count);
        const double count_width = metrics.horizontalAdvance(count_text) + 8;
        drawCell(painter, QRectF(row.left() + 18, row.top(), row.width() - 18 - count_width, row.height()), entry.key, Qt::AlignLeft, theme.text, metrics);
        drawCell(painter, QRectF(row.right() - count_width - 4, row.top(), count_width, row.height()), count_text, Qt::AlignRight, theme.muted, metrics);
        QPainterPath hit;
        hit.addRect(row);
        hits.push_back({hit, i});
    }
    if (window.more > 0) {
        painter.setPen(theme.muted);
        painter.drawText(rect.adjusted(4, 0, -4, 0), Qt::AlignRight | Qt::AlignBottom, QString("… %1 more values").arg(count - last));
    }
    if (state.scroll) {
        drawScrollBar(painter, QRectF(rect.left(), rect.top() + row_height, rect.width(), row_height * lines), window.first, lines, line_count, theme);
    }
    return hits;
}

void paintText(QPainter& painter, const QRectF& rect, const ChartDefinition& definition, const ChartTheme& theme) {
    painter.save();
    QFont font = painter.font();
    // A font set in pixels (the PDF, the previews) has no point size.
    if (font.pixelSize() > 0) {
        font.setPixelSize(std::max(1, static_cast<int>(std::lround(font.pixelSize() * 1.15))));
    } else {
        font.setPointSizeF(font.pointSizeF() * 1.15);
    }
    painter.setFont(font);
    painter.setPen(theme.text);
    painter.drawText(rect.adjusted(8, 8, -8, -8), Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, definition.text.isEmpty() ? QStringLiteral("(no text)") : definition.text);
    painter.restore();
}

} // namespace

ChartTheme ChartTheme::screen(const QPalette& palette) {
    ChartTheme theme;
    theme.text = palette.color(QPalette::WindowText);
    theme.muted = palette.color(QPalette::PlaceholderText);
    theme.background = palette.color(QPalette::Base);
    theme.grid = theme.text;
    theme.grid.setAlphaF(0.15);
    theme.accent = palette.color(QPalette::Highlight);
    return theme;
}

ChartTheme ChartTheme::print() {
    ChartTheme theme;
    theme.text = QColor(30, 30, 30);
    theme.muted = QColor(110, 110, 110);
    theme.grid = QColor(225, 225, 225);
    theme.background = Qt::white;
    theme.accent = QColor(40, 110, 220);
    return theme;
}

QColor paletteColour(const QString& palette, int index) {
    const auto& colours = paletteColours(palette);
    return colours[static_cast<size_t>(std::max(0, index)) % colours.size()];
}

QColor itemColour(const ChartDefinition& definition, const ChartResult& result, int item) {
    if (item < 0 || item >= static_cast<int>(result.items.size())) {
        return paletteColour(definition.palette, 0);
    }
    const ChartItem& entry = result.items[static_cast<size_t>(item)];
    switch (definition.type) {
    case ChartType::Bubble:
        return paletteColour(definition.palette, std::max(0, static_cast<int>(result.column_keys.indexOf(entry.sub_key))));
    case ChartType::TreeMap: {
        QColor colour = paletteColour(definition.palette, std::max(0, static_cast<int>(result.column_keys.indexOf(entry.key))));
        if (!definition.field("subdimension").isSet()) {
            return colour;
        }
        // The leaves of a group: lighter and lighter shades of its colour.
        int rank = 0;
        for (int i = 0; i < item; ++i) {
            if (result.items[static_cast<size_t>(i)].key == entry.key) {
                ++rank;
            }
        }
        return colour.lighter(100 + std::min(60, rank * 12));
    }
    case ChartType::PivotTable: {
        // A heat map of the cells.
        double maximum = 0;
        for (const ChartItem& other : result.items) {
            maximum = std::max(maximum, std::abs(itemValue(other)));
        }
        const double ratio = maximum > 0 ? std::abs(itemValue(entry)) / maximum : 0;
        const QColor base = paletteColour(definition.palette, 0);
        const QColor light(245, 245, 245);
        return QColor::fromRgbF(light.redF() + (base.redF() - light.redF()) * ratio,
                                light.greenF() + (base.greenF() - light.greenF()) * ratio,
                                light.blueF() + (base.blueF() - light.blueF()) * ratio);
    }
    case ChartType::Histogram:
        // One colour per bar, or one for them all (the Chart Edition option).
        return paletteColour(definition.palette, definition.colour_per_bar ? item : 0);
    case ChartType::BigNumber:
    case ChartType::Gauge:
        return paletteColour(definition.palette, 0);
    default:
        return paletteColour(definition.palette, item);
    }
}

QString metricLabel(const ChartDefinition& definition, const QString& role) {
    const ChartField field = definition.field(role);
    if (!field.isSet() || definition.aggregation == Aggregation::Count) {
        return role == QLatin1String("metric") || role == QLatin1String("size") ? QStringLiteral("Count")
                                                                                : field.label();
    }
    return QString("%1 of %2").arg(aggregationLabel(definition.aggregation), field.label());
}

QString itemTooltip(const ChartDefinition& definition, const ChartResult& result, int item) {
    if (item < 0 || item >= static_cast<int>(result.items.size())) {
        return {};
    }
    const ChartItem& entry = result.items[static_cast<size_t>(item)];
    const QString elements = QString("Elements: %1").arg(entry.count);
    const auto escaped = [](const QString& text) { return text.toHtmlEscaped(); };
    switch (definition.type) {
    case ChartType::Histogram:
        return QString("<b>%1</b><br>Elements: %2").arg(escaped(entry.key), displayValue(definition.display, entry.count, displayTotal(definition, result)));
    case ChartType::Bubble:
        return QString("<b>%1</b>%2<br>%3: %4<br>%5: %6<br>%7: %8<br>%9")
            .arg(escaped(entry.key), entry.sub_key.isEmpty() ? QString() : QString(" (%1)").arg(escaped(entry.sub_key)), escaped(metricLabel(definition, "x")), formatNumber(itemValue(entry, 0)), escaped(metricLabel(definition, "y")), formatNumber(itemValue(entry, 1)), escaped(metricLabel(definition, "size")), displayValue(definition.display, itemValue(entry, 2), displayTotal(definition, result)), elements);
    case ChartType::BigNumber:
        return QString("<b>%1</b><br>%2<br>%3").arg(formatNumber(result.total), escaped(metricLabel(definition)), elements);
    case ChartType::Gauge:
        return QString("<b>%1</b><br>%2<br>%3").arg(displayValue(definition.display, result.total, definition.target), escaped(metricLabel(definition)), elements);
    case ChartType::PivotTable:
        return QString("<b>%1</b> × <b>%2</b><br>%3: %4<br>%5")
            .arg(escaped(entry.key), escaped(entry.sub_key), escaped(metricLabel(definition)), displayValue(definition.display, itemValue(entry), displayTotal(definition, result)), elements);
    default: {
        const QString key = entry.sub_key.isEmpty() ? escaped(entry.key)
                                                    : QString("%1 / %2").arg(escaped(entry.key), escaped(entry.sub_key));
        // A Filter Chart has no Display option: its counts.
        const ValueDisplay display = usesValueDisplay(definition.type) ? definition.display : ValueDisplay::Value;
        return QString("<b>%1</b><br>%2: %3<br>%4")
            .arg(key, escaped(metricLabel(definition)), displayValue(display, itemValue(entry), displayTotal(definition, result)), elements);
    }
    }
}

std::vector<ChartHit> paintChart(QPainter& painter,
                                 const QRectF& rect,
                                 const ChartDefinition& definition,
                                 const ChartResult* result,
                                 const ChartPaintState& state,
                                 const ChartTheme& theme,
                                 int* max_first_row) {
    if (max_first_row != nullptr) {
        *max_first_row = 0;
    }
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setClipRect(rect);
    std::vector<ChartHit> hits;
    if (definition.type == ChartType::Text) {
        paintText(painter, rect, definition, theme);
    } else if (result == nullptr) {
        drawCentredText(painter, rect, "Evaluating…", theme.muted);
    } else if (!result->hasData()) {
        drawCentredText(painter, rect, result->message, theme.muted);
    } else if (result->items.empty()) {
        drawCentredText(painter, rect, "No element", theme.muted);
    } else {
        const QFontMetricsF metrics(painter.font());
        // Room for the footnote on the skipped values.
        const QRectF area = result->non_numeric > 0 ? rect.adjusted(0, 0, 0, -metrics.height()) : rect;
        switch (definition.type) {
        case ChartType::Pie:
            hits = paintPie(painter, area, definition, *result, state, theme);
            break;
        case ChartType::TreeMap:
            hits = paintTreeMap(painter, area, definition, *result, state, theme);
            break;
        case ChartType::Histogram:
            hits = paintHistogram(painter, area, definition, *result, state, theme);
            break;
        case ChartType::Bubble:
            hits = paintBubble(painter, area, definition, *result, state, theme);
            break;
        case ChartType::BigNumber:
            hits = paintBigNumber(painter, area, definition, *result, state, theme);
            break;
        case ChartType::Gauge:
            hits = paintGauge(painter, area, definition, *result, state, theme);
            break;
        case ChartType::Table:
            hits = paintTable(painter, area, definition, *result, state, theme, max_first_row);
            break;
        case ChartType::PivotTable:
            hits = paintPivot(painter, area, definition, *result, state, theme, max_first_row);
            break;
        case ChartType::Filter:
            hits = paintFilter(painter, area, definition, *result, state, theme, max_first_row);
            break;
        case ChartType::Text:
            break;
        }
        if (result->non_numeric > 0) {
            painter.setPen(theme.muted);
            painter.drawText(QRectF(rect.left() + 4, rect.bottom() - metrics.height(), rect.width() - 8, metrics.height()),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             QString("%1 element(s) without a numeric value, left out").arg(result->non_numeric));
        }
    }
    painter.restore();
    return hits;
}

} // namespace bonsaiviewer::modules::dashboard

namespace bonsaiviewer::modules::dashboard {

namespace {

ChartField sampleField(ChartField::Source source, const QString& property = {}) {
    ChartField field;
    field.source = source;
    field.property = property;
    return field;
}

} // namespace

QString chartExample(ChartType type) {
    switch (type) {
    case ChartType::Bubble:
        return "One bubble per storey: net area (X), volume (Y), element count (size).";
    case ChartType::Histogram:
        return "How the lengths of the walls are spread, in ranges.";
    case ChartType::BigNumber:
        return "The total net area of the slabs of the model.";
    case ChartType::Gauge:
        return "The area of the slabs modelled, against a target.";
    case ChartType::Pie:
        return "The share of each IfcClass in the model.";
    case ChartType::TreeMap:
        return "The elements of each storey, then of each IfcClass.";
    case ChartType::PivotTable:
        return "The element count per IfcClass (rows) and per storey (columns).";
    case ChartType::Table:
        return "The area summed per storey and per IfcClass.";
    case ChartType::Text:
        return "A note or a heading on the dashboard.";
    case ChartType::Filter:
        return "Pick storeys: every chart of the dashboard keeps their elements only.";
    }
    return {};
}

QImage chartPreview(ChartType type, const QSize& size, const ChartTheme& theme) {
    // Fixed example data: 40 elements of four classes on three storeys,
    // with an area, a volume and a length.
    using Source = ChartField::Source;
    const QStringList classes{"IfcWall", "IfcSlab", "IfcDoor", "IfcWindow"};
    const QStringList storeys{"Level 0", "Level 1", "Level 2"};
    std::vector<ChartRecord> elements;
    for (std::uint32_t i = 1; i <= 40; ++i) {
        const int c = static_cast<int>((i * 7) % 11 % classes.size());
        elements.push_back({i, {classes[c], storeys[static_cast<int>(i % storeys.size())], 2.0 + (i * 13) % 17, 1.0 + (i * 5) % 7, 1.0 + (i * 11) % 23}});
    }
    // Each role of the type reads one column of the example data.
    ChartDefinition definition;
    definition.type = type;
    definition.aggregation = Aggregation::Sum;
    definition.target = 600;
    definition.colour_per_bar = false;
    definition.text = "Dashboard note:\nlevels 1 and 2 to check.";
    std::vector<std::pair<QString, int>> mapping;
    switch (type) {
    case ChartType::Bubble:
        mapping = {{"entity", 1}, {"x", 2}, {"y", 3}, {"group", 1}};
        break;
    case ChartType::Histogram:
        mapping = {{"value", 4}};
        break;
    case ChartType::BigNumber:
    case ChartType::Gauge:
        mapping = {{"metric", 2}};
        break;
    case ChartType::Pie:
        definition.aggregation = Aggregation::Count;
        mapping = {{"dimension", 0}};
        break;
    case ChartType::TreeMap:
        definition.aggregation = Aggregation::Count;
        mapping = {{"dimension", 1}, {"subdimension", 0}};
        break;
    case ChartType::PivotTable:
        definition.aggregation = Aggregation::Count;
        mapping = {{"rows", 0}, {"columns", 1}};
        break;
    case ChartType::Table:
        mapping = {{"dimension", 1}, {"subdimension", 0}, {"metric", 2}};
        break;
    case ChartType::Filter:
        mapping = {{"dimension", 1}};
        break;
    case ChartType::Text:
        break;
    }
    std::vector<QString> roles;
    for (const auto& [role, column] : mapping) {
        roles.push_back(role);
        definition.fields.insert(role, column == 0 ? sampleField(Source::IfcClass) : column == 1 ? sampleField(Source::IfcBuildingStorey)
                                                                                                 : sampleField(Source::Property, column == 2 ? "Area" : column == 3 ? "Volume"
                                                                                                                                                                    : "Length"));
    }
    std::vector<ChartRecord> records;
    for (const ChartRecord& element : elements) {
        ChartRecord record{element.object_id, {}};
        for (const auto& entry : mapping) {
            record.values.push_back(element.values[static_cast<size_t>(entry.second)]);
        }
        records.push_back(record);
    }
    const ChartResult result = computeChart(definition, roles, records);

    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(theme.background);
    QPainter painter(&image);
    QFont font = painter.font();
    font.setPixelSize(std::max(5, size.height() / 13));
    painter.setFont(font);
    ChartPaintState state;
    if (type == ChartType::Filter) {
        state.checked.insert("Level 1");
    }
    paintChart(painter, QRectF(QPointF(0, 0), QSizeF(size)).adjusted(1, 1, -1, -1), definition, &result, state, theme);
    painter.end();
    return image;
}

} // namespace bonsaiviewer::modules::dashboard
