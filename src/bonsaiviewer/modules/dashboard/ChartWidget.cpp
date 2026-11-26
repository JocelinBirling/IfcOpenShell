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

#include "ChartWidget.h"

#include <algorithm>
#include <QContextMenuEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>
#include <QWheelEvent>

namespace bonsaiviewer::modules::dashboard {

ChartWidget::ChartWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setMinimumSize(160, 120);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    state_.scroll = true;
}

void ChartWidget::setChart(const ChartDefinition& definition, std::shared_ptr<const ChartResult> result) {
    definition_ = definition;
    result_ = std::move(result);
    state_.hovered = -1;
    updateHighlight();
    update();
}

void ChartWidget::setSelection(const std::unordered_set<std::uint32_t>& selection) {
    selection_ = selection;
    updateHighlight();
    update();
}

void ChartWidget::setFilterValues(const QSet<QString>& values) {
    state_.checked = values;
    update();
}

void ChartWidget::updateHighlight() {
    state_.highlighted.clear();
    if (result_ == nullptr || selection_.empty()) {
        return;
    }
    for (size_t i = 0; i < result_->items.size(); ++i) {
        for (std::uint32_t object : result_->items[i].objects) {
            if (selection_.count(object) > 0) {
                state_.highlighted.insert(static_cast<int>(i));
                break;
            }
        }
    }
}

void ChartWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    hits_ = paintChart(painter, QRectF(rect()).adjusted(4, 2, -4, -4), definition_, result_.get(), state_, ChartTheme::screen(palette()), &max_first_row_);
    // A smaller cell or result: the first row stays in range.
    state_.first_row = std::min(state_.first_row, max_first_row_);
}

int ChartWidget::itemAt(const QPointF& position) const {
    // The last drawn element is on top.
    for (auto it = hits_.rbegin(); it != hits_.rend(); ++it) {
        if (it->shape.contains(position)) {
            return it->item;
        }
    }
    return -1;
}

std::vector<std::uint32_t> ChartWidget::objectsOf(int item) const {
    if (result_ == nullptr || item < 0 || item >= static_cast<int>(result_->items.size())) {
        return {};
    }
    return result_->items[static_cast<size_t>(item)].objects;
}

std::vector<std::uint32_t> ChartWidget::highlightedObjects() const {
    std::vector<std::uint32_t> objects;
    for (int item : state_.highlighted) {
        const auto& more = result_->items[static_cast<size_t>(item)].objects;
        objects.insert(objects.end(), more.begin(), more.end());
    }
    return objects;
}

void ChartWidget::mouseMoveEvent(QMouseEvent* event) {
    const int item = itemAt(event->position());
    if (item != state_.hovered) {
        state_.hovered = item;
        update();
    }
    if (item >= 0 && result_ != nullptr) {
        QToolTip::showText(event->globalPosition().toPoint(), itemTooltip(definition_, *result_, item), this);
    } else {
        QToolTip::hideText();
    }
    QWidget::mouseMoveEvent(event);
}

void ChartWidget::leaveEvent(QEvent* event) {
    if (state_.hovered >= 0) {
        state_.hovered = -1;
        update();
    }
    QWidget::leaveEvent(event);
}

void ChartWidget::wheelEvent(QWheelEvent* event) {
    // Nothing to scroll: the dashboard scrolls instead.
    if (max_first_row_ <= 0 || event->angleDelta().y() == 0) {
        event->ignore();
        return;
    }
    const int steps = event->angleDelta().y() / 120;
    const int rows = steps != 0 ? -3 * steps : (event->angleDelta().y() > 0 ? -1 : 1);
    const int first = std::clamp(state_.first_row + rows, 0, max_first_row_);
    // At an end, the dashboard scrolls on.
    if (first == state_.first_row) {
        event->ignore();
        return;
    }
    state_.first_row = first;
    event->accept();
    update();
}

void ChartWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    if (callbacks_.pressed) {
        callbacks_.pressed();
    }
    const int item = itemAt(event->position());
    if (item < 0) {
        return;
    }
    if (definition_.type == ChartType::Filter) {
        if (callbacks_.toggleFilter) {
            callbacks_.toggleFilter(result_->items[static_cast<size_t>(item)].key);
        }
        return;
    }
    const bool extend = event->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier);
    const bool selected = state_.highlighted.count(item) > 0;
    if (callbacks_.select) {
        callbacks_.select(objectsOf(item), extend && !selected, extend && selected);
    }
}

void ChartWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton) {
        return;
    }
    const int item = itemAt(event->position());
    if (item < 0 || definition_.type == ChartType::Filter) {
        if (item < 0 && callbacks_.doubleClickedEmpty) {
            callbacks_.doubleClickedEmpty();
        }
        return;
    }
    // The selected elements together; an element not selected alone.
    const auto objects = state_.highlighted.count(item) > 0 ? highlightedObjects() : objectsOf(item);
    if (callbacks_.isolate) {
        callbacks_.isolate(objects);
    }
}

void ChartWidget::contextMenuEvent(QContextMenuEvent* event) {
    const int item = itemAt(event->pos());
    std::vector<std::uint32_t> objects;
    if (item >= 0) {
        objects = state_.highlighted.count(item) > 0 ? highlightedObjects() : objectsOf(item);
    }
    if (callbacks_.menu) {
        callbacks_.menu(item, objects, event->globalPos());
    }
}

} // namespace bonsaiviewer::modules::dashboard
