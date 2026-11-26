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

#include "DashboardStore.h"

#include "../../services/PersistenceService.h"

#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>
#include <QTimer>
#include <QUuid>

namespace bonsaiviewer::modules::dashboard {

namespace {

constexpr auto kStoreDocument = "dashboards.json";

} // namespace

DashboardStore::DashboardStore(QObject* parent)
    : QObject(parent), save_timer_(new QTimer(this)) {
    save_timer_->setSingleShot(true);
    save_timer_->setInterval(300);
    connect(save_timer_, &QTimer::timeout, this, [this]() { save(); });
    load();
}

// The pending write is flushed while the store still holds its data.
DashboardStore::~DashboardStore() {
    if (save_timer_->isActive()) {
        save();
    }
}

void DashboardStore::commit() {
    save_timer_->start();
    emit changed();
}

QString DashboardStore::addFolder(const QString& name, const QString& parent_id) {
    DashboardFolder entry{QUuid::createUuid().toString(), name, parent_id};
    tree_.folders.push_back(entry);
    commit();
    return entry.id;
}

void DashboardStore::renameFolder(const QString& id, const QString& name) {
    for (auto& entry : tree_.folders) {
        if (entry.id == id) {
            entry.name = name;
            commit();
            return;
        }
    }
}

QString DashboardStore::addChart(const ChartDocument& document, const QString& folder_id) {
    ChartDocument stored = document;
    stored.id = QUuid::createUuid().toString();
    stored.folder_id = folder_id;
    tree_.charts.push_back(stored);
    commit();
    return stored.id;
}

void DashboardStore::updateChart(const QString& id, const ChartDefinition& definition) {
    if (ChartDocument* chart = tree_.chart(id)) {
        chart->definition = definition;
        emit chartChanged(id);
        commit();
    }
}

QString DashboardStore::addDashboard(const DashboardDocument& document, const QString& folder_id) {
    DashboardDocument stored = document;
    stored.id = QUuid::createUuid().toString();
    stored.folder_id = folder_id;
    tree_.dashboards.push_back(stored);
    commit();
    return stored.id;
}

void DashboardStore::updateDashboard(const QString& id, const DashboardDefinition& definition) {
    if (DashboardDocument* dashboard = tree_.dashboard(id)) {
        dashboard->definition = definition;
        commit();
    }
}

void DashboardStore::removeNode(const QString& id) {
    std::vector<QString> before;
    for (const auto& chart : tree_.charts) {
        before.push_back(chart.id);
    }
    tree_.remove(id);
    // A folder takes its charts with it.
    for (const QString& chart_id : before) {
        if (tree_.chart(chart_id) == nullptr) {
            emit chartChanged(chart_id);
        }
    }
    commit();
}

void DashboardStore::moveNode(const QString& id, const QString& new_parent) {
    if (!new_parent.isEmpty() && tree_.folder(new_parent) == nullptr) {
        return;
    }
    for (auto& entry : tree_.folders) {
        if (entry.id != id) {
            continue;
        }
        if (!new_parent.isEmpty() && tree_.folderIsInSubtree(new_parent, id)) {
            return;
        }
        if (entry.parent_id == new_parent) {
            return;
        }
        entry.parent_id = new_parent;
        commit();
        return;
    }
    if (ChartDocument* chart = tree_.chart(id); chart != nullptr && chart->folder_id != new_parent) {
        chart->folder_id = new_parent;
        chart->definition.name = tree_.uniqueName(new_parent, chart->definition.name);
        commit();
    } else if (DashboardDocument* dashboard = tree_.dashboard(id);
               dashboard != nullptr && dashboard->folder_id != new_parent) {
        dashboard->folder_id = new_parent;
        dashboard->definition.name = tree_.uniqueName(new_parent, dashboard->definition.name);
        commit();
    }
}

void DashboardStore::replaceTree(const DashboardTree& tree) {
    std::vector<QString> before;
    for (const auto& chart : tree_.charts) {
        before.push_back(chart.id);
    }
    tree_ = tree;
    for (const QString& chart_id : before) {
        emit chartChanged(chart_id);
    }
    commit();
}

bool DashboardStore::exportNode(const QString& id, const QString& file_path, QString& error) const {
    const DashboardTree node = extractNode(tree_, id);
    if (node.empty()) {
        error = "nothing to export";
        return false;
    }
    QSaveFile file(file_path);
    if (!file.open(QIODevice::WriteOnly)) {
        error = file.errorString();
        return false;
    }
    file.write(QJsonDocument(treeToJson(node)).toJson(QJsonDocument::Indented));
    if (!file.commit()) {
        error = file.errorString();
        return false;
    }
    return true;
}

std::vector<QString> DashboardStore::importFile(const QString& file_path, const QString& folder_id, QString& error) {
    QFile file(file_path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = "the file cannot be read";
        return {};
    }
    QJsonParseError parse_error;
    const QJsonDocument json = QJsonDocument::fromJson(file.readAll(), &parse_error);
    if (parse_error.error != QJsonParseError::NoError || !json.isObject()) {
        error = QString("not a JSON file (%1)").arg(parse_error.errorString());
        return {};
    }
    DashboardTree imported;
    if (!treeFromJson(json.object(), imported, error)) {
        return {};
    }
    if (imported.empty()) {
        error = "the file holds no folder, dashboard or chart";
        return {};
    }
    const auto roots = mergeTree(tree_, imported, folder_id);
    commit();
    return roots;
}

void DashboardStore::load() {
    const auto loaded = services::PersistenceService::instance().loadDocument(QLatin1String(kStoreDocument));
    if (!loaded || !loaded->isObject()) {
        return;
    }
    QString error;
    DashboardTree tree;
    if (treeFromJson(loaded->object(), tree, error)) {
        tree_ = tree;
    }
}

void DashboardStore::save() const {
    services::PersistenceService::instance().saveDocument(QLatin1String(kStoreDocument),
                                                          QJsonDocument(treeToJson(tree_)));
}

} // namespace bonsaiviewer::modules::dashboard
