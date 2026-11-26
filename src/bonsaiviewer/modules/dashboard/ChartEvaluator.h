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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_CHARTEVALUATOR_H
#define IFCINTERFACE_MODULES_DASHBOARD_CHARTEVALUATOR_H

#include "ChartData.h"

#include <cstdint>
#include <deque>
#include <memory>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <vector>

class QTimer;

namespace bonsaiviewer {
class SessionState;
}
namespace bonsaiviewer::services {
class EntitySetStore;
class IdsBridge;
class IfcDataAccess;
} // namespace bonsaiviewer::services

namespace bonsaiviewer::modules::dashboard {

// A Filter Chart of a dashboard with values picked: the other charts keep
// only the elements whose field value is one of them.
struct ActiveFilter {
    ChartField field;
    QSet<QString> values;
};

// BonsaiViewer25 — evaluates the charts on the loaded models, on demand:
// the elements of the chart's IDS filter (IdsBridge, one model after the
// other; all the elements without a filter), kept to the box (Run on Box)
// and to the dashboard filters, their field values read once each, in
// chunks on the GUI thread, then aggregated (computeChart). The result is
// cached until the models, the configuration, the filters or the box change.
class ChartEvaluator : public QObject {
    Q_OBJECT

  public:
    ChartEvaluator(SessionState& session,
                   bonsaiviewer::services::IdsBridge& bridge,
                   bonsaiviewer::services::IfcDataAccess& data_access,
                   bonsaiviewer::services::EntitySetStore& box,
                   QObject* parent = nullptr);

    bool hasModels() const;

    // The cached result of `key` (a chart in its dashboard) when it is up to
    // date for these options; null otherwise.
    std::shared_ptr<const ChartResult> result(const QString& key,
                                              const ChartDefinition& definition,
                                              const std::vector<ActiveFilter>& filters,
                                              bool on_box) const;
    // Queues an evaluation unless an up-to-date result is cached; `force`
    // evaluates again anyway (Refresh). resultReady follows either way.
    void request(const QString& key,
                 const ChartDefinition& definition,
                 const std::vector<ActiveFilter>& filters,
                 bool on_box,
                 bool force = false);
    // Drops the queued and running evaluations (a dashboard closed).
    void cancel();

    // The value of a field on one object, as the charts read it.
    QVariant fieldValue(std::uint32_t object_id, const ChartField& field) const;

  signals:
    void resultReady(const QString& key);
    // The models changed: the cached results are stale.
    void invalidated();
    // The box changed: the results of Run on Box are stale.
    void boxChanged();

  private:
    struct Job {
        QString key;
        ChartDefinition definition;
        std::vector<ActiveFilter> filters;
        bool on_box = false;
        QString signature;
        std::vector<std::uint32_t> models;
        size_t model_index = 0;
        std::vector<std::uint32_t> scope;
        size_t next = 0;
        std::vector<QString> roles;
        std::vector<ChartRecord> records;
        bool progress = false;
    };
    struct Entry {
        QString signature;
        std::shared_ptr<const ChartResult> result;
    };

    QString signature(const ChartDefinition& definition, const std::vector<ActiveFilter>& filters, bool on_box) const;
    void startNext();
    void selectNextModel();
    void extractChunk();
    void finish(ChartResult result);
    std::vector<std::uint32_t> objectIds(std::uint32_t session_model_id, const std::vector<int>& express_ids) const;
    QString ifcPath(std::uint32_t session_model_id) const;
    void invalidate();

    SessionState& session_;
    bonsaiviewer::services::IdsBridge& bridge_;
    bonsaiviewer::services::IfcDataAccess& data_access_;
    bonsaiviewer::services::EntitySetStore& box_;
    QHash<QString, Entry> cache_;
    std::deque<Job> queue_;
    std::unique_ptr<Job> running_;
    int generation_ = 0; // bumped when the models change: stale callbacks are dropped
    int box_generation_ = 0;
    QTimer* invalidate_timer_ = nullptr;
};

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_CHARTEVALUATOR_H
