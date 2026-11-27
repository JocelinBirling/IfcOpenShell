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

#include "EditDialogs.h"

#include "../../services/PropertyCatalog.h"
#include "../filters/SelectionEditor.h"
#include "../property_selection/PropertyField.h"
#include "ChartData.h"
#include "ChartPainter.h"
#include "DashboardStore.h"

#include <algorithm>
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScreen>
#include <QScrollArea>
#include <QSpinBox>
#include <QVBoxLayout>

namespace bonsaiviewer::modules::dashboard {

// One field of the chart type: the source (a property or a category) and,
// for a property, the standard property field (BonsaiViewer26).
class FieldEditor : public QWidget {
  public:
    FieldEditor(const FieldSpec& spec, services::PropertyCatalog& catalog, std::function<void()> changed, QWidget* parent)
        : QWidget(parent), spec_(spec), catalog_(catalog), changed_(std::move(changed)) {
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(2);
        auto* row = new QHBoxLayout();
        source_combo_ = new QComboBox(this);
        using Source = ChartField::Source;
        if (!spec.required) {
            source_combo_->addItem(spec.numeric ? "— (element count)" : "—", int(Source::None));
        }
        source_combo_->addItem("Property", int(Source::Property));
        // A metric is a number: only properties evaluate to one.
        if (!spec.numeric) {
            for (Source source : {Source::IfcClass, Source::IfcSite, Source::IfcBuilding, Source::IfcBuildingStorey}) {
                source_combo_->addItem(fieldSourceLabel(source), int(source));
            }
        }
        row->addWidget(source_combo_);
        property_field_ = new property_selection::PropertyField(catalog, this);
        row->addWidget(property_field_, 1);
        layout->addLayout(row);
        warning_label_ = new QLabel(this);
        warning_label_->setStyleSheet("color: #e0a030;");
        warning_label_->setWordWrap(true);
        layout->addWidget(warning_label_);
        connect(source_combo_, &QComboBox::currentIndexChanged, this, [this] {
            refresh();
            if (changed_) {
                changed_();
            }
        });
        connect(property_field_, &property_selection::PropertyField::changed, this, [this] {
            refresh();
            if (changed_) {
                changed_();
            }
        });
        connect(&catalog_, &services::PropertyCatalog::updated, this, [this] { refresh(); });
        refresh();
    }

    void setField(const ChartField& field) {
        const int index = source_combo_->findData(int(field.source));
        source_combo_->setCurrentIndex(std::max(0, index));
        property_field_->setValue(field.pset, field.property);
        refresh();
    }

    ChartField field() const {
        ChartField field;
        field.source = static_cast<ChartField::Source>(source_combo_->currentData().toInt());
        if (field.source == ChartField::Source::Property) {
            field.pset = property_field_->propertySet().trimmed();
            field.property = property_field_->propertyName().trimmed();
        }
        return field;
    }

  private:
    void refresh() {
        const bool property = static_cast<ChartField::Source>(source_combo_->currentData().toInt()) ==
                              ChartField::Source::Property;
        property_field_->setVisible(property);
        warning_label_->setText(property && spec_.numeric ? numericWarning() : QString());
        warning_label_->setVisible(!warning_label_->text().isEmpty());
    }

    // A numeric field accepts only properties that evaluate to a number: the
    // sample values of the loaded models tell.
    QString numericWarning() const {
        const QString pset = property_field_->propertySet().trimmed();
        const QString name = property_field_->propertyName().trimmed();
        if (name.isEmpty() || !catalog_.isReady()) {
            return {};
        }
        QStringList samples;
        for (auto set = catalog_.samples().cbegin(); set != catalog_.samples().cend(); ++set) {
            if (!pset.isEmpty() && set.key() != pset) {
                continue;
            }
            samples << set.value().value(name);
        }
        if (samples.isEmpty()) {
            return {};
        }
        for (const QString& sample : samples) {
            if (toNumber(sample)) {
                return {};
            }
        }
        return QString("⚠ %1 is not a number on the loaded models (e.g. “%2”): the elements are left out of the metric.")
            .arg(name, samples.front());
    }

    FieldSpec spec_;
    services::PropertyCatalog& catalog_;
    std::function<void()> changed_;
    QComboBox* source_combo_ = nullptr;
    property_selection::PropertyField* property_field_ = nullptr;
    QLabel* warning_label_ = nullptr;
};

namespace {

void fitToScreen(QWidget* dialog, QWidget* parent, int width, int height) {
    if (const QScreen* screen = parent != nullptr ? parent->screen() : QGuiApplication::primaryScreen()) {
        const QRect available = screen->availableGeometry();
        dialog->resize(std::min(width, available.width() * 9 / 10), std::min(height, available.height() * 9 / 10));
    }
}

} // namespace

ChartEditDialog::ChartEditDialog(const EditContext& context,
                                 const ChartDefinition& definition,
                                 const QString& folder_id,
                                 const QString& chart_id,
                                 QWidget* parent)
    : components::Dialog(parent), context_(context), definition_(definition), folder_id_(folder_id), chart_id_(chart_id) {
    setWindowTitle(chart_id.isEmpty() ? "New Chart" : "Edit Chart");
    setModal(true);
    setMinimumSize(760, 520);
    fitToScreen(this, parent, 1120, 760);
    context_.catalog.ensureBuilt();

    auto* body = new QWidget(this);
    auto* columns = new QHBoxLayout(body);
    columns->setContentsMargins(0, 0, 0, 0);

    // Left: the chart; in a scroll area, the fields vary with the type.
    auto* scroll = new QScrollArea(body);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* left = new QWidget(scroll);
    auto* left_layout = new QVBoxLayout(left);
    left_layout->setContentsMargins(0, 0, 6, 0);
    auto* identity = new QFormLayout();
    name_edit_ = new QLineEdit(definition_.name, left);
    description_edit_ = new QLineEdit(definition_.description, left);
    type_combo_ = new QComboBox(left);
    type_combo_->setIconSize(QSize(48, 32));
    const ChartTheme theme = ChartTheme::screen(palette());
    for (ChartType type : allChartTypes()) {
        // A small drawing of the type on example data helps to choose it.
        type_combo_->addItem(QIcon(QPixmap::fromImage(chartPreview(type, QSize(96, 64), theme))), chartTypeLabel(type), int(type));
    }
    type_combo_->setCurrentIndex(std::max(0, type_combo_->findData(int(definition_.type))));
    identity->addRow("Name", name_edit_);
    identity->addRow("Description", description_edit_);
    identity->addRow("Chart type", type_combo_);
    // The chosen type, larger, with an example of what it shows.
    auto* preview_row = new QHBoxLayout();
    preview_image_ = new QLabel(left);
    preview_image_->setFixedSize(240, 150);
    preview_text_ = new QLabel(left);
    preview_text_->setWordWrap(true);
    preview_text_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    preview_row->addWidget(preview_image_);
    preview_row->addWidget(preview_text_, 1);
    identity->addRow("", preview_row);
    left_layout->addLayout(identity);

    auto* fields_box = new QGroupBox("Fields", left);
    fields_layout_ = new QFormLayout(fields_box);
    left_layout->addWidget(fields_box);

    auto* options_box = new QGroupBox("Options", left);
    auto* options = new QFormLayout(options_box);
    aggregation_combo_ = new QComboBox(options_box);
    for (Aggregation aggregation :
         {Aggregation::Count, Aggregation::Sum, Aggregation::Average, Aggregation::Min, Aggregation::Max}) {
        aggregation_combo_->addItem(aggregationLabel(aggregation), int(aggregation));
    }
    aggregation_combo_->setCurrentIndex(std::max(0, aggregation_combo_->findData(int(definition_.aggregation))));
    aggregation_label_ = new QLabel("Aggregation", options_box);
    options->addRow(aggregation_label_, aggregation_combo_);
    bins_spin_ = new QSpinBox(options_box);
    bins_spin_->setRange(1, 200);
    bins_spin_->setValue(definition_.bins);
    bins_label_ = new QLabel("Bins", options_box);
    options->addRow(bins_label_, bins_spin_);
    bar_colours_combo_ = new QComboBox(options_box);
    bar_colours_combo_->addItem("One colour", false);
    bar_colours_combo_->addItem("One colour per bar", true);
    bar_colours_combo_->setCurrentIndex(definition_.colour_per_bar ? 1 : 0);
    bar_colours_label_ = new QLabel("Bar colours", options_box);
    options->addRow(bar_colours_label_, bar_colours_combo_);
    // The values, their share of the total, or both (labels, tooltips, PDF).
    display_combo_ = new QComboBox(options_box);
    for (ValueDisplay display : {ValueDisplay::Value, ValueDisplay::Percentage, ValueDisplay::ValueAndPercentage}) {
        display_combo_->addItem(valueDisplayLabel(display), int(display));
    }
    display_combo_->setCurrentIndex(std::max(0, display_combo_->findData(int(definition_.display))));
    display_label_ = new QLabel("Display", options_box);
    options->addRow(display_label_, display_combo_);
    target_spin_ = new QDoubleSpinBox(options_box);
    target_spin_->setRange(-1e12, 1e12);
    target_spin_->setDecimals(3);
    target_spin_->setValue(definition_.target);
    target_label_ = new QLabel("Target", options_box);
    options->addRow(target_label_, target_spin_);
    text_edit_ = new QPlainTextEdit(definition_.text, options_box);
    text_edit_->setMinimumHeight(100);
    text_label_ = new QLabel("Text", options_box);
    options->addRow(text_label_, text_edit_);
    sort_combo_ = new QComboBox(options_box);
    sort_combo_->addItem("Descending", int(SortOrder::Descending));
    sort_combo_->addItem("Ascending", int(SortOrder::Ascending));
    sort_combo_->setCurrentIndex(definition_.sort == SortOrder::Ascending ? 1 : 0);
    options->addRow("Sort", sort_combo_);
    x_title_edit_ = new QLineEdit(definition_.x_title, options_box);
    x_title_edit_->setPlaceholderText("Automatic");
    y_title_edit_ = new QLineEdit(definition_.y_title, options_box);
    y_title_edit_->setPlaceholderText("Automatic");
    options->addRow("X axis title", x_title_edit_);
    options->addRow("Y axis title", y_title_edit_);
    palette_combo_ = new QComboBox(options_box);
    for (const QString& id : paletteIds()) {
        palette_combo_->addItem(paletteLabel(id), id);
    }
    palette_combo_->setCurrentIndex(std::max(0, palette_combo_->findData(definition_.palette)));
    options->addRow("Colour palette", palette_combo_);
    left_layout->addWidget(options_box);
    left_layout->addStretch(1);
    scroll->setWidget(left);
    columns->addWidget(scroll, 1);

    // Right: the IDS filter, edited like the selection of a filter layer.
    auto* filter_box = new QGroupBox("Filter (IDS specification)", body);
    auto* filter_layout = new QVBoxLayout(filter_box);
    filter_check_ = new QCheckBox("Filter the elements (unchecked: all the elements of the loaded models)", filter_box);
    filter_check_->setChecked(!definition_.selection.facets.empty());
    filter_layout->addWidget(filter_check_);
    selection_editor_ = new filters::SelectionEditor(context_.bridge, context_.ifc_path, filter_box);
    selection_editor_->setFields(definition_.selection.facets.empty() ? filters::SelectionEditor::defaultFields()
                                                                      : definition_.selection);
    selection_editor_->setEnabled(filter_check_->isChecked());
    filter_layout->addWidget(selection_editor_, 1);
    columns->addWidget(filter_box, 1);
    addBodyWidget(body);

    status_label_ = new QLabel(this);
    status_label_->setStyleSheet("color: #e0a030;");
    addFooterWidget(status_label_);
    buttons_ = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons_, &QDialogButtonBox::accepted, this, &ChartEditDialog::accept);
    connect(buttons_, &QDialogButtonBox::rejected, this, &QDialog::reject);
    addFooterWidget(buttons_);

    connect(name_edit_, &QLineEdit::textChanged, this, &ChartEditDialog::validate);
    connect(type_combo_, &QComboBox::currentIndexChanged, this, [this] {
        // The fields that still apply are kept (shared role keys).
        storeFields();
        definition_.type = static_cast<ChartType>(type_combo_->currentData().toInt());
        updatePreview();
        rebuildFields();
        validate();
    });
    connect(filter_check_, &QCheckBox::toggled, selection_editor_, &QWidget::setEnabled);
    rebuildFields();
    updatePreview();
    validate();
}

void ChartEditDialog::updatePreview() {
    preview_image_->setPixmap(QPixmap::fromImage(chartPreview(definition_.type, preview_image_->size(), ChartTheme::screen(palette()))));
    preview_text_->setText(QString("<b>%1</b><br>%2").arg(chartTypeLabel(definition_.type).toHtmlEscaped(), chartExample(definition_.type).toHtmlEscaped()));
}

void ChartEditDialog::storeFields() {
    for (auto it = field_editors_.cbegin(); it != field_editors_.cend(); ++it) {
        definition_.fields.insert(it.key(), it.value()->field());
    }
}

void ChartEditDialog::rebuildFields() {
    while (fields_layout_->rowCount() > 0) {
        fields_layout_->removeRow(0);
    }
    field_editors_.clear();
    const auto specs = fieldSpecs(definition_.type);
    if (specs.empty()) {
        fields_layout_->addRow(new QLabel("This chart type has no field."));
    }
    for (const FieldSpec& spec : specs) {
        auto* editor = new FieldEditor(spec, context_.catalog, [this] { validate(); }, this);
        editor->setField(definition_.field(spec.role));
        fields_layout_->addRow(spec.label + (spec.required ? " *" : ""), editor);
        field_editors_.insert(spec.role, editor);
    }
    const bool aggregation = usesAggregation(definition_.type);
    aggregation_label_->setVisible(aggregation);
    aggregation_combo_->setVisible(aggregation);
    bins_label_->setVisible(definition_.type == ChartType::Histogram);
    bins_spin_->setVisible(definition_.type == ChartType::Histogram);
    bar_colours_label_->setVisible(definition_.type == ChartType::Histogram);
    bar_colours_combo_->setVisible(definition_.type == ChartType::Histogram);
    display_label_->setVisible(usesValueDisplay(definition_.type));
    display_combo_->setVisible(usesValueDisplay(definition_.type));
    target_label_->setVisible(definition_.type == ChartType::Gauge);
    target_spin_->setVisible(definition_.type == ChartType::Gauge);
    text_label_->setVisible(definition_.type == ChartType::Text);
    text_edit_->setVisible(definition_.type == ChartType::Text);
}

void ChartEditDialog::validate() {
    ChartDefinition candidate = definition_;
    for (auto it = field_editors_.cbegin(); it != field_editors_.cend(); ++it) {
        candidate.fields.insert(it.key(), it.value()->field());
    }
    QString error;
    const QString name = name_edit_->text().trimmed();
    if (name.isEmpty()) {
        error = "The chart needs a name.";
    } else if (context_.store.tree().nameTaken(folder_id_, name, chart_id_)) {
        error = "A chart or a dashboard of this folder already has this name.";
    } else if (const QString missing = missingField(candidate); !missing.isEmpty()) {
        error = QString("Set the field “%1”.").arg(missing);
    }
    status_label_->setText(error);
    buttons_->button(QDialogButtonBox::Ok)->setEnabled(error.isEmpty());
}

void ChartEditDialog::accept() {
    storeFields();
    // Only the fields of the type are kept.
    QMap<QString, ChartField> fields;
    for (const FieldSpec& spec : fieldSpecs(definition_.type)) {
        if (definition_.field(spec.role).isSet()) {
            fields.insert(spec.role, definition_.field(spec.role));
        }
    }
    definition_.fields = fields;
    definition_.name = name_edit_->text().trimmed();
    definition_.description = description_edit_->text().trimmed();
    definition_.aggregation = static_cast<Aggregation>(aggregation_combo_->currentData().toInt());
    definition_.bins = bins_spin_->value();
    definition_.colour_per_bar = bar_colours_combo_->currentData().toBool();
    definition_.display = static_cast<ValueDisplay>(display_combo_->currentData().toInt());
    definition_.target = target_spin_->value();
    definition_.text = text_edit_->toPlainText();
    definition_.sort = static_cast<SortOrder>(sort_combo_->currentData().toInt());
    definition_.x_title = x_title_edit_->text().trimmed();
    definition_.y_title = y_title_edit_->text().trimmed();
    definition_.palette = palette_combo_->currentData().toString();
    definition_.selection = filter_check_->isChecked() ? selection_editor_->fields()
                                                       : services::IdsBridge::SelectionFields{};
    if (filter_check_->isChecked()) {
        if (const QString error = filters::SelectionEditor::validationError(definition_.selection); !error.isEmpty()) {
            status_label_->setText(QString("Filter: %1.").arg(error));
            return;
        }
    }
    QDialog::accept();
}

DashboardEditDialog::DashboardEditDialog(const DashboardStore& store,
                                         const DashboardDefinition& definition,
                                         const QString& folder_id,
                                         const QString& dashboard_id,
                                         QWidget* parent)
    : components::Dialog(parent), store_(store), definition_(definition), folder_id_(folder_id), dashboard_id_(dashboard_id) {
    setWindowTitle(dashboard_id.isEmpty() ? "New Dashboard" : "Edit Dashboard");
    setModal(true);
    setMinimumWidth(460);
    auto* body = new QWidget(this);
    auto* form = new QFormLayout(body);
    auto* name_edit = new QLineEdit(definition_.name, body);
    auto* title_edit = new QLineEdit(definition_.title, body);
    auto* subtitle_edit = new QLineEdit(definition_.subtitle, body);
    title_edit->setPlaceholderText("Shown at the top of the dashboard");
    subtitle_edit->setPlaceholderText("One line under the title");
    form->addRow("Name", name_edit);
    form->addRow("Title", title_edit);
    form->addRow("Subtitle", subtitle_edit);
    addBodyWidget(body);
    status_label_ = new QLabel(this);
    status_label_->setStyleSheet("color: #e0a030;");
    addFooterWidget(status_label_);
    buttons_ = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons_, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons_, &QDialogButtonBox::rejected, this, &QDialog::reject);
    addFooterWidget(buttons_);
    connect(name_edit, &QLineEdit::textChanged, this, [this](const QString& text) {
        definition_.name = text.trimmed();
        validate();
    });
    connect(title_edit, &QLineEdit::textChanged, this, [this](const QString& text) { definition_.title = text.trimmed(); });
    connect(subtitle_edit, &QLineEdit::textChanged, this, [this](const QString& text) { definition_.subtitle = text.trimmed(); });
    validate();
}

void DashboardEditDialog::validate() {
    QString error;
    if (definition_.name.trimmed().isEmpty()) {
        error = "The dashboard needs a name.";
    } else if (store_.tree().nameTaken(folder_id_, definition_.name, dashboard_id_)) {
        error = "A chart or a dashboard of this folder already has this name.";
    }
    status_label_->setText(error);
    buttons_->button(QDialogButtonBox::Ok)->setEnabled(error.isEmpty());
}

QString editChart(const EditContext& context, const QString& chart_id, const QString& folder_id) {
    const ChartDocument* stored = chart_id.isEmpty() ? nullptr : context.store.tree().chart(chart_id);
    if (!chart_id.isEmpty() && stored == nullptr) {
        return {};
    }
    ChartDefinition definition;
    QString folder = folder_id;
    if (stored != nullptr) {
        definition = stored->definition;
        folder = stored->folder_id;
    } else {
        definition.name = context.store.tree().uniqueName(folder, "Chart");
        ChartField dimension;
        dimension.source = ChartField::Source::IfcClass;
        definition.fields.insert("dimension", dimension);
    }
    ChartEditDialog dialog(context, definition, folder, chart_id, context.parent);
    if (dialog.exec() != QDialog::Accepted) {
        return {};
    }
    if (stored != nullptr) {
        context.store.updateChart(chart_id, dialog.definition());
        return chart_id;
    }
    ChartDocument document;
    document.definition = dialog.definition();
    return context.store.addChart(document, folder);
}

QString editDashboard(const EditContext& context, const QString& dashboard_id, const QString& folder_id) {
    const DashboardDocument* stored = dashboard_id.isEmpty() ? nullptr : context.store.tree().dashboard(dashboard_id);
    if (!dashboard_id.isEmpty() && stored == nullptr) {
        return {};
    }
    DashboardDefinition definition;
    QString folder = folder_id;
    if (stored != nullptr) {
        definition = stored->definition;
        folder = stored->folder_id;
    } else {
        definition.name = context.store.tree().uniqueName(folder, "Dashboard");
        definition.title = definition.name;
    }
    DashboardEditDialog dialog(context.store, definition, folder, dashboard_id, context.parent);
    if (dialog.exec() != QDialog::Accepted) {
        return {};
    }
    if (stored != nullptr) {
        // The rows may have changed meanwhile: only the texts come from the window.
        DashboardDefinition updated = context.store.tree().dashboard(dashboard_id)->definition;
        updated.name = dialog.definition().name;
        updated.title = dialog.definition().title;
        updated.subtitle = dialog.definition().subtitle;
        context.store.updateDashboard(dashboard_id, updated);
        return dashboard_id;
    }
    DashboardDocument document;
    document.definition = dialog.definition();
    return context.store.addDashboard(document, folder);
}

} // namespace bonsaiviewer::modules::dashboard
