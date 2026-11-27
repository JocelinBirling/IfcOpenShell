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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_CHARTPAINTER_H
#define IFCINTERFACE_MODULES_DASHBOARD_CHARTPAINTER_H

#include "ChartData.h"

#include <QColor>
#include <QImage>
#include <QPainterPath>
#include <QRectF>
#include <QSet>
#include <QString>
#include <unordered_set>
#include <vector>

class QPainter;
class QPalette;

namespace bonsaiviewer::modules::dashboard {

// BonsaiViewer25 — the rendering of the charts, with QPainter only: the
// same code draws on screen (ChartWidget) and in the PDF export, so the
// viewer needs neither Qt Charts nor a web view.

struct ChartTheme {
    QColor text;
    QColor muted;
    QColor grid;
    QColor background;
    QColor accent; // the outline of the selected elements
    // The colours of a chart cell on screen, from the application palette.
    static ChartTheme screen(const QPalette& palette);
    // Dark on white, for the PDF.
    static ChartTheme print();
};

struct ChartPaintState {
    // Items holding objects selected in the 3D view (the others are dimmed).
    std::unordered_set<int> highlighted;
    int hovered = -1;
    // Filter chart: the picked values.
    QSet<QString> checked;
    // Tables, pivot tables and filter charts longer than their cell: on
    // screen they scroll (the first row shown), in the PDF they are cut
    // with "… N more rows".
    bool scroll = false;
    int first_row = 0;
};

// A clickable element of a drawn chart.
struct ChartHit {
    QPainterPath shape;
    int item = -1;
};

// Draws the chart in `rect` (no title: the cell or the PDF page draws it).
// A null result draws "Evaluating…". Returns the clickable elements, the
// last drawn on top. `max_first_row` receives how far the chart scrolls
// (0 when everything fits).
std::vector<ChartHit> paintChart(QPainter& painter,
                                 const QRectF& rect,
                                 const ChartDefinition& definition,
                                 const ChartResult* result,
                                 const ChartPaintState& state,
                                 const ChartTheme& theme,
                                 int* max_first_row = nullptr);

QColor paletteColour(const QString& palette, int index);
// The colour of an item, as drawn: also the colour the 3D objects get
// with "Color the 3D Objects Like the Chart".
QColor itemColour(const ChartDefinition& definition, const ChartResult& result, int item);
// The hover text of an item (rich text).
QString itemTooltip(const ChartDefinition& definition, const ChartResult& result, int item);
// "Sum of NetSideArea", "Count"...
QString metricLabel(const ChartDefinition& definition, const QString& role = QStringLiteral("metric"));

// The look of a chart type, to choose it in the Chart Edition window: the
// type drawn by paintChart on fixed example data (walls, slabs, doors and
// windows on three storeys), and a sentence of example.
QImage chartPreview(ChartType type, const QSize& size, const ChartTheme& theme);
QString chartExample(ChartType type);

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_CHARTPAINTER_H
