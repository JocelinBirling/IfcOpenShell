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

#include "ChartCache.h"

namespace bonsaiviewer::modules::dashboard {

void ChartCache::insert(const QString& key, const QString& signature, std::shared_ptr<const ChartResult> result) {
    entries_.insert(key, {signature, std::move(result)});
}

std::shared_ptr<const ChartResult> ChartCache::find(const QString& key, const QString& signature) const {
    const auto found = entries_.constFind(key);
    if (found == entries_.constEnd() || found->signature != signature) {
        return nullptr;
    }
    return found->result;
}

int ChartCache::invalidateChart(const QString& chart_id) {
    int dropped = 0;
    for (auto it = entries_.begin(); it != entries_.end();) {
        if (chartOfKey(it.key()) == chart_id) {
            it = entries_.erase(it);
            ++dropped;
        } else {
            ++it;
        }
    }
    return dropped;
}

QString ChartCache::chartOfKey(const QString& key) {
    const qsizetype slash = key.lastIndexOf('/');
    return slash < 0 ? key : key.mid(slash + 1);
}

} // namespace bonsaiviewer::modules::dashboard
