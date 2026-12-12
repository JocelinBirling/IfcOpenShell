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

#ifndef IFCINTERFACE_MODULES_SVG_PLANS_PLANGENERATION_H
#define IFCINTERFACE_MODULES_SVG_PLANS_PLANGENERATION_H

#include "../../components/Dialog.h"
#include "../../services/IdsBridge.h"
#include "Generator.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <QMap>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <vector>

class QCheckBox;
class QDoubleSpinBox;
class QLineEdit;
class QListWidget;
class QProgressDialog;
class QTableWidget;
class ViewportWindow;

namespace bonsaiviewer {
class SessionState;
}
namespace bonsaiviewer::services {
class IfcDataAccess;
}
namespace bonsaiviewer::modules::filters {
class SelectionEditor;
}
namespace bonsaiviewer::modules::unified_tree {
class UnifiedTreeView;
}
namespace bonsaiviewer::modules::external_documents {
class ExternalDocumentsView;
}

namespace bonsaiviewer::modules::svg_plans {

// A unified storey offered in the window: its name, elevation and the
// elements below it (object ids of the federation).
struct UnifiedStorey {
    QString name;
    double elevation = 0;
    bool has_elevation = false;
    std::vector<std::uint32_t> objects;
};

// BonsaiViewer43 — the SVG Generation window: the unified storeys (each with
// its cut height, the global one applied to all), the classes to draw
// (IfcSpace checked by default), the output folder.
class GenerationDialog : public components::Dialog {
    Q_OBJECT

  public:
    GenerationDialog(const std::vector<UnifiedStorey>& storeys,
                     const QMap<QString, int>& classes,
                     const QString& folder,
                     bonsaiviewer::services::IdsBridge& bridge,
                     std::function<QString()> ifc_path,
                     QWidget* parent);

    // The checked storeys (indices) and their cut heights.
    std::vector<std::pair<int, double>> storeys() const;
    QSet<QString> classes() const;
    QString folder() const;
    // The optional IDS filter (BonsaiViewer24); empty facets = no filter.
    bonsaiviewer::services::IdsBridge::SelectionFields filter() const;

  public slots:
    void accept() override;

  private:
    void validate();

    QTableWidget* storey_table_ = nullptr;
    QDoubleSpinBox* cut_height_ = nullptr;
    QListWidget* class_list_ = nullptr;
    QLineEdit* folder_edit_ = nullptr;
    QCheckBox* filter_check_ = nullptr;
    filters::SelectionEditor* filter_editor_ = nullptr;
};

// Runs the whole generation: the window, IfcConvert on each model of each
// checked storey, the merge, the documents added to the External Documents
// tree and the report.
class GenerationController : public QObject {
    Q_OBJECT

  public:
    GenerationController(SessionState& session,
                         ViewportWindow& viewport,
                         services::IfcDataAccess& data_access,
                         bonsaiviewer::services::IdsBridge& bridge,
                         unified_tree::UnifiedTreeView& unified,
                         external_documents::ExternalDocumentsView& documents,
                         QWidget* parent_widget,
                         QObject* parent = nullptr);

    // Generate SVG / Generate SVG Plans…: the documents go into `folder_id`.
    void generate(const QString& folder_id);

  private:
    // What the window asked for.
    struct Request {
        std::vector<UnifiedStorey> storeys;
        std::vector<std::pair<int, double>> rows; // checked storeys and their cut heights
        QSet<QString> classes;
        QString folder;
        bonsaiviewer::services::IdsBridge::SelectionFields filter;
    };
    // The IDS filter on every model, one after the other, then run().
    void filterNextModel(std::shared_ptr<Request> request,
                         std::shared_ptr<QSet<QString>> passing,
                         std::vector<std::uint32_t> models);
    void run(const Request& request, const QSet<QString>* ids_guids);
    QString ifcConvertPath();
    QString defaultFolder() const;
    void onFinished(const GenerationReport& report);

    SessionState& session_;
    ViewportWindow& viewport_;
    services::IfcDataAccess& data_access_;
    bonsaiviewer::services::IdsBridge& bridge_;
    unified_tree::UnifiedTreeView& unified_;
    external_documents::ExternalDocumentsView& documents_;
    QWidget* parent_widget_ = nullptr;
    QPointer<Generator> generator_;
    QPointer<QProgressDialog> progress_;
    QString folder_id_;
    int rejected_by_ids_ = 0;
    bool ids_filtered_ = false;
};

} // namespace bonsaiviewer::modules::svg_plans

#endif // IFCINTERFACE_MODULES_SVG_PLANS_PLANGENERATION_H
