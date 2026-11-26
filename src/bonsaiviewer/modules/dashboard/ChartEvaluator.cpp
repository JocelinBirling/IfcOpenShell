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

#include "ChartEvaluator.h"

#include "../../../ifcviewer/SceneLoader.h"
#include "../../ElementRegistry.h"
#include "../../services/EntitySetStore.h"
#include "../../services/IdsBridge.h"
#include "../../services/IfcDataAccess.h"
#include "../../services/RelationValues.h"
#include "../../SessionState.h"
#include "DashboardModel.h"

#include <algorithm>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QTimer>
#include <sstream>
#include <unordered_set>

namespace bonsaiviewer::modules::dashboard {

namespace {

// Elements read per event-loop turn: the GUI stays responsive.
constexpr size_t kChunk = 400;
// Scopes from this size show a progress bar in the status bar.
constexpr size_t kProgressFrom = 3000;

QVariant propertyVariant(const property_value& value) {
    if (value.is_null()) {
        return {};
    }
    if (const auto* number = value.get_if<double>()) {
        return *number;
    }
    if (const auto* number = value.get_if<std::int64_t>()) {
        return static_cast<qlonglong>(*number);
    }
    if (const auto* flag = value.get_if<bool>()) {
        return QString(*flag ? "True" : "False");
    }
    if (const auto* text = value.get_if<std::string>()) {
        return QString::fromStdString(*text);
    }
    std::ostringstream stream;
    stream << value;
    return QString::fromStdString(stream.str());
}

QVariant findProperty(const element_properties& sets, const ChartField& field) {
    // An empty Pset searches every set.
    for (const auto& [set_name, properties] : sets) {
        if (!field.pset.isEmpty() && QString::fromStdString(set_name) != field.pset) {
            continue;
        }
        const auto found = properties.find(field.property.toStdString());
        if (found != properties.end()) {
            return propertyVariant(found->second);
        }
    }
    return {};
}

QString relationKey(ChartField::Source source) {
    switch (source) {
    case ChartField::Source::IfcSite:
        return QStringLiteral("site");
    case ChartField::Source::IfcBuilding:
        return QStringLiteral("building");
    case ChartField::Source::IfcBuildingStorey:
        return QStringLiteral("storey");
    default:
        return {};
    }
}

// The property sets of one element, read once for all its fields.
struct ElementSets {
    bool read = false;
    element_properties psets;
    element_properties qtos;
};

QVariant readField(services::IfcDataAccess& data_access, std::uint32_t object_id, const ChartField& field, ElementSets& sets) {
    switch (field.source) {
    case ChartField::Source::None:
        return {};
    case ChartField::Source::Property: {
        if (!sets.read) {
            sets.psets = data_access.propertySets(object_id);
            sets.qtos = data_access.quantitySets(object_id);
            sets.read = true;
        }
        QVariant value = findProperty(sets.psets, field);
        if (!value.isValid()) {
            value = findProperty(sets.qtos, field);
        }
        return value;
    }
    case ChartField::Source::IfcClass: {
        const auto type = data_access.ifcClass(object_id);
        return type ? QVariant(*type) : QVariant();
    }
    default: {
        const auto entity = data_access.entity(object_id);
        if (!entity) {
            return {};
        }
        const QString value = services::relations::value(*entity, relationKey(field.source), QString());
        return value.isEmpty() ? QVariant() : QVariant(value);
    }
    }
}

} // namespace

ChartEvaluator::ChartEvaluator(SessionState& session,
                               services::IdsBridge& bridge,
                               services::IfcDataAccess& data_access,
                               services::EntitySetStore& box,
                               QObject* parent)
    : QObject(parent), session_(session), bridge_(bridge), data_access_(data_access), box_(box) {
    // A load fires several signals in a row: one invalidation for them all.
    invalidate_timer_ = new QTimer(this);
    invalidate_timer_->setSingleShot(true);
    invalidate_timer_->setInterval(800);
    connect(invalidate_timer_, &QTimer::timeout, this, &ChartEvaluator::invalidated);
    connect(&session_, &SessionState::modelsChanged, this, &ChartEvaluator::invalidate);
    connect(&session_, &SessionState::modelGeometryReady, this, &ChartEvaluator::invalidate);
    connect(&session_, &SessionState::modelDataSourceReady, this, &ChartEvaluator::invalidate);
    connect(&session_, &SessionState::projectReset, this, &ChartEvaluator::invalidate);
    connect(&box_, &services::EntitySetStore::currentChanged, this, [this] {
        ++box_generation_;
        emit boxChanged();
    });
}

bool ChartEvaluator::hasModels() const {
    return !session_.sessionModelIds().isEmpty();
}

void ChartEvaluator::invalidate() {
    ++generation_;
    cache_.clear();
    cancel();
    invalidate_timer_->start();
}

QString ChartEvaluator::signature(const ChartDefinition& definition,
                                  const std::vector<ActiveFilter>& filters,
                                  bool on_box) const {
    ChartDocument document;
    document.definition = definition;
    QJsonObject json = chartToJson(document);
    // Presentation only: no new evaluation for these.
    for (const char* key : {"name", "description", "x_title", "y_title", "palette", "text", "bar_colours", "display"}) {
        json.remove(key);
    }
    QJsonArray filter_json;
    for (const ActiveFilter& filter : filters) {
        QStringList values(filter.values.begin(), filter.values.end());
        values.sort();
        filter_json.append(QJsonArray{fieldSourceKey(filter.field.source), filter.field.pset, filter.field.property, values.join(QChar(0x1F))});
    }
    json["active_filters"] = filter_json;
    json["box"] = on_box ? box_generation_ : -1;
    json["generation"] = generation_;
    return QString::fromUtf8(QJsonDocument(json).toJson(QJsonDocument::Compact));
}

std::shared_ptr<const ChartResult> ChartEvaluator::result(const QString& key,
                                                          const ChartDefinition& definition,
                                                          const std::vector<ActiveFilter>& filters,
                                                          bool on_box) const {
    return cache_.find(key, signature(definition, filters, on_box));
}

void ChartEvaluator::request(const QString& key,
                             const ChartDefinition& definition,
                             const std::vector<ActiveFilter>& filters,
                             bool on_box,
                             bool force) {
    if (!force && result(key, definition, filters, on_box) != nullptr) {
        emit resultReady(key);
        return;
    }
    Job job;
    job.serial = ++next_serial_;
    job.key = key;
    job.definition = definition;
    job.filters = filters;
    job.on_box = on_box;
    job.signature = signature(definition, filters, on_box);
    // One evaluation per key: a newer request replaces the queued one.
    queue_.erase(std::remove_if(queue_.begin(), queue_.end(), [&key](const Job& queued) { return queued.key == key; }),
                 queue_.end());
    queue_.push_back(std::move(job));
    if (running_ == nullptr) {
        startNext();
    }
}

void ChartEvaluator::cancel() {
    queue_.clear();
    if (running_ != nullptr && running_->progress) {
        session_.endProgress();
    }
    running_.reset();
}

void ChartEvaluator::invalidateChart(const QString& chart_id) {
    cache_.invalidateChart(chart_id);
    queue_.erase(std::remove_if(queue_.begin(), queue_.end(), [&chart_id](const Job& queued) { return ChartCache::chartOfKey(queued.key) == chart_id; }),
                 queue_.end());
    if (running_ != nullptr && ChartCache::chartOfKey(running_->key) == chart_id) {
        if (running_->progress) {
            session_.endProgress();
        }
        running_.reset();
        QTimer::singleShot(0, this, [this] { startNext(); });
    }
}

void ChartEvaluator::startNext() {
    if (running_ != nullptr || queue_.empty()) {
        return;
    }
    running_ = std::make_unique<Job>(std::move(queue_.front()));
    queue_.pop_front();
    Job& job = *running_;
    if (job.definition.type == ChartType::Text) {
        finish(ChartResult());
        return;
    }
    for (std::uint32_t model : session_.sessionModelIds()) {
        job.models.push_back(model);
    }
    if (job.models.empty()) {
        ChartResult result;
        result.message = "No model loaded";
        finish(result);
        return;
    }
    job.roles = recordRoles(job.definition);
    if (job.definition.selection.facets.empty()) {
        // No filter: every element of the loaded models.
        for (std::uint32_t model : job.models) {
            for (const auto& info : session_.elementRegistry()->basicElementInfoForModel(model)) {
                job.scope.push_back(info.object_id);
            }
        }
        job.model_index = job.models.size();
        selectNextModel();
        return;
    }
    selectNextModel();
}

// The IDS filter, one model after the other; then the box and the reading.
void ChartEvaluator::selectNextModel() {
    Job& job = *running_;
    while (job.model_index < job.models.size()) {
        const std::uint32_t model = job.models[job.model_index];
        const QString path = ifcPath(model);
        if (path.isEmpty() || !QFileInfo::exists(path)) {
            ++job.model_index;
            continue;
        }
        const quint64 serial = job.serial;
        QPointer<ChartEvaluator> self(this);
        bridge_.preview(path, job.definition.selection, [self, serial, model](bool ok, std::vector<int> express_ids, const QString&) {
            if (self == nullptr || !self->isRunning(serial)) {
                return;
            }
            Job& running = *self->running_;
            if (ok) {
                const auto ids = self->objectIds(model, express_ids);
                running.scope.insert(running.scope.end(), ids.begin(), ids.end());
            }
            ++running.model_index;
            self->selectNextModel();
        });
        return;
    }
    if (job.on_box) {
        const auto& box = box_.current();
        const std::unordered_set<std::uint32_t> in_box(box.begin(), box.end());
        job.scope.erase(std::remove_if(job.scope.begin(), job.scope.end(), [&in_box](std::uint32_t id) { return in_box.count(id) == 0; }),
                        job.scope.end());
    }
    job.records.reserve(job.scope.size());
    if (job.scope.size() >= kProgressFrom) {
        job.progress = true;
        session_.beginProgress(QString("Chart %1").arg(job.definition.name));
    }
    extractChunk();
}

void ChartEvaluator::extractChunk() {
    Job& job = *running_;
    const size_t end = std::min(job.scope.size(), job.next + kChunk);
    std::vector<ChartField> fields;
    for (const QString& role : job.roles) {
        fields.push_back(job.definition.field(role));
    }
    for (; job.next < end; ++job.next) {
        const std::uint32_t object_id = job.scope[job.next];
        ElementSets sets;
        bool kept = true;
        for (const ActiveFilter& filter : job.filters) {
            if (!filter.values.contains(dimensionLabel(readField(data_access_, object_id, filter.field, sets)))) {
                kept = false;
                break;
            }
        }
        if (!kept) {
            continue;
        }
        ChartRecord record;
        record.object_id = object_id;
        record.values.reserve(fields.size());
        for (const ChartField& field : fields) {
            record.values.push_back(readField(data_access_, object_id, field, sets));
        }
        job.records.push_back(std::move(record));
    }
    if (job.next < job.scope.size()) {
        if (job.progress) {
            session_.setProgress(static_cast<int>(100 * job.next / job.scope.size()));
        }
        const quint64 serial = job.serial;
        QTimer::singleShot(0, this, [this, serial] {
            if (isRunning(serial)) {
                extractChunk();
            }
        });
        return;
    }
    finish(computeChart(job.definition, job.roles, job.records));
}

void ChartEvaluator::finish(ChartResult result) {
    std::unique_ptr<Job> job = std::move(running_);
    if (job->progress) {
        session_.endProgress();
    }
    cache_.insert(job->key, job->signature, std::make_shared<const ChartResult>(std::move(result)));
    emit resultReady(job->key);
    // The next one from the event loop: a slot of resultReady may queue more.
    QTimer::singleShot(0, this, [this] { startNext(); });
}

QVariant ChartEvaluator::fieldValue(std::uint32_t object_id, const ChartField& field) const {
    ElementSets sets;
    return readField(data_access_, object_id, field, sets);
}

std::vector<std::uint32_t> ChartEvaluator::objectIds(std::uint32_t session_model_id,
                                                     const std::vector<int>& express_ids) const {
    QHash<int, std::uint32_t> object_id_by_ifc_id;
    for (const auto& info : session_.elementRegistry()->basicElementInfoForModel(session_model_id)) {
        object_id_by_ifc_id.insert(info.ifc_id, info.object_id);
    }
    std::vector<std::uint32_t> object_ids;
    object_ids.reserve(express_ids.size());
    for (int id : express_ids) {
        const auto found = object_id_by_ifc_id.constFind(id);
        if (found != object_id_by_ifc_id.cend()) {
            object_ids.push_back(found.value());
        }
    }
    return object_ids;
}

QString ChartEvaluator::ifcPath(std::uint32_t session_model_id) const {
    auto* loader = session_.loader();
    return (loader != nullptr && session_model_id != 0) ? loader->filePath(session_model_id) : QString();
}

} // namespace bonsaiviewer::modules::dashboard
