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

#include "PlanGeneration.h"

#include "../../../ifcviewer/Federation.h"
#include "../../../ifcviewer/SceneLoader.h"
#include "../../../ifcviewer/ViewportWindow.h"
#include "../../ElementRegistry.h"
#include "../../services/IfcDataAccess.h"
#include "../../services/PopupService.h"
#include "../../services/UnifiedTreeBuilder.h"
#include "../../SessionState.h"
#include "../external_documents/View.h"
#include "../filters/SelectionEditor.h"
#include "../unified_tree/View.h"

#include <QCheckBox>
#include <QCoreApplication>
#include <QDialogButtonBox>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHash>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QProgressDialog>
#include <QPushButton>
#include <QSettings>
#include <QStandardPaths>
#include <QTableWidget>
#include <QVBoxLayout>

namespace bonsaiviewer::modules::svg_plans {

namespace {

constexpr auto kIfcConvertKey = "svgPlans/ifcconvert";

} // namespace

// --- Window --------------------------------------------------------------------

GenerationDialog::GenerationDialog(const std::vector<UnifiedStorey>& storeys,
                                   const QMap<QString, int>& classes,
                                   const QString& folder,
                                   services::IdsBridge& bridge,
                                   std::function<QString()> ifc_path,
                                   QWidget* parent)
    : components::Dialog(parent) {
    setWindowTitle("Generate SVG Plans");
    setModal(true);
    resize(760, 620);
    auto* body = new QWidget(this);
    auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0);

    auto* storeys_box = new QGroupBox("Storeys (Unified Spatial Tree)", body);
    auto* storeys_layout = new QVBoxLayout(storeys_box);
    auto* cut_row = new QHBoxLayout();
    cut_row->addWidget(new QLabel("Cut height above each storey (m), for all:", storeys_box));
    cut_height_ = new QDoubleSpinBox(storeys_box);
    cut_height_->setRange(-10, 50);
    cut_height_->setDecimals(2);
    cut_height_->setSingleStep(0.1);
    cut_height_->setValue(1.2);
    cut_row->addWidget(cut_height_);
    cut_row->addStretch(1);
    storeys_layout->addLayout(cut_row);
    storey_table_ = new QTableWidget(static_cast<int>(storeys.size()), 3, storeys_box);
    storey_table_->setHorizontalHeaderLabels({"Storey", "Elevation (m)", "Cut height (m)"});
    storey_table_->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    storey_table_->verticalHeader()->setVisible(false);
    for (int row = 0; row < static_cast<int>(storeys.size()); ++row) {
        const UnifiedStorey& storey = storeys[static_cast<size_t>(row)];
        auto* name = new QTableWidgetItem(QString("%1 (%2 element(s))").arg(storey.name).arg(storey.objects.size()));
        const bool usable = storey.has_elevation && !storey.objects.empty();
        name->setFlags(usable ? Qt::ItemIsUserCheckable | Qt::ItemIsEnabled : Qt::NoItemFlags);
        name->setCheckState(usable ? Qt::Checked : Qt::Unchecked);
        if (!usable) {
            name->setToolTip(storey.has_elevation ? "No element: skipped" : "No elevation: skipped");
        }
        storey_table_->setItem(row, 0, name);
        auto* elevation = new QTableWidgetItem(storey.has_elevation ? QString::number(storey.elevation, 'f', 3) : "—");
        elevation->setFlags(Qt::ItemIsEnabled);
        storey_table_->setItem(row, 1, elevation);
        auto* cut = new QDoubleSpinBox(storey_table_);
        cut->setRange(-10, 50);
        cut->setDecimals(2);
        cut->setSingleStep(0.1);
        cut->setValue(1.2);
        storey_table_->setCellWidget(row, 2, cut);
    }
    storeys_layout->addWidget(storey_table_);
    layout->addWidget(storeys_box, 2);
    // The global cut height applies to every storey; each can then differ.
    connect(cut_height_, &QDoubleSpinBox::valueChanged, this, [this](double value) {
        for (int row = 0; row < storey_table_->rowCount(); ++row) {
            static_cast<QDoubleSpinBox*>(storey_table_->cellWidget(row, 2))->setValue(value);
        }
    });

    auto* classes_box = new QGroupBox("Classes", body);
    auto* classes_layout = new QVBoxLayout(classes_box);
    class_list_ = new QListWidget(classes_box);
    for (auto it = classes.cbegin(); it != classes.cend(); ++it) {
        auto* item = new QListWidgetItem(QString("%1 (%2)").arg(it.key()).arg(it.value()), class_list_);
        item->setData(Qt::UserRole, it.key());
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(it.key() == QLatin1String("IfcSpace") ? Qt::Checked : Qt::Unchecked);
    }
    classes_layout->addWidget(class_list_);
    layout->addWidget(classes_box, 1);

    // An optional IDS specification refines the elements (the editor of the
    // chart filters, BonsaiViewer25, and of the filter layers).
    auto* filter_box = new QGroupBox("Filter (IDS)", body);
    auto* filter_layout = new QVBoxLayout(filter_box);
    filter_check_ = new QCheckBox("Keep only the elements passing an IDS specification", filter_box);
    filter_layout->addWidget(filter_check_);
    filter_editor_ = new filters::SelectionEditor(bridge, std::move(ifc_path), filter_box);
    filter_editor_->setFields(filters::SelectionEditor::defaultFields());
    filter_editor_->setEnabled(false);
    filter_editor_->setVisible(false);
    filter_layout->addWidget(filter_editor_, 1);
    connect(filter_check_, &QCheckBox::toggled, this, [this](bool checked) {
        filter_editor_->setEnabled(checked);
        filter_editor_->setVisible(checked);
    });
    layout->addWidget(filter_box, 1);

    auto* output = new QFormLayout();
    auto* folder_row = new QHBoxLayout();
    folder_edit_ = new QLineEdit(folder, body);
    auto* browse = new QPushButton("Browse…", body);
    folder_row->addWidget(folder_edit_, 1);
    folder_row->addWidget(browse);
    output->addRow("Output folder", folder_row);
    layout->addLayout(output);
    connect(browse, &QPushButton::clicked, this, [this] {
        const QString chosen = QFileDialog::getExistingDirectory(this, "Output folder", folder_edit_->text());
        if (!chosen.isEmpty()) {
            folder_edit_->setText(chosen);
        }
    });
    addBodyWidget(body);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &GenerationDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    addFooterWidget(buttons);
    const auto revalidate = [this, buttons] {
        buttons->button(QDialogButtonBox::Ok)->setEnabled(!this->storeys().empty() && !this->classes().isEmpty() && !this->folder().isEmpty());
    };
    connect(storey_table_, &QTableWidget::itemChanged, this, revalidate);
    connect(class_list_, &QListWidget::itemChanged, this, revalidate);
    connect(folder_edit_, &QLineEdit::textChanged, this, revalidate);
    revalidate();
}

std::vector<std::pair<int, double>> GenerationDialog::storeys() const {
    std::vector<std::pair<int, double>> checked;
    for (int row = 0; row < storey_table_->rowCount(); ++row) {
        if (storey_table_->item(row, 0)->checkState() == Qt::Checked) {
            checked.emplace_back(row, static_cast<QDoubleSpinBox*>(storey_table_->cellWidget(row, 2))->value());
        }
    }
    return checked;
}

QSet<QString> GenerationDialog::classes() const {
    QSet<QString> checked;
    for (int row = 0; row < class_list_->count(); ++row) {
        if (class_list_->item(row)->checkState() == Qt::Checked) {
            checked.insert(class_list_->item(row)->data(Qt::UserRole).toString());
        }
    }
    return checked;
}

QString GenerationDialog::folder() const {
    return folder_edit_->text().trimmed();
}

services::IdsBridge::SelectionFields GenerationDialog::filter() const {
    return filter_check_->isChecked() ? filter_editor_->fields() : services::IdsBridge::SelectionFields{};
}

void GenerationDialog::accept() {
    if (storeys().empty() || classes().isEmpty() || folder().isEmpty()) {
        return;
    }
    if (filter_check_->isChecked()) {
        if (const QString error = filters::SelectionEditor::validationError(filter_editor_->fields()); !error.isEmpty()) {
            services::popup::information(this, QString("Filter (IDS): %1.").arg(error));
            return;
        }
    }
    QDialog::accept();
}

// --- Controller ----------------------------------------------------------------

GenerationController::GenerationController(SessionState& session,
                                           ViewportWindow& viewport,
                                           services::IfcDataAccess& data_access,
                                           services::IdsBridge& bridge,
                                           unified_tree::UnifiedTreeView& unified,
                                           external_documents::ExternalDocumentsView& documents,
                                           QWidget* parent_widget,
                                           QObject* parent)
    : QObject(parent), session_(session), viewport_(viewport), data_access_(data_access), bridge_(bridge), unified_(unified), documents_(documents), parent_widget_(parent_widget) {}

// IfcConvert: the setting, else next to the viewer in the build tree
// (BUILD/bonsaiviewer/../ifcconvert), else in the PATH; asked once otherwise.
QString GenerationController::ifcConvertPath() {
    QSettings settings;
    QString path = settings.value(kIfcConvertKey).toString();
    if (!path.isEmpty() && QFileInfo(path).isExecutable()) {
        return path;
    }
    const QString app = QCoreApplication::applicationDirPath();
    for (const QString& candidate : {app + "/IfcConvert", app + "/../ifcconvert/IfcConvert"}) {
        if (QFileInfo(candidate).isExecutable()) {
            return QFileInfo(candidate).canonicalFilePath();
        }
    }
    path = QStandardPaths::findExecutable("IfcConvert");
    if (!path.isEmpty()) {
        return path;
    }
    path = QFileDialog::getOpenFileName(parent_widget_, "Locate IfcConvert");
    if (!path.isEmpty() && QFileInfo(path).isExecutable()) {
        settings.setValue(kIfcConvertKey, path);
        return path;
    }
    return {};
}

// The SVG/ folder beside the project; without a project, beside the first model.
QString GenerationController::defaultFolder() const {
    const QString project = session_.federation() != nullptr ? session_.federation()->filePath() : QString();
    if (!project.isEmpty()) {
        return QFileInfo(project).absoluteDir().filePath("SVG");
    }
    auto* loader = session_.loader();
    for (std::uint32_t model : session_.sessionModelIds()) {
        const QString path = loader != nullptr ? loader->filePath(model) : QString();
        if (!path.isEmpty()) {
            return QFileInfo(path).absoluteDir().filePath("SVG");
        }
    }
    return QDir::home().filePath("SVG");
}

void GenerationController::generate(const QString& folder_id) {
    if (generator_ != nullptr) {
        services::popup::information(parent_widget_, "A generation is already running.");
        return;
    }
    if (session_.sessionModelIds().isEmpty()) {
        session_.setStatusMessage("SVG Plans", "No model loaded");
        return;
    }
    // The storeys are the levels of the Unified Spatial Tree (BonsaiViewer13).
    if (!unified_.result().ok) {
        unified_.run();
    }
    const auto& result = unified_.result();
    if (!result.ok) {
        services::popup::information(parent_widget_, "The Unified Spatial Tree could not be computed: " + unified_.status());
        return;
    }
    std::vector<UnifiedStorey> storeys;
    QMap<QString, int> classes;
    for (int index = 0; index < static_cast<int>(result.nodes.size()); ++index) {
        const auto& node = result.nodes[static_cast<size_t>(index)];
        if (node.kind != services::unified::Node::Kind::Level) {
            continue;
        }
        UnifiedStorey storey;
        storey.name = QString::fromStdString(node.label);
        storey.has_elevation = node.elevation.has_value();
        storey.elevation = node.elevation.value_or(0);
        storey.objects = services::unified::objectIdsBelow(result, index);
        for (std::uint32_t object : storey.objects) {
            if (const auto type = data_access_.ifcClass(object)) {
                ++classes[*type];
            }
        }
        storeys.push_back(storey);
    }
    if (storeys.empty()) {
        services::popup::information(parent_widget_, "The Unified Spatial Tree has no level.");
        return;
    }
    classes["IfcSpace"] += 0; // offered even when no storey holds one
    SessionState* session = &session_;
    const auto active_path = [session]() -> QString {
        const QString model_id = session->activeModelId();
        const std::uint32_t id = model_id.isEmpty() ? 0 : session->sessionModelIdForModelId(model_id);
        auto* loader = session->loader();
        return loader != nullptr && id != 0 ? loader->filePath(id) : QString();
    };
    GenerationDialog dialog(storeys, classes, defaultFolder(), bridge_, active_path, parent_widget_);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    auto request = std::make_shared<Request>();
    request->storeys = storeys;
    request->rows = dialog.storeys();
    request->classes = dialog.classes();
    request->folder = dialog.folder();
    request->filter = dialog.filter();
    folder_id_ = folder_id;
    if (request->filter.facets.empty()) {
        run(*request, nullptr);
        return;
    }
    // The IDS filter is evaluated on every loaded model first.
    std::vector<std::uint32_t> models;
    for (std::uint32_t model : session_.sessionModelIds()) {
        models.push_back(model);
    }
    session_.setStatusMessage("SVG Plans", "Evaluating the IDS filter…");
    filterNextModel(request, std::make_shared<QSet<QString>>(), models);
}

void GenerationController::filterNextModel(std::shared_ptr<Request> request,
                                           std::shared_ptr<QSet<QString>> passing,
                                           std::vector<std::uint32_t> models) {
    if (models.empty()) {
        run(*request, passing.get());
        return;
    }
    const std::uint32_t model = models.back();
    models.pop_back();
    auto* loader = session_.loader();
    const QString path = loader != nullptr ? loader->filePath(model) : QString();
    if (path.isEmpty()) {
        filterNextModel(request, passing, models);
        return;
    }
    QPointer<GenerationController> self(this);
    bridge_.preview(path, request->filter, [self, request, passing, models, model](bool ok, std::vector<int> express_ids, const QString&) {
        if (self == nullptr) {
            return;
        }
        if (ok) {
            QHash<int, QString> guid_of;
            for (const auto& info : self->session_.elementRegistry()->basicElementInfoForModel(model)) {
                guid_of.insert(info.ifc_id, info.guid);
            }
            for (int id : express_ids) {
                const QString guid = guid_of.value(id);
                if (!guid.isEmpty()) {
                    passing->insert(guid);
                }
            }
        }
        self->filterNextModel(request, passing, models);
    });
}

void GenerationController::run(const Request& request, const QSet<QString>* ids_guids) {
    const QString ifcconvert = ifcConvertPath();
    if (ifcconvert.isEmpty()) {
        services::popup::information(parent_widget_, "IfcConvert was not found: no plan generated.");
        return;
    }
    rejected_by_ids_ = 0;
    ids_filtered_ = ids_guids != nullptr;

    // One plan per checked storey; per storey, the elements of each model.
    const QSet<QString>& chosen_classes = request.classes;
    const QString& folder = request.folder;
    auto* loader = session_.loader();
    std::vector<StoreyPlan> plans;
    QStringList existing;
    for (const auto& [row, cut_height] : request.rows) {
        const UnifiedStorey& storey = request.storeys[static_cast<size_t>(row)];
        StoreyPlan plan;
        plan.name = storey.name;
        plan.elevation = storey.elevation;
        plan.cut_height = cut_height;
        plan.output_path = QDir(folder).filePath(planFileName(storey.name, QString("storey_%1").arg(row + 1)));
        // The elements of the storey per model: checked class, passing the IDS.
        QMap<std::uint32_t, std::vector<ElementRow>> rows;
        for (std::uint32_t object : storey.objects) {
            if (const auto info = data_access_.basicInfo(object)) {
                rows[info->session_model_id].push_back({info->guid, info->type});
            }
        }
        QMap<std::uint32_t, QStringList> guids;
        for (auto it = rows.cbegin(); it != rows.cend(); ++it) {
            const QStringList selected = selectGuids(it.value(), chosen_classes, ids_guids, rejected_by_ids_);
            if (!selected.isEmpty()) {
                guids.insert(it.key(), selected);
            }
        }
        for (auto it = guids.cbegin(); it != guids.cend(); ++it) {
            ModelElements model;
            model.ifc_path = loader != nullptr ? loader->filePath(it.key()) : QString();
            model.model_name = QFileInfo(model.ifc_path).completeBaseName();
            Eigen::Matrix4d to_world = Eigen::Matrix4d::Identity();
            viewport_.modelToWorld(it.key(), to_world);
            double m[4][4];
            for (int r = 0; r < 4; ++r) {
                for (int c = 0; c < 4; ++c) {
                    m[r][c] = to_world(r, c);
                }
            }
            model.placement = placementFromMatrix(m);
            model.guids = it.value();
            if (!model.ifc_path.isEmpty()) {
                plan.models.push_back(model);
            }
        }
        if (QFileInfo::exists(plan.output_path)) {
            existing << QFileInfo(plan.output_path).fileName();
        }
        plans.push_back(plan);
    }
    // A hand-edited file is never overwritten silently.
    if (!existing.isEmpty()) {
        QMessageBox box(QMessageBox::Question, "Generate SVG Plans", QString("%1 file(s) already exist:\n%2").arg(existing.size()).arg(existing.join('\n')), QMessageBox::Cancel, parent_widget_);
        QPushButton* overwrite = box.addButton("Overwrite", QMessageBox::DestructiveRole);
        QPushButton* keep = box.addButton("Keep both", QMessageBox::AcceptRole);
        box.exec();
        if (box.clickedButton() == keep) {
            for (StoreyPlan& plan : plans) {
                plan.output_path = freePath(plan.output_path);
            }
        } else if (box.clickedButton() != overwrite) {
            return;
        }
    }

    generator_ = new Generator(ifcconvert, std::move(plans), chosen_classes.contains("IfcSpace"), this);
    progress_ = new QProgressDialog("Generating the SVG plans…", "Cancel", 0, std::max(1, generator_->jobCount()), parent_widget_);
    progress_->setWindowTitle("Generate SVG Plans");
    progress_->setMinimumDuration(0);
    progress_->setAttribute(Qt::WA_DeleteOnClose);
    connect(progress_, &QProgressDialog::canceled, generator_, &Generator::cancel);
    connect(generator_, &Generator::progress, this, [this](int done, int total, const QString& label) {
        if (progress_ != nullptr) {
            progress_->setMaximum(std::max(1, total));
            progress_->setValue(done);
            if (!label.isEmpty()) {
                progress_->setLabelText(label);
                session_.setStatusMessage("SVG Plans", label);
            }
        }
    });
    connect(generator_, &Generator::finished, this, &GenerationController::onFinished);
    session_.setStatusMessage("SVG Plans", "Generating…");
    generator_->start();
}

void GenerationController::onFinished(const GenerationReport& report) {
    if (progress_ != nullptr) {
        progress_->close();
    }
    if (generator_ != nullptr) {
        generator_->deleteLater();
    }
    // The plans become 2D Plan documents, their Height (Z) at the cut plane.
    std::vector<std::pair<QString, double>> plans;
    QStringList lines;
    for (const auto& written : report.written) {
        plans.emplace_back(written.path, written.height_z);
        lines << QString("%1 — %2 (cut at Z = %3 m)").arg(written.storey, written.path).arg(written.height_z, 0, 'f', 3);
    }
    documents_.addGeneratedPlans(plans, folder_id_);
    const QString folder = report.written.empty() ? QString() : QFileInfo(report.written.front().path).absolutePath();
    const QString summary = report.cancelled         ? QString("Generation cancelled: %1 SVG plan(s) written").arg(plans.size())
                            : report.written.empty() ? QString("No drawable object in the selected storeys")
                                                     : QString("%1 SVG plan(s) generated in %2").arg(plans.size()).arg(folder);
    session_.setStatusMessage("SVG Plans", summary);
    // The SVG Generation Report: the files written and what was skipped.
    QMessageBox box(QMessageBox::Information, "SVG Generation Report", summary, QMessageBox::Ok, parent_widget_);
    QString details;
    if (!lines.isEmpty()) {
        details += "Written:\n" + lines.join('\n') + "\n\n";
    }
    if (ids_filtered_) {
        details += QString("Filter (IDS): %1 element(s) of the checked classes left out.\n\n").arg(rejected_by_ids_);
    }
    if (!report.skipped.isEmpty()) {
        details += "Skipped:\n" + report.skipped.join('\n');
    }
    box.setDetailedText(details);
    box.exec();
}

} // namespace bonsaiviewer::modules::svg_plans
