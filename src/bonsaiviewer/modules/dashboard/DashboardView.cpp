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

#include "DashboardView.h"

#include "../../components/Panel.h"
#include "../../components/SvgIcon.h"
#include "../../services/ActionPipeline.h"
#include "../../services/AppearanceService.h"
#include "../../services/PopupService.h"
#include "../../services/SelectionService.h"
#include "../../SessionState.h"
#include "ChartWidget.h"
#include "DashboardStore.h"
#include "DashboardsView.h"

#include <algorithm>
#include <numeric>
#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPdfWriter>
#include <QRegularExpression>
#include <QScrollArea>
#include <QTimer>
#include <QToolButton>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace bonsaiviewer::modules::dashboard {

namespace {

constexpr auto kMime = "application/x-bonsaiviewer-dashboard-item";
constexpr int kRowHeight = 340;
constexpr int kTitleHeight = 24;

QToolButton* makeToolButton(const QString& text, const QString& icon_path, const QString& tooltip, QWidget* parent) {
    auto* button = new QToolButton(parent);
    button->setIcon(components::icons::makeAccentSvgIcon(icon_path));
    button->setIconSize(QSize(16, 16));
    button->setText(text);
    button->setToolTip(tooltip);
    button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    button->setAutoRaise(true);
    return button;
}

std::vector<int> stretches(DashboardRow::Layout layout) {
    switch (layout) {
    case DashboardRow::Layout::One:
        return {1};
    case DashboardRow::Layout::Two:
        return {1, 1};
    case DashboardRow::Layout::TwoOne:
        return {2, 1};
    }
    return {1};
}

QString safeFileName(QString name) {
    name.replace(QRegularExpression(R"([\\/:*?"<>|])"), "_");
    return name.isEmpty() ? QStringLiteral("dashboard") : name;
}

// A drag from the tree is a copy: the tree keeps its item.
void acceptDrag(QDropEvent* event) {
    if (event->possibleActions() & Qt::CopyAction) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        event->acceptProposedAction();
    }
}

} // namespace

// The title and subtitle: one line, elided, the full text on hover.
class ElidedLabel : public QLabel {
  public:
    using QLabel::QLabel;
    void setFullText(const QString& text) {
        full_ = text;
        elide();
    }

  protected:
    void resizeEvent(QResizeEvent* event) override {
        QLabel::resizeEvent(event);
        elide();
    }
    QSize minimumSizeHint() const override { return {10, QLabel::minimumSizeHint().height()}; }

  private:
    void elide() {
        const QString shown = fontMetrics().elidedText(full_, Qt::ElideRight, std::max(10, width() - 2));
        setText(shown);
        setToolTip(shown != full_ ? full_ : QString());
    }
    QString full_;
};

// The empty space of the view: its menu, and drops that make a new row.
class DashboardCanvas : public QWidget {
  public:
    DashboardCanvas(DashboardView& view, QWidget* parent) : QWidget(parent), view_(view) { setAcceptDrops(true); }

  protected:
    void contextMenuEvent(QContextMenuEvent* event) override { view_.showCanvasMenu(event->globalPos()); }
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            view_.selectRow(-1);
            view_.selectCell({});
        }
    }
    void dragEnterEvent(QDragEnterEvent* event) override {
        if (view_.acceptsDrop(event->mimeData(), event->source())) {
            acceptDrag(event);
        }
    }
    void dragMoveEvent(QDragMoveEvent* event) override {
        if (view_.acceptsDrop(event->mimeData(), event->source())) {
            acceptDrag(event);
        }
    }
    void dropEvent(QDropEvent* event) override {
        view_.drop(event->mimeData(), event->source(), -1, -1, false);
        acceptDrag(event);
    }

  private:
    DashboardView& view_;
};

// One chart of the view: its title (the handle to drag it) and the chart.
class CellWidget : public QFrame {
  public:
    CellWidget(DashboardView& view, size_t shown, const QString& title, const QString& description, QWidget* parent)
        : QFrame(parent), view_(view), shown_(shown) {
        setAcceptDrops(true);
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(6, 2, 6, 4);
        layout->setSpacing(0);
        auto* title_label = new ElidedLabel(this);
        QFont font = title_label->font();
        font.setBold(true);
        title_label->setFont(font);
        title_label->setFixedHeight(kTitleHeight);
        title_label->setFullText(title);
        if (!description.isEmpty()) {
            title_label->setToolTip(description);
        }
        // The title bar events belong to the cell (select, drag, menu).
        title_label->setAttribute(Qt::WA_TransparentForMouseEvents);
        layout->addWidget(title_label);
        chart_ = new ChartWidget(this);
        layout->addWidget(chart_, 1);
    }

    ChartWidget* chart() const { return chart_; }
    void setSelected(bool selected) {
        selected_ = selected;
        update();
    }

  protected:
    void paintEvent(QPaintEvent* event) override {
        QFrame::paintEvent(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        QColor border = selected_ ? palette().color(QPalette::Highlight) : palette().color(QPalette::Mid);
        painter.setPen(QPen(border, selected_ ? 2 : 1));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 4, 4);
    }
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            press_ = event->position().toPoint();
            view_.selectCell(view_.shown_[shown_].slot);
        }
    }
    void mouseMoveEvent(QMouseEvent* event) override {
        const DashboardView::Slot slot = view_.shown_[shown_].slot;
        if (!(event->buttons() & Qt::LeftButton) || slot.row < 0 || press_.y() > kTitleHeight + 4) {
            return;
        }
        if ((event->position().toPoint() - press_).manhattanLength() < QApplication::startDragDistance()) {
            return;
        }
        view_.runDrag(this, QString("cell:%1:%2").arg(slot.row).arg(slot.column));
    }
    void mouseDoubleClickEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            const auto& shown = view_.shown_[shown_];
            if (shown.slot.row >= 0) {
                view_.showChart(shown.chart_id, view_.dashboard_id_);
            }
        }
    }
    void contextMenuEvent(QContextMenuEvent* event) override {
        view_.showChartMenu(view_.shown_[shown_], -2, {}, event->globalPos());
    }
    void dragEnterEvent(QDragEnterEvent* event) override {
        if (view_.acceptsDrop(event->mimeData(), event->source())) {
            acceptDrag(event);
        }
    }
    void dragMoveEvent(QDragMoveEvent* event) override {
        if (view_.acceptsDrop(event->mimeData(), event->source())) {
            acceptDrag(event);
        }
    }
    void dropEvent(QDropEvent* event) override {
        const DashboardView::Slot slot = view_.shown_[shown_].slot;
        if (slot.row < 0) {
            return;
        }
        acceptDrag(event);
        view_.drop(event->mimeData(), event->source(), slot.row, slot.column, event->position().x() < width() / 2);
    }

  private:
    DashboardView& view_;
    size_t shown_;
    ChartWidget* chart_ = nullptr;
    QPoint press_;
    bool selected_ = false;
};

// One row of the dashboard: a handle on the left (drag the row, its menu)
// and its cells, 1, 1:1 or 2:1 wide; an empty slot invites a drop.
class RowWidget : public QFrame {
  public:
    RowWidget(DashboardView& view, int row, QWidget* parent) : QFrame(parent), view_(view), row_(row) {
        setAcceptDrops(true);
        setFixedHeight(kRowHeight);
        layout_ = new QHBoxLayout(this);
        layout_->setContentsMargins(16, 4, 4, 4);
        layout_->setSpacing(6);
        setToolTip("Drag the handle on the left to move the row; right-click for its menu");
    }

    QHBoxLayout* cells() const { return layout_; }
    void setSelected(bool selected) {
        selected_ = selected;
        update();
    }

  protected:
    void paintEvent(QPaintEvent* event) override {
        QFrame::paintEvent(event);
        QPainter painter(this);
        QColor handle = palette().color(QPalette::Mid);
        if (selected_) {
            QColor back = palette().color(QPalette::Highlight);
            back.setAlphaF(0.12);
            painter.fillRect(rect(), back);
            handle = palette().color(QPalette::Highlight);
        }
        // The grip: two columns of dots.
        painter.setPen(Qt::NoPen);
        painter.setBrush(handle);
        for (int i = 0; i < 6; ++i) {
            const double y = height() / 2.0 - 15 + i * 6;
            painter.drawEllipse(QPointF(5, y), 1.6, 1.6);
            painter.drawEllipse(QPointF(10, y), 1.6, 1.6);
        }
    }
    void mousePressEvent(QMouseEvent* event) override {
        if (event->button() == Qt::LeftButton) {
            press_ = event->position().toPoint();
            view_.selectRow(row_);
        }
    }
    void mouseMoveEvent(QMouseEvent* event) override {
        if (!(event->buttons() & Qt::LeftButton)) {
            return;
        }
        if ((event->position().toPoint() - press_).manhattanLength() < QApplication::startDragDistance()) {
            return;
        }
        view_.runDrag(this, QString("row:%1").arg(row_));
    }
    void contextMenuEvent(QContextMenuEvent* event) override { view_.showRowMenu(row_, event->globalPos()); }
    void dragEnterEvent(QDragEnterEvent* event) override {
        if (view_.acceptsDrop(event->mimeData(), event->source())) {
            acceptDrag(event);
        }
    }
    void dragMoveEvent(QDragMoveEvent* event) override {
        if (view_.acceptsDrop(event->mimeData(), event->source())) {
            acceptDrag(event);
        }
    }
    void dropEvent(QDropEvent* event) override {
        acceptDrag(event);
        view_.drop(event->mimeData(), event->source(), row_, -1, event->position().y() < height() / 2);
    }

  private:
    DashboardView& view_;
    int row_;
    QHBoxLayout* layout_ = nullptr;
    QPoint press_;
    bool selected_ = false;
};

DashboardView::DashboardView(components::Panel* panel, Services services, QObject* parent)
    : QObject(parent), panel_(panel), s_(services) {
    auto* body = new QWidget(panel_);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);
    auto* toolbar = new QHBoxLayout();
    toolbar->setSpacing(2);
    back_button_ = makeToolButton("Back", ":/icons/arrow-left.svg", "Back to the dashboard", body);
    pdf_button_ = makeToolButton("PDF Export", ":/icons/download-square.svg", "Export the view to a PDF file", body);
    refresh_button_ = makeToolButton("Refresh", ":/icons/refresh-double.svg", "Evaluate the charts again", body);
    box_button_ = makeToolButton("Run on Box", ":/icons/filter.svg", "Evaluate only the elements of the box (a run option, not saved)", body);
    box_button_->setCheckable(true);
    edit_button_ = makeToolButton("Edit Dashboard", ":/icons/settings.svg", "Edit the name, title and subtitle", body);
    for (QToolButton* button : {back_button_, pdf_button_, refresh_button_, box_button_, edit_button_}) {
        toolbar->addWidget(button);
    }
    toolbar->addStretch(1);
    layout->addLayout(toolbar);
    title_label_ = new ElidedLabel(body);
    QFont title_font = title_label_->font();
    title_font.setBold(true);
    title_font.setPointSizeF(title_font.pointSizeF() * 1.5);
    title_label_->setFont(title_font);
    subtitle_label_ = new ElidedLabel(body);
    layout->addWidget(title_label_);
    layout->addWidget(subtitle_label_);
    scroll_ = new QScrollArea(body);
    scroll_->setWidgetResizable(true);
    scroll_->setFrameShape(QFrame::NoFrame);
    canvas_ = new DashboardCanvas(*this, scroll_);
    canvas_layout_ = new QVBoxLayout(canvas_);
    canvas_layout_->setContentsMargins(0, 0, 0, 0);
    canvas_layout_->setSpacing(6);
    scroll_->setWidget(canvas_);
    layout->addWidget(scroll_, 1);
    panel_->addBodyWidget(body);

    connect(back_button_, &QToolButton::clicked, this, [this] { showDashboard(back_dashboard_); });
    connect(pdf_button_, &QToolButton::clicked, this, &DashboardView::exportPdf);
    connect(refresh_button_, &QToolButton::clicked, this, &DashboardView::refresh);
    connect(box_button_, &QToolButton::toggled, this, [this](bool checked) {
        on_box_ = checked;
        evaluate(false);
    });
    connect(edit_button_, &QToolButton::clicked, this, [this] {
        if (dashboard() != nullptr) {
            s_.tree.editDashboard(dashboard_id_);
        }
    });
    connect(&s_.evaluator, &ChartEvaluator::resultReady, this, &DashboardView::onResult);
    connect(&s_.evaluator, &ChartEvaluator::invalidated, this, [this] {
        updateToolbar();
        evaluate(false);
    });
    connect(&s_.evaluator, &ChartEvaluator::boxChanged, this, [this] {
        if (on_box_) {
            evaluate(false);
        }
    });
    connect(&s_.session, &SessionState::modelsChanged, this, &DashboardView::updateToolbar);
    // A chart modified or deleted: its results are stale everywhere.
    connect(&s_.store, &DashboardStore::chartChanged, &s_.evaluator, &ChartEvaluator::invalidateChart);
    connect(&s_.store, &DashboardStore::changed, this, &DashboardView::scheduleRefresh);
    connect(&s_.selection, &services::SelectionService::selectionChanged, this, [this](const std::vector<std::uint32_t>& ids, services::SelectionSource) {
        selection_ = std::unordered_set<std::uint32_t>(ids.begin(), ids.end());
        for (const Shown& shown : shown_) {
            shown.widget->setSelection(selection_);
        }
    });
    rebuild();
}

const DashboardDocument* DashboardView::dashboard() const {
    return dashboard_id_.isEmpty() ? nullptr : s_.store.tree().dashboard(dashboard_id_);
}

// The view follows the tree from the event loop: the change may come from
// a menu of a cell, which must not be destroyed under its own handler; and
// several changes in a row make one rebuild.
void DashboardView::scheduleRefresh() {
    if (refresh_scheduled_) {
        return;
    }
    refresh_scheduled_ = true;
    QTimer::singleShot(0, this, [this] {
        refresh_scheduled_ = false;
        // The widget being dragged must outlive its drag: rebuilt after it.
        if (dragging_) {
            rebuild_pending_ = true;
            return;
        }
        applyTreeChange();
    });
}

void DashboardView::applyTreeChange() {
    const DashboardTree& tree = s_.store.tree();
    if (!back_dashboard_.isEmpty() && tree.dashboard(back_dashboard_) == nullptr) {
        back_dashboard_.clear();
    }
    if (!chart_id_.isEmpty() && tree.chart(chart_id_) == nullptr) {
        // A chart shown full and deleted: back to its dashboard.
        chart_id_.clear();
        dashboard_id_ = back_dashboard_;
        back_dashboard_.clear();
    }
    if (!dashboard_id_.isEmpty() && dashboard() == nullptr) {
        dashboard_id_.clear();
    }
    rebuild();
    evaluate(false);
}

void DashboardView::showDashboard(const QString& dashboard_id) {
    if (s_.store.tree().dashboard(dashboard_id) == nullptr) {
        return;
    }
    dashboard_id_ = dashboard_id;
    chart_id_.clear();
    back_dashboard_.clear();
    selected_row_ = -1;
    selected_cell_ = {};
    s_.evaluator.cancel();
    rebuild();
    evaluate(false);
    panel_->show();
    panel_->raise();
}

void DashboardView::showChart(const QString& chart_id, const QString& from_dashboard) {
    if (s_.store.tree().chart(chart_id) == nullptr) {
        return;
    }
    chart_id_ = chart_id;
    back_dashboard_ = from_dashboard;
    dashboard_id_.clear();
    selected_row_ = -1;
    selected_cell_ = {};
    s_.evaluator.cancel();
    rebuild();
    evaluate(false);
    panel_->show();
    panel_->raise();
}

void DashboardView::refresh() {
    evaluate(true);
}

void DashboardView::updateToolbar() {
    const bool single = !chart_id_.isEmpty();
    pdf_button_->setEnabled(single || dashboard() != nullptr);
    refresh_button_->setEnabled(s_.evaluator.hasModels() && (single || dashboard() != nullptr));
    edit_button_->setEnabled(!single && dashboard() != nullptr);
    back_button_->setVisible(single && !back_dashboard_.isEmpty());
}

void DashboardView::rebuild() {
    row_widgets_.clear();
    shown_.clear();
    while (QLayoutItem* item = canvas_layout_->takeAt(0)) {
        if (QWidget* widget = item->widget()) {
            widget->hide();
            widget->deleteLater();
        }
        delete item;
    }
    const DashboardTree& tree = s_.store.tree();
    const auto addCell = [this, &tree](const QString& chart_id, Slot slot, const QString& key_prefix, QWidget* parent) -> CellWidget* {
        const ChartDocument* chart = tree.chart(chart_id);
        if (chart == nullptr) {
            return nullptr;
        }
        Shown shown;
        shown.key = key_prefix + chart_id;
        shown.chart_id = chart_id;
        shown.slot = slot;
        shown_.push_back(shown);
        const size_t index = shown_.size() - 1;
        auto* cell = new CellWidget(*this, index, chart->definition.name, chart->definition.description, parent);
        ChartWidget* widget = cell->chart();
        shown_[index].widget = widget;
        widget->setSelection(selection_);
        ChartWidget::Callbacks callbacks;
        callbacks.select = [this](const std::vector<std::uint32_t>& objects, bool add, bool remove) {
            selectObjects(objects, add, remove);
        };
        callbacks.isolate = [this](const std::vector<std::uint32_t>& objects) { isolateObjects(objects); };
        callbacks.menu = [this, index](int item, const std::vector<std::uint32_t>& objects, const QPoint& global) {
            if (index < shown_.size()) {
                showChartMenu(shown_[index], item, objects, global);
            }
        };
        callbacks.toggleFilter = [this, chart_id](const QString& value) { toggleFilter(chart_id, value); };
        callbacks.pressed = [this, slot] { selectCell(slot); };
        callbacks.doubleClickedEmpty = [this, chart_id, slot] {
            if (slot.row >= 0) {
                showChart(chart_id, dashboard_id_);
            }
        };
        widget->setCallbacks(callbacks);
        return cell;
    };

    QString title, subtitle;
    if (!chart_id_.isEmpty()) {
        const ChartDocument* chart = tree.chart(chart_id_);
        title = chart->definition.name;
        subtitle = chart->definition.description;
        if (CellWidget* cell = addCell(chart_id_, {}, QStringLiteral("chart/"), canvas_)) {
            canvas_layout_->addWidget(cell, 1);
        }
    } else if (const DashboardDocument* board = dashboard()) {
        title = board->definition.title.isEmpty() ? board->definition.name : board->definition.title;
        subtitle = board->definition.subtitle;
        const auto& rows = board->definition.rows;
        if (rows.empty()) {
            auto* empty = new QLabel("Right-click to add a row and a chart.", canvas_);
            empty->setAlignment(Qt::AlignCenter);
            empty->setAttribute(Qt::WA_TransparentForMouseEvents);
            canvas_layout_->addWidget(empty, 1);
        }
        for (int r = 0; r < static_cast<int>(rows.size()); ++r) {
            auto* row = new RowWidget(*this, r, canvas_);
            const auto factors = stretches(rows[r].layout);
            for (int c = 0; c < static_cast<int>(factors.size()); ++c) {
                QWidget* cell = nullptr;
                if (c < static_cast<int>(rows[r].chart_ids.size())) {
                    cell = addCell(rows[r].chart_ids[c], {r, c}, dashboard_id_ + "/", row);
                }
                if (cell == nullptr) {
                    auto* slot = new QLabel("Drop a chart here", row);
                    slot->setAlignment(Qt::AlignCenter);
                    slot->setFrameShape(QFrame::StyledPanel);
                    slot->setAttribute(Qt::WA_TransparentForMouseEvents);
                    cell = slot;
                }
                row->cells()->addWidget(cell, factors[c]);
            }
            canvas_layout_->addWidget(row);
            row_widgets_.push_back(row);
        }
        canvas_layout_->addStretch(1);
    } else {
        auto* empty = new QLabel("Double-click a dashboard or a chart in the Dashboards panel.", canvas_);
        empty->setAlignment(Qt::AlignCenter);
        empty->setAttribute(Qt::WA_TransparentForMouseEvents);
        canvas_layout_->addWidget(empty, 1);
    }
    static_cast<ElidedLabel*>(title_label_)->setFullText(title);
    static_cast<ElidedLabel*>(subtitle_label_)->setFullText(subtitle);
    title_label_->setVisible(!title.isEmpty());
    subtitle_label_->setVisible(!subtitle.isEmpty());
    if (selected_row_ >= static_cast<int>(row_widgets_.size())) {
        selected_row_ = -1;
    }
    updateSelectionFrames();
    updateToolbar();
}

std::vector<ActiveFilter> DashboardView::filtersFor(const QString& chart_id) const {
    const DashboardTree& tree = s_.store.tree();
    const ChartDocument* chart = tree.chart(chart_id);
    if (chart == nullptr || chart->definition.type == ChartType::Filter) {
        return {};
    }
    // The dashboard of the view, or the one a chart shown full comes from.
    const QString context = !dashboard_id_.isEmpty() ? dashboard_id_ : back_dashboard_;
    const DashboardDocument* board = tree.dashboard(context);
    if (board == nullptr) {
        return {};
    }
    std::vector<ActiveFilter> filters;
    QSet<QString> seen;
    const auto picked = filters_.value(context);
    for (const DashboardRow& row : board->definition.rows) {
        for (const QString& id : row.chart_ids) {
            const ChartDocument* filter = tree.chart(id);
            if (filter == nullptr || filter->definition.type != ChartType::Filter || seen.contains(id)) {
                continue;
            }
            seen.insert(id);
            const QSet<QString> values = picked.value(id);
            if (!values.isEmpty()) {
                filters.push_back({filter->definition.field("dimension"), values});
            }
        }
    }
    return filters;
}

void DashboardView::evaluate(bool force) {
    const DashboardTree& tree = s_.store.tree();
    const QString context = !dashboard_id_.isEmpty() ? dashboard_id_ : back_dashboard_;
    QSet<QString> requested;
    for (const Shown& shown : shown_) {
        const ChartDocument* chart = tree.chart(shown.chart_id);
        if (chart == nullptr) {
            continue;
        }
        if (chart->definition.type == ChartType::Filter) {
            shown.widget->setFilterValues(filters_.value(context).value(shown.chart_id));
        }
        const auto filters = filtersFor(shown.chart_id);
        // A result already there is shown at once, else "Evaluating…".
        shown.widget->setChart(chart->definition, s_.evaluator.result(shown.key, chart->definition, filters, on_box_));
        if (requested.contains(shown.key)) {
            continue;
        }
        requested.insert(shown.key);
        s_.evaluator.request(shown.key, chart->definition, filters, on_box_, force);
    }
}

void DashboardView::onResult(const QString& key) {
    const DashboardTree& tree = s_.store.tree();
    for (const Shown& shown : shown_) {
        if (shown.key != key) {
            continue;
        }
        const ChartDocument* chart = tree.chart(shown.chart_id);
        if (chart == nullptr) {
            continue;
        }
        auto result = s_.evaluator.result(key, chart->definition, filtersFor(shown.chart_id), on_box_);
        if (result != nullptr) {
            shown.widget->setChart(chart->definition, result);
        }
    }
}

void DashboardView::toggleFilter(const QString& filter_chart_id, const QString& value) {
    const QString context = !dashboard_id_.isEmpty() ? dashboard_id_ : back_dashboard_;
    if (context.isEmpty()) {
        s_.session.setStatusMessage("Dashboard", "A Filter Chart filters the charts of its dashboard");
        return;
    }
    QSet<QString>& values = filters_[context][filter_chart_id];
    if (values.contains(value)) {
        values.remove(value);
    } else {
        values.insert(value);
    }
    evaluate(false);
}

void DashboardView::selectObjects(const std::vector<std::uint32_t>& objects, bool add, bool remove) {
    using Mode = services::SelectionMode;
    s_.selection.setSelection(objects, services::SelectionSource::Table, remove ? Mode::Remove : (add ? Mode::Add : Mode::Replace));
}

void DashboardView::isolateObjects(const std::vector<std::uint32_t>& objects) {
    if (objects.empty()) {
        return;
    }
    s_.actions.run(objects, services::ActionPipeline::Action::Isolate);
}

// The colours of the chart on the 3D objects, in the layer of the Color
// column of the tables (BonsaiViewer07).
void DashboardView::colourLikeChart(const Shown* shown) {
    if (shown == nullptr) {
        s_.session.setStatusMessage("Dashboard", "Select a chart first");
        return;
    }
    const ChartDocument* chart = s_.store.tree().chart(shown->chart_id);
    if (chart == nullptr) {
        return;
    }
    const auto result = s_.evaluator.result(shown->key, chart->definition, filtersFor(shown->chart_id), on_box_);
    if (result == nullptr || !result->hasData() || result->items.empty()) {
        s_.session.setStatusMessage("Dashboard", "The chart has no element to colour");
        return;
    }
    s_.appearance.clearLayer(services::AppearanceService::Layer::TableColour);
    for (size_t i = 0; i < result->items.size(); ++i) {
        s_.appearance.setLayerColour(result->items[i].objects, itemColour(chart->definition, *result, static_cast<int>(i)), services::AppearanceService::Layer::TableColour);
    }
    s_.session.setStatusMessage("Dashboard", QString("3D objects coloured like “%1”").arg(chart->definition.name));
}

void DashboardView::showChartMenu(const Shown& shown, int item, const std::vector<std::uint32_t>& objects, const QPoint& global) {
    selectCell(shown.slot);
    const QString chart_id = shown.chart_id;
    const Slot slot = shown.slot;
    const size_t index = static_cast<size_t>(&shown - shown_.data());
    QMenu menu(panel_);
    if (item >= 0) {
        menu.addAction("Select the Elements", this, [this, objects] { selectObjects(objects, false, false); });
        menu.addAction("Isolate the Elements", this, [this, objects] { isolateObjects(objects); });
        menu.addSeparator();
    } else if (item == -1) {
        menu.addAction("Color the 3D Objects Like the Chart", this, [this, index] {
            if (index < shown_.size()) {
                colourLikeChart(&shown_[index]);
            }
        });
        menu.addSeparator();
    }
    // Unselect every element of the chart at once: on a Filter Chart, the
    // picked values; else the objects of the selected elements in the 3D view.
    const ChartDocument* document = s_.store.tree().chart(chart_id);
    if (document != nullptr && document->definition.type == ChartType::Filter) {
        const QString context = !dashboard_id_.isEmpty() ? dashboard_id_ : back_dashboard_;
        QAction* clear = menu.addAction("Clear Filter", this, [this, context, chart_id] {
            filters_[context].remove(chart_id);
            evaluate(false);
        });
        clear->setEnabled(!filters_.value(context).value(chart_id).isEmpty());
    } else {
        const std::vector<std::uint32_t> selected = shown.widget->highlightedObjects();
        QAction* clear = menu.addAction("Clear Selection", this, [this, selected] { selectObjects(selected, false, true); });
        clear->setEnabled(shown.widget->hasSelectedItems());
    }
    menu.addSeparator();
    if (slot.row >= 0) {
        menu.addAction("Show Chart Full", this, [this, chart_id] { showChart(chart_id, dashboard_id_); });
    }
    menu.addAction("Edit Chart…", this, [this, chart_id] { s_.tree.editChart(chart_id); });
    menu.addAction("Export PDF…", this, [this, index] {
        if (index < shown_.size()) {
            exportChartPdf(shown_[index]);
        }
    });
    if (slot.row >= 0) {
        menu.addSeparator();
        menu.addAction("Remove from Dashboard", this, [this, slot] { removeFromDashboard(slot); });
    }
    menu.exec(global);
}

void DashboardView::showRowMenu(int row, const QPoint& global) {
    const DashboardDocument* board = dashboard();
    if (board == nullptr || row < 0 || row >= static_cast<int>(board->definition.rows.size())) {
        return;
    }
    selectRow(row);
    QMenu menu(panel_);
    QMenu* layout_menu = menu.addMenu("Set Layout");
    for (DashboardRow::Layout layout :
         {DashboardRow::Layout::One, DashboardRow::Layout::Two, DashboardRow::Layout::TwoOne}) {
        QAction* action = layout_menu->addAction(layoutLabel(layout), this, [this, row, layout] { setLayout(row, layout); });
        action->setCheckable(true);
        action->setChecked(board->definition.rows[row].layout == layout);
    }
    menu.addAction("Add Chart…", this, [this, row] { pickChartForRow(row); });
    menu.addSeparator();
    menu.addAction("Delete Row", this, [this, row] { deleteRow(row); });
    menu.exec(global);
}

void DashboardView::showCanvasMenu(const QPoint& global) {
    QMenu menu(panel_);
    QAction* add_row = menu.addAction("Add Row", this, &DashboardView::addRow);
    add_row->setEnabled(dashboard() != nullptr);
    const Shown* selected = selectedShown();
    QAction* colour = menu.addAction("Color the 3D Objects Like the Chart", this, [this] { colourLikeChart(selectedShown()); });
    colour->setEnabled(selected != nullptr);
    if (dashboard() != nullptr) {
        menu.addSeparator();
        menu.addAction("Edit Dashboard…", this, [this] { s_.tree.editDashboard(dashboard_id_); });
    }
    menu.exec(global);
}

void DashboardView::selectRow(int row) {
    selected_row_ = row;
    if (row >= 0) {
        selected_cell_ = {};
    }
    updateSelectionFrames();
}

void DashboardView::selectCell(const Slot& slot) {
    selected_cell_ = slot;
    if (slot.row >= 0) {
        selected_row_ = -1;
    }
    updateSelectionFrames();
}

void DashboardView::updateSelectionFrames() {
    for (size_t r = 0; r < row_widgets_.size(); ++r) {
        static_cast<RowWidget*>(row_widgets_[r])->setSelected(static_cast<int>(r) == selected_row_);
    }
    for (const Shown& shown : shown_) {
        auto* cell = static_cast<CellWidget*>(shown.widget->parentWidget());
        const bool single = !chart_id_.isEmpty();
        cell->setSelected(!single && shown.slot.row == selected_cell_.row && shown.slot.column == selected_cell_.column &&
                          shown.slot.row >= 0);
    }
}

const DashboardView::Shown* DashboardView::selectedShown() const {
    if (!chart_id_.isEmpty()) {
        return shown_.empty() ? nullptr : &shown_.front();
    }
    for (const Shown& shown : shown_) {
        if (shown.slot.row == selected_cell_.row && shown.slot.column == selected_cell_.column && shown.slot.row >= 0) {
            return &shown;
        }
    }
    return nullptr;
}

// --- Composition ---------------------------------------------------------------

void DashboardView::editRows(const std::function<void(std::vector<DashboardRow>&)>& change) {
    const DashboardDocument* board = dashboard();
    if (board == nullptr) {
        return;
    }
    DashboardDefinition definition = board->definition;
    change(definition.rows);
    for (DashboardRow& row : definition.rows) {
        if (static_cast<int>(row.chart_ids.size()) > DashboardRow::capacity(row.layout)) {
            row.chart_ids.resize(static_cast<size_t>(DashboardRow::capacity(row.layout)));
        }
    }
    s_.store.updateDashboard(dashboard_id_, definition);
}

void DashboardView::addRow() {
    editRows([](std::vector<DashboardRow>& rows) { rows.push_back(DashboardRow()); });
    // The new row is selected once the view is rebuilt.
    if (const DashboardDocument* board = dashboard()) {
        selected_row_ = static_cast<int>(board->definition.rows.size()) - 1;
        selected_cell_ = {};
    }
}

void DashboardView::setLayout(int row, DashboardRow::Layout layout) {
    const DashboardDocument* board = dashboard();
    if (board == nullptr || row < 0 || row >= static_cast<int>(board->definition.rows.size())) {
        return;
    }
    if (static_cast<int>(board->definition.rows[row].chart_ids.size()) > DashboardRow::capacity(layout) &&
        !services::popup::confirmation(panel_, "The row holds two charts: the second one leaves the dashboard "
                                               "(it stays in the tree). Continue?")) {
        return;
    }
    editRows([row, layout](std::vector<DashboardRow>& rows) { rows[row].layout = layout; });
}

void DashboardView::addChartToRow(int row, const QString& chart_id) {
    const DashboardDocument* board = dashboard();
    if (board == nullptr || s_.store.tree().chart(chart_id) == nullptr) {
        return;
    }
    const int count = static_cast<int>(board->definition.rows.size());
    if (row < 0 || row >= count) {
        editRows([&chart_id](std::vector<DashboardRow>& rows) {
            DashboardRow added;
            added.chart_ids.push_back(chart_id);
            rows.push_back(added);
        });
        return;
    }
    const DashboardRow& target = board->definition.rows[row];
    if (static_cast<int>(target.chart_ids.size()) >= DashboardRow::capacity(target.layout) &&
        target.layout != DashboardRow::Layout::One) {
        s_.session.setStatusMessage("Dashboard", "The row is full: drop the chart on a chart to replace it");
        return;
    }
    editRows([row, &chart_id](std::vector<DashboardRow>& rows) {
        // A full one-chart row becomes a two-chart row.
        if (rows[row].layout == DashboardRow::Layout::One && !rows[row].chart_ids.empty()) {
            rows[row].layout = DashboardRow::Layout::Two;
        }
        rows[row].chart_ids.push_back(chart_id);
    });
}

void DashboardView::pickChartForRow(int row) {
    const DashboardTree& tree = s_.store.tree();
    if (tree.charts.empty()) {
        services::popup::information(panel_, "The tree has no chart: add one in the Dashboards panel.");
        return;
    }
    // "Folder / Sub / Chart", sorted.
    QStringList labels;
    QHash<QString, QString> ids;
    for (const ChartDocument& chart : tree.charts) {
        QStringList path{chart.definition.name};
        for (const DashboardFolder* folder = tree.folder(chart.folder_id); folder != nullptr;
             folder = tree.folder(folder->parent_id)) {
            path.prepend(folder->name);
            if (path.size() > 32) {
                break;
            }
        }
        QString label = path.join(" / ");
        while (ids.contains(label)) {
            label += ' ';
        }
        labels << label;
        ids.insert(label, chart.id);
    }
    labels.sort(Qt::CaseInsensitive);
    bool ok = false;
    const QString chosen = QInputDialog::getItem(panel_, "Add Chart", "Chart", labels, 0, false, &ok);
    if (ok) {
        addChartToRow(row, ids.value(chosen));
    }
}

void DashboardView::deleteRow(int row) {
    selected_row_ = -1;
    editRows([row](std::vector<DashboardRow>& rows) {
        if (row >= 0 && row < static_cast<int>(rows.size())) {
            rows.erase(rows.begin() + row);
        }
    });
}

void DashboardView::removeFromDashboard(const Slot& slot) {
    selected_cell_ = {};
    editRows([slot](std::vector<DashboardRow>& rows) {
        if (slot.row < 0 || slot.row >= static_cast<int>(rows.size())) {
            return;
        }
        auto& charts = rows[slot.row].chart_ids;
        if (slot.column >= 0 && slot.column < static_cast<int>(charts.size())) {
            charts.erase(charts.begin() + slot.column);
        }
    });
}

QString DashboardView::draggedChart(const QMimeData* mime, QObject* source) const {
    // A chart dragged from the Dashboards tree: its current item.
    if (source == nullptr || source != s_.tree.treeWidget()) {
        return {};
    }
    Q_UNUSED(mime)
    const QTreeWidgetItem* item = s_.tree.treeWidget()->currentItem();
    const QString key = item != nullptr ? item->data(0, Qt::UserRole).toString() : QString();
    return s_.store.tree().chart(key) != nullptr ? key : QString();
}

bool DashboardView::acceptsDrop(const QMimeData* mime, QObject* source) const {
    if (dashboard() == nullptr) {
        return false;
    }
    return mime->hasFormat(QLatin1String(kMime)) || !draggedChart(mime, source).isEmpty();
}

void DashboardView::drop(const QMimeData* mime, QObject* source, int target_row, int target_column, bool before) {
    const DashboardDocument* board = dashboard();
    if (board == nullptr) {
        return;
    }
    const int count = static_cast<int>(board->definition.rows.size());
    if (const QString chart_id = draggedChart(mime, source); !chart_id.isEmpty()) {
        if (target_row >= 0 && target_column >= 0) {
            const DashboardRow& row = board->definition.rows[target_row];
            if (static_cast<int>(row.chart_ids.size()) >= DashboardRow::capacity(row.layout)) {
                // On a chart of a full row: the dropped chart takes its place.
                editRows([target_row, target_column, &chart_id](std::vector<DashboardRow>& rows) {
                    rows[target_row].chart_ids[target_column] = chart_id;
                });
                return;
            }
        }
        addChartToRow(target_row, chart_id);
        return;
    }
    const QStringList parts = QString::fromUtf8(mime->data(QLatin1String(kMime))).split(':');
    if (parts.value(0) == QLatin1String("row")) {
        const int from = parts.value(1).toInt();
        if (from < 0 || from >= count) {
            return;
        }
        int to = target_row < 0 ? count : (before ? target_row : target_row + 1);
        if (to == from || to == from + 1) {
            return;
        }
        editRows([from, &to](std::vector<DashboardRow>& rows) {
            const DashboardRow moved = rows[from];
            rows.erase(rows.begin() + from);
            if (to > from) {
                --to;
            }
            rows.insert(rows.begin() + to, moved);
        });
        selected_row_ = -1;
        return;
    }
    if (parts.value(0) != QLatin1String("cell")) {
        return;
    }
    const int from_row = parts.value(1).toInt(), from_column = parts.value(2).toInt();
    if (from_row < 0 || from_row >= count || from_column < 0 ||
        from_column >= static_cast<int>(board->definition.rows[from_row].chart_ids.size())) {
        return;
    }
    selected_cell_ = {};
    if (target_row >= 0 && target_column >= 0) {
        // Chart on chart: they swap places.
        if (target_row == from_row && target_column == from_column) {
            return;
        }
        editRows([=](std::vector<DashboardRow>& rows) {
            std::swap(rows[from_row].chart_ids[from_column], rows[target_row].chart_ids[target_column]);
        });
        return;
    }
    if (target_row == from_row) {
        return;
    }
    const QString chart_id = board->definition.rows[from_row].chart_ids[from_column];
    if (target_row >= 0) {
        const DashboardRow& row = board->definition.rows[target_row];
        if (static_cast<int>(row.chart_ids.size()) >= DashboardRow::capacity(row.layout) &&
            row.layout != DashboardRow::Layout::One) {
            s_.session.setStatusMessage("Dashboard", "The row is full: drop the chart on a chart to swap them");
            return;
        }
    }
    editRows([=](std::vector<DashboardRow>& rows) {
        rows[from_row].chart_ids.erase(rows[from_row].chart_ids.begin() + from_column);
        if (target_row < 0) {
            DashboardRow added;
            added.chart_ids.push_back(chart_id);
            rows.push_back(added);
            return;
        }
        if (rows[target_row].layout == DashboardRow::Layout::One && !rows[target_row].chart_ids.empty()) {
            rows[target_row].layout = DashboardRow::Layout::Two;
        }
        rows[target_row].chart_ids.push_back(chart_id);
    });
}

void DashboardView::runDrag(QWidget* source, const QString& payload) {
    auto* mime = new QMimeData;
    mime->setData(QLatin1String(kMime), payload.toUtf8());
    auto* drag = new QDrag(source);
    drag->setMimeData(mime);
    drag->setPixmap(source->grab().scaledToWidth(std::min(240, source->width()), Qt::SmoothTransformation));
    dragging_ = true;
    drag->exec(Qt::MoveAction);
    dragging_ = false;
    if (rebuild_pending_) {
        rebuild_pending_ = false;
        QTimer::singleShot(0, this, [this] { applyTreeChange(); });
    }
}

// --- PDF -------------------------------------------------------------------------

void DashboardView::exportPdf() {
    if (!chart_id_.isEmpty()) {
        if (!shown_.empty()) {
            exportChartPdf(shown_.front());
        }
        return;
    }
    const DashboardDocument* board = dashboard();
    if (board == nullptr) {
        return;
    }
    const QString path = QFileDialog::getSaveFileName(panel_, "PDF Export", safeFileName(board->definition.name) + ".pdf", "PDF files (*.pdf)");
    if (path.isEmpty()) {
        return;
    }
    const QString title = board->definition.title.isEmpty() ? board->definition.name : board->definition.title;
    if (writePdf(path, title, board->definition.subtitle, board->definition.rows, false)) {
        s_.session.setStatusMessage("Dashboard", QString("Exported to %1").arg(QFileInfo(path).fileName()));
    }
}

void DashboardView::exportChartPdf(const Shown& shown) {
    const ChartDocument* chart = s_.store.tree().chart(shown.chart_id);
    if (chart == nullptr) {
        return;
    }
    const QString chart_id = shown.chart_id;
    const QString path = QFileDialog::getSaveFileName(panel_, "Export PDF", safeFileName(chart->definition.name) + ".pdf", "PDF files (*.pdf)");
    if (path.isEmpty()) {
        return;
    }
    DashboardRow row;
    row.chart_ids = {chart_id};
    if (writePdf(path, chart->definition.name, chart->definition.description, {row}, true)) {
        s_.session.setStatusMessage("Dashboard", QString("Exported to %1").arg(QFileInfo(path).fileName()));
    }
}

// A static rendering: A4 landscape, the title and subtitle, then the rows,
// two per page (one chart alone fills its page).
bool DashboardView::writePdf(const QString& path, const QString& title, const QString& subtitle, const std::vector<DashboardRow>& rows, bool single) {
    QPdfWriter writer(path);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageOrientation(QPageLayout::Landscape);
    writer.setPageMargins(QMarginsF(10, 10, 10, 10), QPageLayout::Millimeter);
    writer.setResolution(96);
    writer.setTitle(title);
    writer.setCreator(QStringLiteral("Bonsai Viewer"));
    QPainter painter(&writer);
    if (!painter.isActive()) {
        services::popup::information(panel_, QString("Cannot write %1").arg(QFileInfo(path).fileName()));
        return false;
    }
    const ChartTheme theme = ChartTheme::print();
    const QRectF page(QPointF(0, 0), QSizeF(writer.width(), writer.height()));
    QFont base = painter.font();
    base.setPixelSize(11);
    painter.setFont(base);

    QFont title_font = base;
    title_font.setPixelSize(22);
    title_font.setBold(true);
    painter.setFont(title_font);
    painter.setPen(theme.text);
    double y = 0;
    painter.drawText(QRectF(0, y, page.width(), 30), Qt::AlignLeft | Qt::AlignVCenter, QFontMetricsF(title_font).elidedText(title, Qt::ElideRight, page.width()));
    y += 30;
    if (!subtitle.isEmpty()) {
        QFont subtitle_font = base;
        subtitle_font.setPixelSize(13);
        painter.setFont(subtitle_font);
        painter.setPen(theme.muted);
        // The PDF has room for the full subtitle.
        const QRectF bounds = painter.boundingRect(QRectF(0, y, page.width(), 200), Qt::TextWordWrap, subtitle);
        painter.drawText(QRectF(0, y, page.width(), bounds.height()), Qt::TextWordWrap, subtitle);
        y += bounds.height() + 4;
    }
    painter.setFont(base);
    y += 6;

    const DashboardTree& tree = s_.store.tree();
    const double header = y;
    const double row_height = single ? page.height() - header : (page.height() - header) / 2 - 6;
    int pending = 0;
    for (const DashboardRow& row : rows) {
        if (y + row_height > page.height() + 0.5) {
            writer.newPage();
            y = 0;
        }
        const auto factors = stretches(row.layout);
        const double total = std::accumulate(factors.begin(), factors.end(), 0.0);
        double x = 0;
        for (size_t c = 0; c < factors.size(); ++c) {
            const double width = page.width() * factors[c] / total;
            const QRectF cell(x + 3, y, width - 6, row_height);
            x += width;
            if (c >= row.chart_ids.size()) {
                continue;
            }
            const ChartDocument* chart = tree.chart(row.chart_ids[c]);
            if (chart == nullptr) {
                continue;
            }
            painter.setPen(QPen(theme.grid, 1));
            painter.setBrush(Qt::NoBrush);
            painter.drawRoundedRect(cell, 4, 4);
            QFont bold = base;
            bold.setBold(true);
            painter.setFont(bold);
            painter.setPen(theme.text);
            painter.drawText(QRectF(cell.left() + 8, cell.top() + 4, cell.width() - 16, kTitleHeight),
                             Qt::AlignLeft | Qt::AlignVCenter,
                             QFontMetricsF(bold).elidedText(chart->definition.name, Qt::ElideRight, cell.width() - 16));
            painter.setFont(base);
            const QString key = (single ? QStringLiteral("chart/") : dashboard_id_ + "/") + chart->id;
            const auto result = s_.evaluator.result(key, chart->definition, filtersFor(chart->id), on_box_);
            if (result == nullptr && chart->definition.type != ChartType::Text) {
                ++pending;
            }
            paintChart(painter, cell.adjusted(8, kTitleHeight + 6, -8, -8), chart->definition, result.get(), {}, theme);
        }
        y += row_height + 12;
    }
    painter.end();
    if (pending > 0) {
        s_.session.setStatusMessage("Dashboard", QString("%1 chart(s) were still evaluating: export again to have them").arg(pending));
    }
    return true;
}

} // namespace bonsaiviewer::modules::dashboard
