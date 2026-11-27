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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_CHARTCACHE_H
#define IFCINTERFACE_MODULES_DASHBOARD_CHARTCACHE_H

#include "ChartData.h"

#include <memory>
#include <QHash>
#include <QString>

namespace bonsaiviewer::modules::dashboard {

// BonsaiViewer25 — the evaluated charts, by evaluation key: "<dashboard
// id>/<chart id>" for a chart in a dashboard, "chart/<chart id>" for a
// chart shown alone. A result is used only for the signature (the
// configuration, filters, box and models) it was computed with.
class ChartCache {
  public:
    void insert(const QString& key, const QString& signature, std::shared_ptr<const ChartResult> result);
    // Null when the key has no result for this signature.
    std::shared_ptr<const ChartResult> find(const QString& key, const QString& signature) const;
    bool contains(const QString& key) const { return entries_.contains(key); }
    // Drops the results of a chart, in every dashboard (a changed or
    // deleted chart). Returns how many were dropped.
    int invalidateChart(const QString& chart_id);
    void clear() { entries_.clear(); }
    int size() const { return static_cast<int>(entries_.size()); }

    // The chart of an evaluation key.
    static QString chartOfKey(const QString& key);

  private:
    struct Entry {
        QString signature;
        std::shared_ptr<const ChartResult> result;
    };
    QHash<QString, Entry> entries_;
};

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_CHARTCACHE_H
