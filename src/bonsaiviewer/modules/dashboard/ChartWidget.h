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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_CHARTWIDGET_H
#define IFCINTERFACE_MODULES_DASHBOARD_CHARTWIDGET_H

#include "ChartPainter.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <QWidget>
#include <unordered_set>
#include <vector>

namespace bonsaiviewer::modules::dashboard {

// BonsaiViewer25 — one chart on screen: drawn by paintChart, with the
// interactions of every chart type. Hover shows the value of an element;
// a click selects its objects in the 3D view (Ctrl / Shift add to the
// selection); a double click isolates them; a right click opens the menu
// of the element, or of the chart on an empty zone. The elements holding
// the 3D selection are highlighted.
class ChartWidget : public QWidget {
  public:
    struct Callbacks {
        // Objects to select; `add` with Ctrl / Shift, `remove` for an
        // element already selected clicked with Ctrl / Shift.
        std::function<void(const std::vector<std::uint32_t>& objects, bool add, bool remove)> select;
        std::function<void(const std::vector<std::uint32_t>& objects)> isolate;
        // Right click: the element (-1 on an empty zone) and its objects.
        std::function<void(int item, const std::vector<std::uint32_t>& objects, const QPoint& global)> menu;
        // Filter chart: a value picked or unpicked.
        std::function<void(const QString& value)> toggleFilter;
        // Any left press (the cell becomes the selected one).
        std::function<void()> pressed;
        std::function<void()> doubleClickedEmpty;
    };

    explicit ChartWidget(QWidget* parent = nullptr);

    void setCallbacks(Callbacks callbacks) { callbacks_ = std::move(callbacks); }
    void setChart(const ChartDefinition& definition, std::shared_ptr<const ChartResult> result);
    // The 3D selection: the elements holding selected objects are highlighted.
    void setSelection(const std::unordered_set<std::uint32_t>& selection);
    void setFilterValues(const QSet<QString>& values);

    const ChartDefinition& definition() const { return definition_; }
    std::shared_ptr<const ChartResult> result() const { return result_; }
    // The elements holding objects of the 3D selection, and their objects.
    bool hasSelectedItems() const { return !state_.highlighted.empty(); }
    std::vector<std::uint32_t> highlightedObjects() const;

  protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void leaveEvent(QEvent* event) override;
    // Long tables, pivot tables and filter charts scroll in their cell.
    void wheelEvent(QWheelEvent* event) override;

  private:
    int itemAt(const QPointF& position) const;
    std::vector<std::uint32_t> objectsOf(int item) const;
    void updateHighlight();

    ChartDefinition definition_;
    std::shared_ptr<const ChartResult> result_;
    std::unordered_set<std::uint32_t> selection_;
    ChartPaintState state_;
    int max_first_row_ = 0;
    std::vector<ChartHit> hits_;
    Callbacks callbacks_;
};

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_CHARTWIDGET_H
