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

#ifndef IFCINTERFACE_MODULES_DASHBOARD_EDITDIALOGS_H
#define IFCINTERFACE_MODULES_DASHBOARD_EDITDIALOGS_H

#include "../../components/Dialog.h"
#include "DashboardModel.h"

#include <functional>
#include <QMap>

class QCheckBox;
class QComboBox;
class QDialogButtonBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSpinBox;

namespace bonsaiviewer::services {
class PropertyCatalog;
}
namespace bonsaiviewer::modules::filters {
class SelectionEditor;
}

namespace bonsaiviewer::modules::dashboard {

class DashboardStore;
class FieldEditor;

// What the edition windows need.
struct EditContext {
    QWidget* parent = nullptr;
    DashboardStore& store;
    bonsaiviewer::services::IdsBridge& bridge;
    bonsaiviewer::services::PropertyCatalog& catalog;
    std::function<QString()> ifc_path; // the active model, for the IDS editor
};

// Opens the Chart Edition window on a stored chart, or on a new chart
// (empty `chart_id`) created in `folder_id` on OK. Returns the chart id,
// empty when cancelled.
QString editChart(const EditContext& context, const QString& chart_id, const QString& folder_id);
// The same for a dashboard (Dashboard Edition window).
QString editDashboard(const EditContext& context, const QString& dashboard_id, const QString& folder_id);

// BonsaiViewer25 — the Chart Edition window: name, description, type, one
// input per field of the type (a property or a category), the IDS filter,
// the sort, the axis titles and the palette. OK stays disabled until the
// name is filled (unique in its folder) and the required fields are set.
class ChartEditDialog : public components::Dialog {
    Q_OBJECT

  public:
    ChartEditDialog(const EditContext& context,
                    const ChartDefinition& definition,
                    const QString& folder_id,
                    const QString& chart_id,
                    QWidget* parent);

    ChartDefinition definition() const { return definition_; }

  public slots:
    void accept() override;

  private:
    void rebuildFields();
    void storeFields();
    void validate();
    // The drawing and the example of the chosen type.
    void updatePreview();

    const EditContext& context_;
    ChartDefinition definition_;
    QString folder_id_;
    QString chart_id_;
    QLineEdit* name_edit_ = nullptr;
    QLineEdit* description_edit_ = nullptr;
    QComboBox* type_combo_ = nullptr;
    QLabel* preview_image_ = nullptr;
    QLabel* preview_text_ = nullptr;
    QFormLayout* fields_layout_ = nullptr;
    QMap<QString, FieldEditor*> field_editors_;
    QLabel* aggregation_label_ = nullptr;
    QComboBox* aggregation_combo_ = nullptr;
    QLabel* bins_label_ = nullptr;
    QSpinBox* bins_spin_ = nullptr;
    QLabel* bar_colours_label_ = nullptr;
    QComboBox* bar_colours_combo_ = nullptr;
    QLabel* display_label_ = nullptr;
    QComboBox* display_combo_ = nullptr;
    QLabel* target_label_ = nullptr;
    QDoubleSpinBox* target_spin_ = nullptr;
    QLabel* text_label_ = nullptr;
    QPlainTextEdit* text_edit_ = nullptr;
    QComboBox* sort_combo_ = nullptr;
    QLineEdit* x_title_edit_ = nullptr;
    QLineEdit* y_title_edit_ = nullptr;
    QComboBox* palette_combo_ = nullptr;
    QCheckBox* filter_check_ = nullptr;
    filters::SelectionEditor* selection_editor_ = nullptr;
    QLabel* status_label_ = nullptr;
    QDialogButtonBox* buttons_ = nullptr;
};

// The Dashboard Edition window: name, title, subtitle.
class DashboardEditDialog : public components::Dialog {
    Q_OBJECT

  public:
    DashboardEditDialog(const DashboardStore& store,
                        const DashboardDefinition& definition,
                        const QString& folder_id,
                        const QString& dashboard_id,
                        QWidget* parent);

    DashboardDefinition definition() const { return definition_; }

  private:
    void validate();

    const DashboardStore& store_;
    DashboardDefinition definition_;
    QString folder_id_;
    QString dashboard_id_;
    QLabel* status_label_ = nullptr;
    QDialogButtonBox* buttons_ = nullptr;
};

} // namespace bonsaiviewer::modules::dashboard

#endif // IFCINTERFACE_MODULES_DASHBOARD_EDITDIALOGS_H
