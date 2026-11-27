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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDVIEW_H
#define IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDVIEW_H

#include "ChartEvaluator.h"
#include "DashboardModel.h"

#include <functional>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <unordered_set>
#include <vector>

class QLabel;
class QMimeData;
class QPoint;
class QScrollArea;
class QToolButton;
class QVBoxLayout;
class QWidget;

namespace bonsaiviewer {
class SessionState;
}
namespace bonsaiviewer::components {
class Panel;
}
namespace bonsaiviewer::services {
class ActionPipeline;
class AppearanceService;
class SelectionService;
} // namespace bonsaiviewer::services

namespace bonsaiviewer::modules::dashboard {

class ChartWidget;
class DashboardStore;
class DashboardsView;

// BonsaiViewer25 — the Dashboard View: the displayed dashboard (title,
// subtitle, rows of 1, 2 or 2:1 charts) or a single chart, its toolbar
// (PDF Export, Refresh, Run on Box, Edit Dashboard), the composition by
// drag and drop (charts from the tree, rows and charts between them) and
// right-click menus, and the chart interactions with the 3D view: select,
// isolate, colour like the chart, and the highlight of the 3D selection.
class DashboardView : public QObject {
    Q_OBJECT

  public:
    struct Services {
        SessionState& session;
        DashboardStore& store;
        ChartEvaluator& evaluator;
        DashboardsView& tree;
        bonsaiviewer::services::SelectionService& selection;
        bonsaiviewer::services::ActionPipeline& actions;
        bonsaiviewer::services::AppearanceService& appearance;
    };

    DashboardView(components::Panel* panel, Services services, QObject* parent = nullptr);

    void showDashboard(const QString& dashboard_id);
    // A single chart; `from_dashboard` is the dashboard it was opened from
    // (Show Chart Full: Back returns to it).
    void showChart(const QString& chart_id, const QString& from_dashboard = {});
    // Evaluates the displayed charts again (Refresh).
    void refresh();
    void exportPdf();

  private:
    friend class DashboardCanvas;
    friend class RowWidget;
    friend class CellWidget;

    // Where a chart sits: its row and column in the dashboard (-1 alone).
    struct Slot {
        int row = -1;
        int column = -1;
    };
    struct Shown {
        QString key; // evaluator key
        QString chart_id;
        Slot slot;
        ChartWidget* widget = nullptr;
    };

    const DashboardDocument* dashboard() const;
    void scheduleRefresh();
    // Follows a change of the tree: the shown nodes, the cells, the results.
    void applyTreeChange();
    void rebuild();
    void updateToolbar();
    void evaluate(bool force);
    void onResult(const QString& key);
    std::vector<ActiveFilter> filtersFor(const QString& chart_id) const;
    void toggleFilter(const QString& filter_chart_id, const QString& value);
    void selectObjects(const std::vector<std::uint32_t>& objects, bool add, bool remove);
    void isolateObjects(const std::vector<std::uint32_t>& objects);
    void colourLikeChart(const Shown* shown);
    void showChartMenu(const Shown& shown, int item, const std::vector<std::uint32_t>& objects, const QPoint& global);
    void showRowMenu(int row, const QPoint& global);
    void showCanvasMenu(const QPoint& global);
    void selectRow(int row);
    void selectCell(const Slot& slot);
    void updateSelectionFrames();
    const Shown* selectedShown() const;

    // Composition (a copy of the dashboard definition, stored back).
    void editRows(const std::function<void(std::vector<DashboardRow>&)>& change);
    void addRow();
    void setLayout(int row, DashboardRow::Layout layout);
    void addChartToRow(int row, const QString& chart_id);
    void pickChartForRow(int row);
    void deleteRow(int row);
    void removeFromDashboard(const Slot& slot);
    // Drag and drop: a chart of the tree, a cell or a row, dropped on a
    // row / a cell (`target_column`) or the empty space (row -1).
    bool acceptsDrop(const QMimeData* mime, QObject* source) const;
    void drop(const QMimeData* mime, QObject* source, int target_row, int target_column, bool before);
    QString draggedChart(const QMimeData* mime, QObject* source) const;

    // Our own drags (a row, a cell); the view is rebuilt after the drop.
    void runDrag(QWidget* source, const QString& payload);
    void exportChartPdf(const Shown& shown);
    bool writePdf(const QString& path, const QString& title, const QString& subtitle, const std::vector<DashboardRow>& rows, bool single);

    components::Panel* panel_ = nullptr;
    Services s_;
    QToolButton* back_button_ = nullptr;
    QToolButton* pdf_button_ = nullptr;
    QToolButton* refresh_button_ = nullptr;
    QToolButton* box_button_ = nullptr;
    QToolButton* edit_button_ = nullptr;
    QLabel* title_label_ = nullptr;
    QLabel* subtitle_label_ = nullptr;
    QScrollArea* scroll_ = nullptr;
    QWidget* canvas_ = nullptr;
    QVBoxLayout* canvas_layout_ = nullptr;
    std::vector<QWidget*> row_widgets_;
    std::vector<Shown> shown_;

    QString dashboard_id_;   // the displayed dashboard
    QString chart_id_;       // or the displayed single chart
    QString back_dashboard_; // Show Chart Full: the dashboard to go back to
    int selected_row_ = -1;
    Slot selected_cell_;
    bool on_box_ = false;
    bool dragging_ = false;
    bool rebuild_pending_ = false;
    bool refresh_scheduled_ = false;
    // The picked values of the Filter Charts, per dashboard and filter chart
    // (a run state, not saved).
    QHash<QString, QHash<QString, QSet<QString>>> filters_;
    std::unordered_set<std::uint32_t> selection_;
};

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_DASHBOARDVIEW_H
