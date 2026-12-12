// This file was generated with the assistance of an AI coding tool.
/********************************************************************************
 *                                                                              *
 * This file is part of Bonsai.                                                 *
 *                                                                              *
 * Bonsai is free software: you can redistribute it and/or modify               *
 * it under the terms of the GNU General Public License as published by         *
 * the Free Software Foundation, either version 3.0 of the License, or          *
 * (at your option) any later version.                                          *
 *                                                                              *
 * Bonsai is distributed in the hope that it will be useful,                    *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of               *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the                 *
 * GNU General Public License for more details.                                 *
 *                                                                              *
 * You should have received a copy of the GNU General Public License            *
 * along with this program. If not, see <http://www.gnu.org/licenses/>.         *
 *                                                                              *
 ********************************************************************************/

#include "MainWindow.h"

#include "../ifcviewer/AppSettings.h"
#include "../ifcviewer/Federation.h"
#include "../ifcviewer/SceneLoader.h"
#include "../ifcviewer/ViewportWindow.h"
#include "SessionState.h"
#include "components/Buttons.h"
#include "components/Dialog.h"
#include "components/GenericTopPanel.h"
#include "components/SpecificTopPanel.h"
#include "components/FlowLayout.h"
#include "components/Panel.h"
#include "components/Style.h"
#include "components/Tabs.h"
#include "modules/models/Commands.h"
#include "modules/todo/Panel.h"
#include "modules/models/View.h"
#include "modules/models/Panel.h"
#include "modules/project/Commands.h"
#include "modules/project/RecentProjects.h"
#include "modules/properties/View.h"
#include "modules/properties/Panel.h"
#include "modules/settings/Dialog.h"
#include "modules/spatial_hierarchy/View.h"
#include "modules/spatial_hierarchy/Panel.h"
#include "modules/menubar/MenuBar.h"
#include "modules/searchbar/SearchBar.h"
#include "modules/filters/View.h"
#include "modules/filters/Panel.h"
#include "modules/measurement/Panel.h"
#include "modules/measurement/IfcMeasurements.h"
#include "modules/table/Panel.h"
#include "modules/table/TableStore.h"
#include "modules/svg_plans/PlanGeneration.h"
#include "modules/dashboard/ChartEvaluator.h"
#include "modules/dashboard/DashboardStore.h"
#include "modules/dashboard/DashboardView.h"
#include "modules/dashboard/DashboardsView.h"
#include "modules/table/TablesPanel.h"
#include "modules/table/TablesView.h"
#include "modules/table/View.h"
#include "modules/ids/Editor.h"
#include "modules/ids/View.h"
#include "modules/diff/View.h"
#include "services/IfcDiff/DiffMarks.h"
#include "modules/rule/ClashView.h"
#include "modules/rule/RulePanels.h"
#include "modules/rule/RuleTree.h"
#include "modules/text_digger/Panel.h"
#include "modules/text_digger/View.h"
#include "services/ActionPipeline.h"
#include "services/AppearanceService.h"
#include "services/ActiveView.h"
#include "services/UndoStack.h"
#include "services/ShortcutStore.h"

#include <functional>
#include <QSettings>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonArray>
#include <QInputDialog>
#include "services/CameraService.h"
#include "services/CategoryOverrideFilter.h"
#include "services/ContextMenuBuilder.h"
#include "services/EntitySetStore.h"
#include "services/FilterRunner.h"
#include "services/BcfViewpoints.h"
#include "modules/bcf/Panel.h"
#include "modules/bcf/View.h"
#include "services/ActiveFilters.h"
#include "services/RelationValues.h"
#include "services/FilterStore.h"
#include "services/TreePanelFramework.h"
#include "modules/class_tree/ClassTreeDataSource.h"
#include "modules/unified_tree/Panel.h"
#include "modules/unified_tree/View.h"
#include "modules/tree_explorer/Panel.h"
#include "modules/tree_explorer/View.h"
#include <QTreeWidget>
#include "services/IdsBridge.h"
#include "services/IdsPropertyChecks.h"
#include "services/clash/ObjectClashIndex.h"
#include "services/PropertyCatalog.h"
#include "services/IfcDataAccess.h"
#include "services/PanelManager.h"
#include "services/PickingService.h"
#include "services/PopupService.h"
#include "services/QueryEngine.h"
#include "services/SectionPlaneManager.h"
#include "services/SelectionService.h"
#include "modules/viewport/Commands.h"
#include "modules/viewport/Panel.h"
#include "modules/viewport/View.h"
#include "modules/easy_load/View.h"
#include "modules/external_documents/Panel.h"
#include "modules/external_documents/GridPanel.h"
#include "modules/external_documents/View.h"

#include <QAction>
#include <QCloseEvent>
#include <QDockWidget>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QFont>
#include <QIcon>
#include <QLabel>
#include <QMenu>
#include <QColorDialog>
#include <QPushButton>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QShortcut>
#include <QSignalBlocker>
#include <QStackedWidget>
#include <QStatusBar>
#include <QProgressBar>
#include <QToolButton>
#include <QVBoxLayout>

namespace bonsaiviewer::shell {

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    session_state_ = new bonsaiviewer::SessionState(this);
    auto on_mutated = [this]() {
        setWindowModified(true);
        updateWindowTitle();
    };
    auto on_clean_state = [this]() {
        setWindowModified(false);
        updateWindowTitle();
    };
    connect(session_state_, &bonsaiviewer::SessionState::federationChanged, this, on_mutated);
    connect(session_state_, &bonsaiviewer::SessionState::modelsChanged,     this, on_mutated);
    connect(session_state_, &bonsaiviewer::SessionState::projectReset,      this, on_clean_state);
    connect(session_state_, &bonsaiviewer::SessionState::projectOpened,     this, on_clean_state);
    connect(session_state_, &bonsaiviewer::SessionState::projectSaved,      this, on_clean_state);

    // Every successful open/save (local or cloud) feeds the recent list.
    auto remember_recent = [](const QString& path) {
        modules::project::RecentProjects::add(path);
    };
    connect(session_state_, &bonsaiviewer::SessionState::projectOpened, this, remember_recent);
    connect(session_state_, &bonsaiviewer::SessionState::projectSaved,  this, remember_recent);
    setupChrome();
    setupViewport();
    setupPanels();
    setupStatus();
    setupLoader();
    setupMenuBar();
    setupRibbon();
    // The checkable ribbon buttons (every ribbon and panel): outlined, and
    // framed in the accent colour when pressed.
    components::buttons::markToggleButtons(this);
    resize(1720, 980);
}

namespace {

// BonsaiViewer31: one QShortcut per function, named after its id so that
// syncShortcutKeys finds it again. The key comes from ShortcutStore.
void bindShortcut(QWidget* window, const QString& id, std::function<void()> handler) {
    auto* shortcut = new QShortcut(
        bonsaiviewer::services::ShortcutStore::instance().sequence(id), window);
    shortcut->setObjectName(id);
    shortcut->setContext(Qt::WindowShortcut);
    QObject::connect(shortcut, &QShortcut::activated, window, std::move(handler));
}

// Re-reads the key of every bound function after a change in ShortcutStore.
void syncShortcutKeys(QWidget* window) {
    const auto& store = bonsaiviewer::services::ShortcutStore::instance();
    for (auto* shortcut : window->findChildren<QShortcut*>()) {
        if (store.definition(shortcut->objectName()) == nullptr) continue;
        shortcut->setKey(store.sequence(shortcut->objectName()));
    }
}

} // namespace

void MainWindow::setupChrome() {
    setObjectName("appWindow");
    setDockOptions(QMainWindow::AllowNestedDocks |
                   QMainWindow::AllowTabbedDocks |
                   QMainWindow::GroupedDragging);

    // BonsaiViewer31: the functions that are not ribbon buttons are bound
    // here; the ribbon buttons in populateGenericTopPanel, the search bar in
    // setupRibbon. Every key is read from ShortcutStore.
    // BonsaiViewer27: the stack exists only once the services are created.
    bindShortcut(this, "view.undo", [this]() {
        if (undo_stack_ != nullptr) undo_stack_->undo();
    });
    bindShortcut(this, "section.plane", [this]() {
        modules::viewport::commands::toggleSection(*session_state_, *viewport_widget_->viewport());
    });
    bindShortcut(this, "section.remove", [this]() {
        modules::viewport::commands::clearSection(*session_state_, *viewport_widget_->viewport());
    });
    bindShortcut(this, "section.hide", [this]() {
        auto* viewport = viewport_widget_->viewport();
        viewport->setSectionGizmosHidden(!viewport->sectionGizmosHidden());
    });
    bindShortcut(this, "section.suspend", [this]() {
        auto* viewport = viewport_widget_->viewport();
        viewport->setSectionsSuspended(!viewport->sectionsSuspended());
    });
    bindShortcut(this, "camera.fly", [this]() {
        modules::viewport::commands::fly(*session_state_, *viewport_widget_->viewport());
    });
    bindShortcut(this, "tool.measure_distance", [this]() {
        modules::viewport::commands::toggleDistance(*viewport_widget_->viewport());
    });
    bindShortcut(this, "tool.measure_area", [this]() {
        modules::viewport::commands::toggleArea(*viewport_widget_->viewport());
    });
    bindShortcut(this, "tool.measure_volume", [this]() {
        modules::viewport::commands::toggleVolume(*viewport_widget_->viewport());
    });
    bindShortcut(this, "view.xray", [this]() { viewport_widget_->viewport()->toggleXray(); });
    bindShortcut(this, "view.focus_selection", [this]() {
        modules::viewport::commands::viewSelected(*viewport_widget_->viewport());
    });
    bindShortcut(this, "view.all", [this]() { viewport_widget_->viewport()->viewAll(); });
    bindShortcut(this, "view.projection", [this]() { viewport_widget_->viewport()->toggleProjection(); });
    {
        using SV = ViewportCore::StandardView;
        const std::pair<const char*, SV> views[] = {
            {"view.front", SV::Front}, {"view.back", SV::Back}, {"view.right", SV::Right},
            {"view.left", SV::Left},   {"view.top", SV::Top},   {"view.bottom", SV::Bottom}};
        for (const auto& [id, view] : views) {
            const SV v = view;
            bindShortcut(this, id, [this, v]() { viewport_widget_->viewport()->setStandardView(v); });
        }
    }
    bindShortcut(this, "view.isolate_selection", [this]() {
        active_view_->isolate(selection_service_->selectionIdsAsVector());
    });
    connect(&bonsaiviewer::services::ShortcutStore::instance(),
            &bonsaiviewer::services::ShortcutStore::changed, this,
            [this]() { syncShortcutKeys(this); });
    updateWindowTitle();
}

QToolButton* MainWindow::makePanelToggle(const QString& text, QDockWidget* dock) {
    auto* button = components::buttons::makeButton(text, ":/icons/sidebar-expand.svg", this);
    button->setCheckable(true);
    button->setChecked(dock->isVisible());
    connect(button, &QToolButton::toggled, dock, [dock](bool checked) {
        dock->setVisible(checked);
        if (checked) dock->raise();
    });
    connect(dock, &QDockWidget::visibilityChanged, button, [button](bool visible) {
        const QSignalBlocker blocker(button);
        button->setChecked(visible);
    });
    return button;
}

void MainWindow::populateRecentMenu(QMenu* menu) {
    menu->clear();

    const QStringList recent = modules::project::RecentProjects::list();
    if (recent.isEmpty()) {
        QAction* empty = menu->addAction("No Recent Projects");
        empty->setEnabled(false);
        return;
    }

    for (const QString& path : recent) {
        QAction* action = menu->addAction(QFileInfo(path).fileName());
        action->setToolTip(path);
        connect(action, &QAction::triggered, this, [this, path]() {
            // A plain .ifc is a model: use the Add Model flow. Anything
            // else (project files) keeps the project-open path.
            const bool is_ifc = QFileInfo(path).suffix().compare(
                                    QStringLiteral("ifc"), Qt::CaseInsensitive) == 0;
            const bool opened = is_ifc
                ? modules::models::commands::addModelFromPath(*session_state_, path)
                : modules::project::commands::openProjectPath(
                      *session_state_, *this, *viewport_widget_->viewport(), path);
            // A recent entry that no longer loads is dropped so it stops
            // cluttering the menu (e.g. moved/deleted file).
            if (!opened && !QFileInfo::exists(path)) {
                modules::project::RecentProjects::remove(path);
            }
        });
    }

    menu->addSeparator();
    QAction* clear = menu->addAction("Clear Recent Projects");
    connect(clear, &QAction::triggered, this, []() {
        modules::project::RecentProjects::clear();
    });
}

// TI21: the number of workspace tabs (Home, Filter, Table, IDS, Diff,
// GeometryRule, Clash Filter, BCF, Dashboard); the Inspect tab comes right after them.
namespace {
constexpr int kWorkspaceCount = 9;
}

// TI05: the generic top panel hosts the search bar's neighbours — the
// display, box, zoom and colour groups — always visible whatever the
// ribbon tab.
void MainWindow::populateGenericTopPanel(components::GenericTopPanel* panel) {

    auto* hide_selected = components::buttons::makeButton("Hide", ":/icons/eye-closed.svg", this);
    connect(hide_selected, &QToolButton::clicked, this, [this]() {
        active_view_->remove(selection_service_->selectionIdsAsVector());
    });
    auto* show_all = components::buttons::makeButton("Show All", ":/icons/eye.svg", this);
    connect(show_all, &QToolButton::clicked, this, [this]() {
        active_view_->showAll();
    });
    auto* invert_selection = components::buttons::makeButton("Invert View", ":/icons/intersect.svg", this);
    connect(invert_selection, &QToolButton::clicked, this, [this]() {
        active_view_->invert();
    });
    // TI02 Display group: show the selection, hide everything, and
    // "Select Everything in view" (B01 from B02's visible set).
    auto* show_selected = components::buttons::makeButton("Show", ":/icons/eye-solid.svg", this);
    connect(show_selected, &QToolButton::clicked, this, [this]() {
        active_view_->add(selection_service_->selectionIdsAsVector());
    });
    auto* select_in_view = components::buttons::makeButton("Select Everything", ":/icons/cursor-pointer.svg", this);
    connect(select_in_view, &QToolButton::clicked, this, [this]() {
        selection_service_->setSelection(active_view_->visibleIds(),
                                         bonsaiviewer::services::SelectionSource::Service,
                                         bonsaiviewer::services::SelectionMode::Replace);
    });
    // Spec 02 Restore the View: one click resets the display state —
    // every colour / transparency override (B04), every hidden model,
    // and every hidden element (B02's showAll, which re-applies the
    // category filter).
    auto* restore_view = components::buttons::makeButton("Restore View", ":/icons/refresh-double.svg", this);
    connect(restore_view, &QToolButton::clicked, this, [this]() {
        appearance_service_->clearOverrides();
        for (std::uint32_t session_model_id : session_state_->sessionModelIds()) {
            viewport_widget_->viewport()->showModel(session_model_id);
        }
        active_view_->showAll();
        session_state_->setStatusMessage("Display", "View restored");
    });

    // TI02 quick category menu: « Show / Hide » toggles for the
    // categories a neophyte needs (B03 is the gate — a disabled
    // category can never come back through isolation or Show All).
    auto* categories = components::buttons::makeButton("Categories", ":/icons/filter.svg", this);
    categories->setPopupMode(QToolButton::InstantPopup);
    auto* categories_menu = new QMenu(categories);
    for (const char* category : {"IfcWall", "IfcSlab", "IfcRoof", "IfcCeiling",
                                 "IfcSpace", "IfcOpeningElement"}) {
        const QString ifc_class = QString::fromUtf8(category);
        auto* action = categories_menu->addAction(QString::fromUtf8(category));
        action->setCheckable(true);
        action->setChecked(category_filter_->isCategoryEnabled(ifc_class));
        connect(action, &QAction::toggled, this, [this, ifc_class](bool enabled) {
            category_filter_->setCategoryEnabled(ifc_class, enabled);
        });
        connect(category_filter_, &bonsaiviewer::services::CategoryOverrideFilter::categoryChanged,
                this, [action, ifc_class](const QString& changed, bool enabled) {
                    if (changed == ifc_class) action->setChecked(enabled);
                });
    }
    categories->setMenu(categories_menu);

    // Spec 04 Box (TI04): a temporary set of objects with session
    // lifetime, driven through B07. Isolate goes through B08, Hide
    // through B02.
    const auto report_box = [this]() {
        session_state_->setStatusMessage(
            "Box", QStringLiteral("Box: %1 objects")
                       .arg(entity_set_store_->current().size()));
    };
    auto* selection_to_box = components::buttons::makeButton("Selection", ":/icons/box-arrow-in.svg", this);
    connect(selection_to_box, &QToolButton::clicked, this, [this, report_box]() {
        entity_set_store_->replaceCurrent(selection_service_->selectionIdsAsVector());
        report_box();
    });
    auto* add_to_box = components::buttons::makeButton("Add", ":/icons/box-plus.svg", this);
    connect(add_to_box, &QToolButton::clicked, this, [this, report_box]() {
        entity_set_store_->addToCurrent(selection_service_->selectionIdsAsVector());
        report_box();
    });
    auto* remove_from_box = components::buttons::makeButton("Remove", ":/icons/box-minus.svg", this);
    connect(remove_from_box, &QToolButton::clicked, this, [this, report_box]() {
        entity_set_store_->removeFromCurrent(selection_service_->selectionIdsAsVector());
        report_box();
    });
    auto* isolate_box = components::buttons::makeButton("Isolate", ":/icons/box-eye.svg", this);
    connect(isolate_box, &QToolButton::clicked, this, [this]() {
        const auto& current = entity_set_store_->current();
        if (current.empty()) {
            session_state_->setStatusMessage("Box", "The box is empty");
            return;
        }
        action_pipeline_->run(current, bonsaiviewer::services::ActionPipeline::Action::Isolate);
    });
    auto* hide_box = components::buttons::makeButton("Hide", ":/icons/box-eye-off.svg", this);
    connect(hide_box, &QToolButton::clicked, this, [this]() {
        const auto& current = entity_set_store_->current();
        if (current.empty()) {
            session_state_->setStatusMessage("Box", "The box is empty");
            return;
        }
        action_pipeline_->run(current, bonsaiviewer::services::ActionPipeline::Action::RemoveFromView);
    });
    // Box Storage: save the current box to a slot, or isolate the view
    // on a saved slot without touching the current box.
    auto* box_storage = components::buttons::makeButton("Box Storage", ":/icons/floppy-disk.svg", this);
    box_storage->setPopupMode(QToolButton::InstantPopup);
    auto* box_storage_menu = new QMenu(box_storage);
    for (int slot = 1; slot <= bonsaiviewer::services::EntitySetStore::kSlotCount; ++slot) {
        box_storage_menu->addAction(
            QStringLiteral("Save to Slot %1").arg(slot), this, [this, slot, report_box]() {
                entity_set_store_->saveSlot(slot);
                report_box();
            });
    }
    box_storage_menu->addSeparator();
    for (int slot = 1; slot <= bonsaiviewer::services::EntitySetStore::kSlotCount; ++slot) {
        box_storage_menu->addAction(
            QStringLiteral("Isolate Slot %1").arg(slot), this, [this, slot]() {
                const auto& slot_ids = entity_set_store_->slot(slot);
                if (slot_ids.empty()) {
                    session_state_->setStatusMessage(
                        "Box", QStringLiteral("Slot %1 is empty").arg(slot));
                    return;
                }
                action_pipeline_->run(slot_ids,
                                      bonsaiviewer::services::ActionPipeline::Action::Isolate);
            });
    }
    box_storage->setMenu(box_storage_menu);


    // TI02 Colour group (B04): paint, restore the baked colour (opacity
    // kept), and the transparency presets.
    auto* paint = components::buttons::makeButton("Paint", ":/icons/paint-bucket.svg", this);
    connect(paint, &QToolButton::clicked, this, [this]() {
        const QColor colour = QColorDialog::getColor(Qt::white, this, QStringLiteral("Paint"));
        if (!colour.isValid()) return;
        appearance_service_->setColour(selection_service_->selectionIdsAsVector(), colour);
    });
    auto* remove_colour = components::buttons::makeButton("Remove Colour", ":/icons/paint-bucket-off.svg", this);
    connect(remove_colour, &QToolButton::clicked, this, [this]() {
        appearance_service_->removeColour(selection_service_->selectionIdsAsVector());
    });
    auto* transparency = components::buttons::makeButton("Transparency", ":/icons/cube-bandage.svg", this);
    connect(transparency, &QToolButton::clicked, this, [this]() {
        // The spec's preset dialog: 100/75/50/25 % opacity, 100 restores.
        components::Dialog dialog(this);
        auto* presets = new QWidget(&dialog);
        auto* preset_layout = new QHBoxLayout(presets);
        for (int percent : {100, 75, 50, 25}) {
            auto* preset_button = new QPushButton(QString::number(percent) + QStringLiteral("%"), &dialog);
            connect(preset_button, &QPushButton::clicked, &dialog, [this, percent, &dialog]() {
                appearance_service_->setOpacity(
                    selection_service_->selectionIdsAsVector(), percent);
                dialog.accept();
            });
            preset_layout->addWidget(preset_button);
        }
        dialog.addBodyWidget(presets);
        dialog.exec();
    });

    // TI05 ZOOM group (TI02's Fit View and Perpendicular View).
    auto* fit_view = components::buttons::makeButton("Fit View", ":/icons/cube-scan.svg", this);
    connect(fit_view, &QToolButton::clicked, this, [this]() {
        camera_service_->fitView();
    });
    auto* perpendicular_view = components::buttons::makeButton("Perpendicular", ":/icons/perspective-view.svg", this);
    perpendicular_view->setCheckable(true);
    connect(perpendicular_view, &QToolButton::toggled, this, [this](bool checked) {
        perpendicular_mode_ = checked;
        if (!viewport_widget_) return;
        if (checked) viewport_widget_->viewport()->setCursor(Qt::CrossCursor);
        else viewport_widget_->viewport()->unsetCursor();
        session_state_->setStatusMessage(
            "Orientation",
            checked ? "Perpendicular view armed - left click a surface"
                    : QStringLiteral("Orientation"));
    });

    // BonsaiViewer31: the buttons above, bound to their shortcuts. A shortcut
    // runs the button's own handler, so both paths stay identical.
    bindShortcut(this, "view.hide", [hide_selected]() { hide_selected->click(); });
    bindShortcut(this, "view.show", [show_selected]() { show_selected->click(); });
    bindShortcut(this, "view.show_all", [show_all]() { show_all->click(); });
    bindShortcut(this, "view.invert", [invert_selection]() { invert_selection->click(); });
    bindShortcut(this, "view.restore", [restore_view]() { restore_view->click(); });
    bindShortcut(this, "select.all", [select_in_view]() { select_in_view->click(); });
    bindShortcut(this, "color.paint", [paint]() { paint->click(); });
    bindShortcut(this, "color.remove", [remove_colour]() { remove_colour->click(); });
    bindShortcut(this, "color.transparency", [transparency]() { transparency->click(); });
    bindShortcut(this, "box.set", [selection_to_box]() { selection_to_box->click(); });
    bindShortcut(this, "box.add", [add_to_box]() { add_to_box->click(); });
    bindShortcut(this, "box.remove", [remove_from_box]() { remove_from_box->click(); });
    bindShortcut(this, "box.isolate", [isolate_box]() { isolate_box->click(); });
    bindShortcut(this, "box.hide", [hide_box]() { hide_box->click(); });
    bindShortcut(this, "view.fit", [fit_view]() { fit_view->click(); });
    bindShortcut(this, "view.perpendicular", [perpendicular_view]() { perpendicular_view->click(); });
    // Toggle Visibility (BonsaiViewer31): the selection is hidden when all of
    // it is shown, shown otherwise.
    bindShortcut(this, "view.toggle_visibility", [this]() {
        const auto ids = selection_service_->selectionIdsAsVector();
        if (ids.empty()) return;
        bool all_visible = true;
        for (const auto id : ids) {
            if (!active_view_->isVisible(id)) {
                all_visible = false;
                break;
            }
        }
        if (all_visible) active_view_->remove(ids);
        else active_view_->add(ids);
    });

    // Spec 02 section controls (user-placed in the generic band): arm
    // the tool, remove every plane, hide the gizmos (cuts stay),
    // suspend (gizmos and cuts both stop). The toggles are checkable so
    // their state is visible, per the spec.
    auto* section_mode = components::buttons::makeButton("Add", ":/icons/cube-cut-with-curve.svg", this);
    section_mode->setCheckable(true);
    connect(section_mode, &QToolButton::toggled, this, [this](bool checked) {
        // Guarded: the sectionToolChanged sync below also sets the
        // button, and the tool can be toggled from the K shortcut or
        // Esc — only push the user's click when it changes the state.
        if (checked != viewport_widget_->viewport()->sectionToolActive()) {
            modules::viewport::commands::toggleSection(*session_state_,
                                                       *viewport_widget_->viewport());
        }
    });
    // Spec 02: arming the section tool turns the cursor into a knife
    // (the section icon as a custom cursor — no dedicated knife asset);
    // the one-shot auto-deactivation restores it after the plane is
    // created.
    connect(viewport_widget_->viewport(), &ViewportWindow::sectionToolChanged,
            this, [this, section_mode](bool active) {
        section_mode->blockSignals(true);
        section_mode->setChecked(active);
        section_mode->blockSignals(false);
        if (active) {
            const QPixmap knife =
                QIcon(QStringLiteral(":/icons/cube-cut-with-curve.svg"))
                    .pixmap(QSize(24, 24));
            viewport_widget_->viewport()->setCursor(QCursor(knife, 8, 8));
        } else {
            viewport_widget_->viewport()->unsetCursor();
        }
    });
    // Remove / Hide / Suspend gathered under one "Modify" dropdown so the
    // SECTION group stays two buttons wide; the toggles stay checkable
    // in the menu so their state remains visible.
    auto* modify_section = components::buttons::makeButton("Modify", ":/icons/settings.svg", this);
    modify_section->setPopupMode(QToolButton::InstantPopup);
    auto* modify_menu = new QMenu(modify_section);
    modify_menu->addAction(QStringLiteral("Remove Section"), this, [this]() {
        section_manager_->clear();
    });
    auto* hide_action = modify_menu->addAction(QStringLiteral("Hide Section"));
    hide_action->setCheckable(true);
    connect(hide_action, &QAction::toggled, this, [this](bool checked) {
        section_manager_->setGizmosHidden(checked);
    });
    auto* suspend_action = modify_menu->addAction(QStringLiteral("Suspend Section"));
    suspend_action->setCheckable(true);
    connect(suspend_action, &QAction::toggled, this, [this](bool checked) {
        section_manager_->setSuspended(checked);
    });
    // BonsaiViewer02 Cut Box: six section cuts on the box of the selected object.
    modify_menu->addAction(QStringLiteral("Cut Box"), this, [this]() {
        const auto ids = selection_service_->selectionIdsAsVector();
        if (ids.size() != 1) {
            session_state_->setStatusMessage("Section", "Select one object to cut its box");
            return;
        }
        Eigen::Vector3f mn, mx;
        if (!viewport_widget_->viewport()->computeObjectAabb(ids.front(), mn, mx)) {
            session_state_->setStatusMessage("Section", "The object has no geometry");
            return;
        }
        if (!section_manager_->addCutBox(mn, mx)) {
            session_state_->setStatusMessage("Section", "Remove the section planes before a cut box");
            return;
        }
        session_state_->setStatusMessage("Section", "Cut box added");
    });
    modify_section->setMenu(modify_menu);

    components::buttons::addButtonGroups(panel->left(), {
        components::buttons::makeButtonGroup("SELECTION", {hide_selected, show_selected, show_all, invert_selection, select_in_view, restore_view}, this),
        components::buttons::makeButtonGroup("CATEGORIES", {categories}, this),
        components::buttons::makeButtonGroup("SECTION", {section_mode, modify_section}, this),
    });
    // Spec 05: Box centred on the band, Zoom and Colour justified on the
    // right edge (GenericTopPanel zones).
    components::buttons::addButtonGroups(panel->centre(), {
        components::buttons::makeButtonGroup("BOX", {selection_to_box, add_to_box, remove_from_box, isolate_box, hide_box, box_storage}, this),
    });
    components::buttons::addButtonGroups(panel->right(), {
        components::buttons::makeButtonGroup("ZOOM", {fit_view, perpendicular_view}, this),
        components::buttons::makeButtonGroup("COLOUR", {paint, remove_colour, transparency}, this),
    });

    // Hover: the name in bold and a very short description. Set before the
    // labels are removed below.
    const auto describe = [](QToolButton* button, const QString& description) {
        button->setToolTip(QStringLiteral("<b>%1</b><br>%2").arg(button->text(), description));
    };
    describe(hide_selected, "Hide the selected objects.");
    describe(show_selected, "Show the selected objects.");
    describe(show_all, "Show all the hidden objects.");
    describe(invert_selection, "Swap the visible and hidden objects.");
    describe(select_in_view, "Select all the visible objects.");
    describe(restore_view, "Reset colours, hidden models and hidden objects.");
    describe(categories, "Show or hide IFC categories.");
    describe(selection_to_box, "Replace the box with the selection.");
    describe(add_to_box, "Add the selection to the box.");
    describe(remove_from_box, "Remove the selection from the box.");
    describe(isolate_box, "Show only the objects of the box.");
    describe(hide_box, "Hide the objects of the box.");
    describe(box_storage, "Save the box to a slot, or isolate a slot.");
    describe(paint, "Colour the selected objects.");
    describe(remove_colour, "Remove the colour of the selected objects.");
    describe(transparency, "Set the opacity of the selected objects.");
    describe(fit_view, "Frame the whole model.");
    describe(perpendicular_view, "Arm the view perpendicular to a surface.");
    describe(section_mode, "Add a section plane.");
    describe(modify_section, "Remove, hide or suspend the section.");

    // Icon only: the name and description are in the hover tooltip.
    for (QToolButton* button : panel->findChildren<QToolButton*>()) {
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        button->setText(QString());
    }
}

QWidget* MainWindow::buildInspectRibbonPage() {
    auto* page = new QFrame(this);
    page->setObjectName("ribbonPage");
    auto* row = new QHBoxLayout(page);
    row->setContentsMargins(2, 4, 2, 4);
    row->setSpacing(0);

    auto* distance = components::buttons::makeButton("Distance", ":/icons/select-edge3d.svg", this);
    connect(distance, &QToolButton::clicked, this, [this]() {
        modules::viewport::commands::toggleDistance(*viewport_widget_->viewport());
    });
    auto* area = components::buttons::makeButton("Area", ":/icons/select-face3d.svg", this);
    connect(area, &QToolButton::clicked, this, [this]() {
        modules::viewport::commands::toggleArea(*viewport_widget_->viewport());
    });
    auto* volume = components::buttons::makeButton("Volume", ":/icons/select-point3d.svg", this);
    connect(volume, &QToolButton::clicked, this, [this]() {
        modules::viewport::commands::toggleVolume(*viewport_widget_->viewport());
    });

    components::buttons::addButtonGroups(row, {
        components::buttons::makeButtonGroup("MEASURE", {distance, area, volume}, this),
    });
    row->addStretch(1);
    return page;
}

void MainWindow::setupRibbon() {
    auto* shell = new QFrame(this);

    auto* shell_layout = new QVBoxLayout(shell);
    shell_layout->setContentsMargins(0, 0, 0, 0);
    shell_layout->setSpacing(0);

    // TI21 phase 1: the workspace tabs (Home, Filter, Table, IDS, Diff,
    // GeometryRule, Clash Filter, BCF) and the Inspect tab share one row.
    // Workspace tabs are indexes 0 to kWorkspaceCount - 1, then Inspect.
    ribbon_tabs_ = new components::TabBar(shell);
    ribbon_tabs_->addTab("Home");
    ribbon_tabs_->addTab("Filter");
    ribbon_tabs_->addTab("Table");
    ribbon_tabs_->addTab("IDS");
    ribbon_tabs_->addTab("Diff"); // BonsaiViewer34
    ribbon_tabs_->addTab("Rule Config"); // BonsaiViewer09 (formerly GeometryRule)
    ribbon_tabs_->addTab("Manage Rule Result"); // BonsaiViewer09 (formerly Clash Filter)
    ribbon_tabs_->addTab("BCF"); // BonsaiViewer10
    ribbon_tabs_->addTab("Dashboard"); // BonsaiViewer25
    ribbon_tabs_->addTab("Inspect");
    // TI21 phase 2: the last tab adds a user tab; tabs can be reordered.
    ribbon_tabs_->addTab("+");
    ribbon_tabs_->setTabToolTip(kWorkspaceCount + 1, "Add a tab");
    ribbon_tabs_->setTabData(kWorkspaceCount, QStringLiteral("inspect"));
    ribbon_tabs_->setTabData(kWorkspaceCount + 1, QStringLiteral("add"));
    ribbon_tabs_->setMovable(true);
    ribbon_tabs_->setContextMenuPolicy(Qt::CustomContextMenu);
    ribbon_tabs_->setCurrentIndex(0);

    auto* ribbon_band = new QFrame(shell);
    ribbon_band_ = ribbon_band;
    ribbon_band->setObjectName("ribbonBand");
    auto* band_layout = new QVBoxLayout(ribbon_band);
    band_layout->setContentsMargins(0, 0, 0, 0);
    band_layout->setSpacing(0);

    ribbon_pages_ = new QStackedWidget(ribbon_band);
    // Workspaces: no ribbon content, the band is hidden on these tabs.
    for (int i = 0; i < kWorkspaceCount; ++i) {
        ribbon_pages_->addWidget(new QWidget(ribbon_pages_));
    }
    ribbon_pages_->addWidget(buildInspectRibbonPage());

    band_layout->addWidget(ribbon_pages_);
    // TI01: the menu bar sits above the tabs ribbon (spec 05). The shell
    // replaces the QMainWindow's own menu area, so the QMenuBar holding
    // the File / Display / Window / Help menus becomes its first row.
    shell_layout->addWidget(menuBar());
    shell_layout->addWidget(ribbon_tabs_);
    // TI05: the generic top panel below the tabs bar — search bar in the
    // left corner, then the display / box / zoom / colour groups. Always
    // visible whatever the ribbon tab.
    auto* generic_panel = new components::GenericTopPanel(shell);
    auto* search_bar = new modules::searchbar::SearchBar(query_engine_,
                                                         action_pipeline_, generic_panel);
    generic_panel->setSearchBar(search_bar);
    bindShortcut(this, "search.focus", [search_bar]() { search_bar->focusSearch(); });
    populateGenericTopPanel(generic_panel);
    generic_panel->makeCompact();
    // TI05: one specific top panel per tab, switched with the ribbon.
    // Empty until a feature registers its content.
    auto* specific_panel = new components::SpecificTopPanel(shell);
    specific_panel_ = specific_panel;
    specific_panel->addTab(QStringLiteral("Home"));
    specific_panel->addTab(QStringLiteral("Filter"));
    specific_panel->addTab(QStringLiteral("Table"));
    specific_panel->addTab(QStringLiteral("IDS"));
    specific_panel->addTab(QStringLiteral("Diff"));
    // Its buttons (run, rule file) are in the Rule panel.
    specific_panel->addTab(QStringLiteral("Rule Config"));
    // Its buttons are a dock panel (Rule Result Tools), not a band.
    specific_panel->addTab(QStringLiteral("Manage Rule Result"));
    specific_panel->addTab(QStringLiteral("BCF"));
    // BonsaiViewer25: no band; the panels have their own buttons (Window menu, panel toolbars).
    specific_panel->addTab(QStringLiteral("Dashboard"));
    specific_index_.insert(QStringLiteral("inspect"), specific_panel->addTab(QStringLiteral("Inspect")));
    // Order below the tabs: the tab ribbon, then the specific panel.
    shell_layout->addWidget(ribbon_band);
    shell_layout->addWidget(specific_panel);
    // Spec 05: the generic panel (Selection, Categories, Section, Box,
    // Zoom, Colour) sits at the top of the 3D view, always reachable.
    viewport_area_layout_->insertWidget(0, generic_panel);

    // The ribbon band is shown on Inspect only (onRibbonTabChanged).
    ribbon_band->setVisible(false); // Home is the first tab, shown at start-up

    setMenuWidget(shell);
    setupWorkspaces();
}

// TI21: the workspaces, each one a PanelManager tab with its own dock layout.
// Phase 1: Home, Filter and Table, whose default layout is applied on the
// first visit; afterwards PanelManager restores what the user left. Phase 2:
// user tabs ("+"), rename / delete / reorder, and the saved layouts.
void MainWindow::setupWorkspaces() {
    const QStringList names{QStringLiteral("Home"), QStringLiteral("Filter"), QStringLiteral("Table"),
                            QStringLiteral("IDS"), QStringLiteral("Diff"), QStringLiteral("Rule Config"),
                            QStringLiteral("Manage Rule Result"), QStringLiteral("BCF"), QStringLiteral("Dashboard")};
    for (int i = 0; i < names.size(); ++i) {
        const QString id = panel_manager_->addTab(names.at(i));
        workspace_ids_.append(id);
        ribbon_tabs_->setTabData(i, id);
        specific_index_.insert(id, i);
    }
    // Home is the start-up workspace: the shell already placed its panels,
    // so its defaults are applied in place.
    panel_manager_->switchTab(workspace_ids_.at(0));
    applyWorkspaceDefaults(0);
    workspace_defaults_applied_.append(workspace_ids_.at(0));
    restoreSavedLayouts();

    connect(ribbon_tabs_, &components::TabBar::currentChanged, this, &MainWindow::onRibbonTabChanged);
    // The "+" tab stays the last one, whatever the drag and drop.
    connect(ribbon_tabs_, &QTabBar::tabMoved, this, [this](int, int) {
        if (fixing_tab_order_) return;
        const int add = ribbonIndexOf(QStringLiteral("add"));
        if (add >= 0 && add != ribbon_tabs_->count() - 1) {
            fixing_tab_order_ = true;
            ribbon_tabs_->moveTab(add, ribbon_tabs_->count() - 1);
            fixing_tab_order_ = false;
        }
    });
    connect(ribbon_tabs_, &QWidget::customContextMenuRequested, this, &MainWindow::showRibbonTabMenu);
}

int MainWindow::ribbonIndexOf(const QString& key) const {
    for (int i = 0; i < ribbon_tabs_->count(); ++i) {
        if (ribbon_tabs_->tabData(i).toString() == key) return i;
    }
    return -1;
}

void MainWindow::onRibbonTabChanged(int index) {
    if (index < 0) return;
    const QString key = ribbon_tabs_->tabData(index).toString();
    if (key == QLatin1String("add")) {
        QStringList names;
        for (int i = 0; i < ribbon_tabs_->count(); ++i) names << ribbon_tabs_->tabText(i);
        int number = 1;
        while (names.contains(QStringLiteral("Tab %1").arg(number))) ++number;
        addUserTab(QStringLiteral("Tab %1").arg(number), true);
        return;
    }
    const bool inspect = key == QLatin1String("inspect");
    ribbon_band_->setVisible(inspect);
    ribbon_pages_->setCurrentIndex(inspect ? kWorkspaceCount : 0);
    specific_panel_->setCurrentIndex(specific_index_.value(key, 0));
    // Inspect keeps the panels of the workspace it was opened from.
    if (inspect || key.isEmpty()) return;
    panel_manager_->switchTab(key);
    if (!workspace_defaults_applied_.contains(key)) {
        // A user tab without a layout starts with the 3D view only (switchTab).
        const int workspace = workspace_ids_.indexOf(key);
        if (workspace >= 0) applyWorkspaceDefaults(workspace);
        workspace_defaults_applied_.append(key);
    }
    // A Clash Filter layout saved before its buttons became a panel: they
    // are placed on the top once, then the layout is the user's.
    if (workspace_ids_.size() > 6 && key == workspace_ids_.at(6)) {
        QSettings settings;
        if (!settings.value(QStringLiteral("clash/filterToolsPlaced"), false).toBool()) {
            placeClashFilterTools();
            panel_manager_->setPanelVisible(QStringLiteral("clash_filter_tools"), true);
        }
    }
}

void MainWindow::placeClashFilterTools() {
    addDockWidget(Qt::TopDockWidgetArea, clash_filter_tools_dock_);
    clash_filter_tools_dock_->setFloating(false);
    // As low as its buttons: a band, not a panel stretched over the view.
    resizeDocks({clash_filter_tools_dock_}, {clash_filter_tools_dock_->sizeHint().height()}, Qt::Vertical);
    QSettings().setValue(QStringLiteral("clash/filterToolsPlaced"), true);
}

QString MainWindow::addUserTab(const QString& name, bool select) {
    const QString id = panel_manager_->addTab(name);
    const int at = ribbonIndexOf(QStringLiteral("add"));
    const int index = ribbon_tabs_->insertTab(at, name);
    ribbon_tabs_->setTabData(index, id);
    specific_index_.insert(id, specific_panel_->addTab(name));
    if (select) ribbon_tabs_->setCurrentIndex(index);
    return id;
}

void MainWindow::showRibbonTabMenu(const QPoint& pos) {
    const int index = ribbon_tabs_->tabAt(pos);
    if (index < 0) return;
    const QString key = ribbon_tabs_->tabData(index).toString();
    const bool user_tab = !key.isEmpty() && key != QLatin1String("inspect") && key != QLatin1String("add")
        && !workspace_ids_.contains(key);
    QMenu menu(ribbon_tabs_);
    QAction* rename = menu.addAction("Rename");
    QAction* remove = menu.addAction("Delete");
    rename->setEnabled(user_tab);
    remove->setEnabled(user_tab);
    QAction* chosen = menu.exec(ribbon_tabs_->mapToGlobal(pos));
    if (chosen == rename) {
        bool ok = false;
        const QString name = QInputDialog::getText(this, "Rename Tab", "Name:", QLineEdit::Normal,
                                                   ribbon_tabs_->tabText(index), &ok).trimmed();
        if (!ok || name.isEmpty()) return;
        ribbon_tabs_->setTabText(index, name);
        panel_manager_->renameTab(key, name);
    } else if (chosen == remove) {
        if (!bonsaiviewer::services::popup::confirmation(
                this, QString("Delete the tab \"%1\" and its layout?").arg(ribbon_tabs_->tabText(index)))) {
            return;
        }
        // Leave the tab first, so that PanelManager never removes the current one.
        if (ribbon_tabs_->currentIndex() == index) ribbon_tabs_->setCurrentIndex(0);
        ribbon_tabs_->removeTab(ribbonIndexOf(key));
        panel_manager_->removeTab(key);
        workspace_defaults_applied_.removeAll(key);
    }
}

// Saved layouts: one JSON array in QSettings, in ribbon order. A workspace
// entry is {"kind": "workspace", "index": 0..7, "name", "layout": base64}, a user tab
// {"kind": "user", "name", "layout"}, Inspect {"kind": "inspect"}.
namespace {
const char* kSavedLayoutsKey = "layouts/tabs";
// The workspaces, in their index order (setupWorkspaces).
const QStringList kWorkspaceNames{QStringLiteral("Home"),  QStringLiteral("Filter"), QStringLiteral("Table"),
                                  QStringLiteral("IDS"),   QStringLiteral("Diff"),   QStringLiteral("Rule Config"),
                                  QStringLiteral("Manage Rule Result"), QStringLiteral("BCF"),
                                  QStringLiteral("Dashboard")};
// Former names of workspaces, for the layouts saved under them.
const QMap<QString, QString> kWorkspaceAliases{{QStringLiteral("GeometryRule"), QStringLiteral("Rule Config")},
                                               {QStringLiteral("Clash Filter"), QStringLiteral("Manage Rule Result")}};
}

void MainWindow::saveLayouts() {
    panel_manager_->snapshotCurrentTab();
    QJsonArray tabs;
    for (int i = 0; i < ribbon_tabs_->count(); ++i) {
        const QString key = ribbon_tabs_->tabData(i).toString();
        if (key == QLatin1String("add")) continue;
        QJsonObject tab;
        if (key == QLatin1String("inspect")) {
            tab["kind"] = "inspect";
        } else {
            const int workspace = workspace_ids_.indexOf(key);
            if (workspace >= 0) {
                tab["kind"] = "workspace";
                tab["index"] = workspace;
                tab["name"] = kWorkspaceNames[workspace]; // the index differs between versions
            } else {
                tab["kind"] = "user";
                tab["name"] = ribbon_tabs_->tabText(i);
            }
            tab["layout"] = QString::fromLatin1(panel_manager_->tabLayout(key).toBase64());
        }
        tabs.append(tab);
    }
    QSettings().setValue(kSavedLayoutsKey, QJsonDocument(tabs).toJson(QJsonDocument::Compact));
    session_state_->setStatusMessage("Layouts", "Saved: used at the next start");
}

void MainWindow::forgetSavedLayouts() {
    QSettings().remove(kSavedLayoutsKey);
    session_state_->setStatusMessage("Layouts", "Saved layouts removed: the defaults are used at the next start");
}

void MainWindow::restoreSavedLayouts() {
    const QByteArray stored = QSettings().value(kSavedLayoutsKey).toByteArray();
    if (stored.isEmpty()) return;
    const QJsonArray tabs = QJsonDocument::fromJson(stored).array();
    QStringList order;  // tab keys in the saved ribbon order
    for (const QJsonValue& value : tabs) {
        const QJsonObject tab = value.toObject();
        const QString kind = tab["kind"].toString();
        const QByteArray layout = QByteArray::fromBase64(tab["layout"].toString().toLatin1());
        QString key;
        if (kind == QLatin1String("inspect")) {
            key = QStringLiteral("inspect");
        } else if (kind == QLatin1String("workspace")) {
            // By name; an entry saved without one (an older version) only for
            // the workspaces whose index never changed (Home, Filter, Table, IDS).
            const QString name = kWorkspaceAliases.value(tab["name"].toString(), tab["name"].toString());
            const int workspace = name.isEmpty() ? tab["index"].toInt(-1) : kWorkspaceNames.indexOf(name);
            if (workspace < 0 || workspace >= workspace_ids_.size() || (name.isEmpty() && workspace > 3)) continue;
            key = workspace_ids_.at(workspace);
        } else if (kind == QLatin1String("user")) {
            key = addUserTab(tab["name"].toString(QStringLiteral("Tab")), false);
        } else {
            continue;
        }
        if (!layout.isEmpty()) {
            panel_manager_->setTabLayout(key, layout);
            if (!workspace_defaults_applied_.contains(key)) workspace_defaults_applied_.append(key);
        }
        order << key;
    }
    // Ribbon order, "+" kept last.
    for (int target = 0; target < order.size(); ++target) {
        const int from = ribbonIndexOf(order.at(target));
        if (from >= 0 && from != target) ribbon_tabs_->moveTab(from, target);
    }
    // The start-up tab is the first one: Home keeps its place in the ribbon
    // state, its saved layout replaces the defaults.
    panel_manager_->reloadCurrentTab();
    ribbon_tabs_->setCurrentIndex(ribbonIndexOf(workspace_ids_.at(0)));
}

// Default panels of each workspace (BonsaiViewer21, phase 1).
// Every workspace: Properties on the whole right, 3D view in the centre;
// Models, Spatial Tree, USpatial Tree and Trees share one tab group on the
// left, shown (Models in front) in IDS and BCF only. Home: Models alone on
// the left. Filter: Filters alone. Table: Trees and USpatial Tree on the
// top left, Tables on the bottom left. Diff (BonsaiViewer34): IfcDiff alone.
// Table, IDS and BCF: the Table / IDS / BCF panel on the whole bottom (the
// bottom corners belong to the bottom area, Qt's default). The panels left
// out stay in the Window menu, at their place in the group.
// GeometryRule and Clash Filter (BonsaiViewer09): the two rule panels split
// the left in equal halves, Properties over Rule on the right.
void MainWindow::applyWorkspaceDefaults(int index) {
    addDockWidget(Qt::LeftDockWidgetArea, models_panel_);
    tabifyDockWidget(models_panel_, spatial_panel_);
    tabifyDockWidget(spatial_panel_, unified_tree_panel_);
    tabifyDockWidget(spatial_panel_, tree_panels_.front());
    addDockWidget(Qt::RightDockWidgetArea, properties_panel_);

    QStringList visible{QStringLiteral("models"), QStringLiteral("spatial"),
                        QStringLiteral("unifiedtree"), QStringLiteral("trees"), QStringLiteral("properties")};
    // The two panels of a stack of a rule workspace, given equal heights.
    QList<QList<QDockWidget*>> halves; // stacks split 50/50
    if (index == 0) {
        visible = QStringList{QStringLiteral("models"), QStringLiteral("properties")};
    } else if (index == 1) {
        splitDockWidget(models_panel_, filters_panel_, Qt::Vertical);
        visible = QStringList{QStringLiteral("filters"), QStringLiteral("properties")};
    } else if (index == 2) {
        splitDockWidget(models_panel_, tables_panel_, Qt::Vertical);
        // BonsaiViewer35/36: the External Documents tree next to the Tables
        // panel (bottom left of the Table tab); the External Table grid docks
        // with the Table panel and is shown on Visualize.
        tabifyDockWidget(tables_panel_, ext_docs_panel_);
        tabifyDockWidget(table_panel_, ext_grid_panel_);
        visible = QStringList{QStringLiteral("trees"), QStringLiteral("unifiedtree"), QStringLiteral("tables"),
                              QStringLiteral("ext_docs"), QStringLiteral("sheets"), QStringLiteral("properties")};
    } else if (index == 3) {
        visible << QStringLiteral("ids");
    } else if (index == 4) {
        splitDockWidget(models_panel_, diff_panel_, Qt::Vertical);
        visible = QStringList{QStringLiteral("diff"), QStringLiteral("properties")};
    } else if (index == 5) {
        // BonsaiViewer09 GeometryRule: Rule Library over Rule Config on the
        // left, Properties over Rule on the right (branch IfcViewer_Clash).
        addDockWidget(Qt::LeftDockWidgetArea, rule_library_dock_);
        splitDockWidget(rule_library_dock_, rule_config_dock_, Qt::Vertical);
        splitDockWidget(properties_panel_, rule_dock_, Qt::Vertical);
        visible = QStringList{QStringLiteral("rule_library"), QStringLiteral("rule_config"),
                              QStringLiteral("properties"), QStringLiteral("rules")};
        halves = {{rule_library_dock_, rule_config_dock_}, {properties_panel_, rule_dock_}};
    } else if (index == 6) {
        // Clash Filter: its tools on the top, Result over Result Info on the
        // left, Properties over Rule.
        placeClashFilterTools();
        addDockWidget(Qt::LeftDockWidgetArea, result_dock_);
        splitDockWidget(result_dock_, result_info_dock_, Qt::Vertical);
        splitDockWidget(properties_panel_, rule_dock_, Qt::Vertical);
        visible = QStringList{QStringLiteral("results"), QStringLiteral("result_info"),
                              QStringLiteral("properties"), QStringLiteral("rules"), QStringLiteral("clash_filter_tools")};
        halves = {{result_dock_, result_info_dock_}};
    } else if (index == 7) {
        // The BCF panel docks on the right in the other workspaces: here at the bottom.
        addDockWidget(Qt::BottomDockWidgetArea, issues_panel_);
        visible << QStringLiteral("issues");
    } else if (index == 8) {
        // BonsaiViewer25 Dashboard: the Dashboards tree on the whole left, the
        // Dashboard View beside it, the 3D view (central) on the whole right.
        addDockWidget(Qt::LeftDockWidgetArea, dashboards_panel_);
        splitDockWidget(dashboards_panel_, dashboard_view_panel_, Qt::Horizontal);
        visible = QStringList{QStringLiteral("dashboards"), QStringLiteral("dashboard_view")};
    }
    for (const QString& id : panel_manager_->registeredPanels()) {
        panel_manager_->setPanelVisible(id, visible.contains(id));
    }
    if (index == 2) {
        tree_panels_.front()->raise();
    } else if (index != 8) {
        models_panel_->raise();
    }
    if (index == 8) {
        const int width = std::max(600, this->width());
        resizeDocks({dashboards_panel_, dashboard_view_panel_}, {260, width / 2}, Qt::Horizontal);
    }
    const int half = centralWidget()->height() / 2;
    for (const auto& stack : halves) resizeDocks(stack, {half, half}, Qt::Vertical);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if ((ids_view_ != nullptr && !ids_view_->editor()->confirmDiscard()) ||
        (clash_view_ != nullptr && !clash_view_->confirmDiscard()) ||
        (bcf_view_ != nullptr && !bcf_view_->confirmClose())) {
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}

void MainWindow::setupViewport() {
    // The central area holds the generic panel (added by setupRibbon) above
    // the 3D view. Not an overlay: the viewport is a native window.
    auto* area = new QWidget(this);
    viewport_area_layout_ = new QVBoxLayout(area);
    viewport_area_layout_->setContentsMargins(0, 0, 0, 0);
    viewport_area_layout_->setSpacing(0);
    viewport_widget_ = new modules::viewport::ViewportPanel(area);
    viewport_area_layout_->addWidget(viewport_widget_, 1);
    setCentralWidget(area);
}

void MainWindow::setupPanels() {
    models_panel_ = new modules::models::ModelsPanel(
        session_state_, viewport_widget_->viewport(), this);
    spatial_panel_ = new modules::spatial_hierarchy::SpatialHierarchyPanel(this);
    properties_panel_ = new modules::properties::PropertiesPanel(this);

    models_view_ = new modules::models::ModelsPanelView(
        models_panel_, session_state_, viewport_widget_->viewport(), this);
    spatial_view_ = new modules::spatial_hierarchy::SpatialHierarchyPanelView(
        spatial_panel_, session_state_, viewport_widget_->viewport(), this);

    layers_panel_ = new components::Panel("Layers", new modules::todo::TodoPanel("Layers", this), this);
    stored_views_panel_ = new components::Panel(
        "Stored Views", new modules::todo::TodoPanel("Stored Views", this), this);
    search_panel_ = new components::Panel(
        "Search and Query", new modules::todo::TodoPanel("Search and Query", this), this);
    filters_panel_ = new modules::filters::FiltersPanel(this);
    // BonsaiViewer50: the Mesure Plus panel (M1-M5 measurement functions).
    measurement_panel_ = new modules::measurement::MeasurementPanel(
        selection_service_, session_state_, viewport_widget_->viewport(), this);
    table_panel_ = new modules::table::TablePanel(this);
    text_digger_panel_ = new modules::text_digger::TextDiggerPanel(this);
    ids_panel_ = new components::Panel("IDS", nullptr, this);
    diff_panel_ = new components::Panel("IfcDiff", nullptr, this, false, true);
    tables_panel_ = new modules::table::TablesPanel(this);
    // BonsaiViewer35/36: the External Documents tree and the External Table grid.
    ext_docs_panel_ = new modules::external_documents::ExternalDocumentsPanel(this);
    ext_grid_panel_ = new modules::external_documents::ExternalGridPanel(this);
    // Stable object names: the saved layouts (QMainWindow::saveState /
    // restoreState) find the docks again by name, otherwise a restored
    // layout hides them (that is why the panel was missing on machines
    // with saved layouts, e.g. Windows).
    ext_docs_panel_->setObjectName(QStringLiteral("dock-ext_docs"));
    ext_grid_panel_->setObjectName(QStringLiteral("dock-ext_grid"));
    // BonsaiViewer25: their content comes in setupLoader.
    dashboards_panel_ = new components::Panel("Dashboards", nullptr, this);
    dashboard_view_panel_ = new components::Panel("Dashboard View", nullptr, this);
    audit_panel_ = new components::Panel("Audit", new modules::todo::TodoPanel("Audit", this), this);
    // BonsaiViewer09: the clash workspaces; their content comes in setupLoader.
    rule_dock_ = new components::Panel("Rule", nullptr, this);
    rule_library_dock_ = new components::Panel("Rule Library", nullptr, this);
    rule_config_dock_ = new components::Panel("Rule Config", nullptr, this);
    result_dock_ = new components::Panel("Result", nullptr, this);
    result_info_dock_ = new components::Panel("Result Info", nullptr, this);
    clash_filter_tools_dock_ = new components::Panel("Rule Result Tools", nullptr, this);
    // Its former object name: the saved layouts find it again (QMainWindow::restoreState).
    clash_filter_tools_dock_->setObjectName(QStringLiteral("Clash Filter Tools"));
    // BonsaiViewer10: the BCF panel takes the place of the former Issues panel.
    issues_panel_ = new modules::bcf::BcfPanel(this);
    class_tree_widget_ = new QTreeWidget(this);
    class_tree_panel_ = new components::Panel("Ifc Tree", class_tree_widget_, this);

    addDockWidget(Qt::LeftDockWidgetArea, models_panel_);
    addDockWidget(Qt::LeftDockWidgetArea, spatial_panel_);
    splitDockWidget(models_panel_, spatial_panel_, Qt::Vertical);
    // TI12: the Ifc Class Tree is tabbed with the Spatial Hierarchy, shown at start-up.
    addDockWidget(Qt::LeftDockWidgetArea, class_tree_panel_);
    tabifyDockWidget(spatial_panel_, class_tree_panel_);
    // BonsaiViewer13: the Unified Tree, an extra tab beside the classic trees.
    unified_tree_panel_ = new modules::unified_tree::UnifiedTreePanel(this);
    addDockWidget(Qt::LeftDockWidgetArea, unified_tree_panel_);
    tabifyDockWidget(spatial_panel_, unified_tree_panel_);
    // BonsaiViewer32: the Trees panel (Tree Explorer), one more tab of the tree group.
    tree_panels_.append(new modules::tree_explorer::TreeExplorerPanel(QStringLiteral("Trees"), this));
    addDockWidget(Qt::LeftDockWidgetArea, tree_panels_.front());
    tabifyDockWidget(spatial_panel_, tree_panels_.front());
    spatial_panel_->raise();

    addDockWidget(Qt::RightDockWidgetArea, properties_panel_);
    addDockWidget(Qt::RightDockWidgetArea, layers_panel_);
    addDockWidget(Qt::RightDockWidgetArea, stored_views_panel_);
    addDockWidget(Qt::RightDockWidgetArea, search_panel_);
    addDockWidget(Qt::RightDockWidgetArea, measurement_panel_);
    addDockWidget(Qt::RightDockWidgetArea, audit_panel_);
    addDockWidget(Qt::RightDockWidgetArea, rule_dock_);
    addDockWidget(Qt::LeftDockWidgetArea, rule_library_dock_);
    addDockWidget(Qt::LeftDockWidgetArea, rule_config_dock_);
    addDockWidget(Qt::LeftDockWidgetArea, result_dock_);
    addDockWidget(Qt::LeftDockWidgetArea, result_info_dock_);
    addDockWidget(Qt::TopDockWidgetArea, clash_filter_tools_dock_);
    addDockWidget(Qt::RightDockWidgetArea, issues_panel_);
    addDockWidget(Qt::BottomDockWidgetArea, table_panel_);
    // BonsaiViewer16: the Ifc Text Digger, in the bottom tabs with the Table.
    addDockWidget(Qt::BottomDockWidgetArea, text_digger_panel_);
    tabifyDockWidget(table_panel_, text_digger_panel_);
    // BonsaiViewer24: the IDS panel, in the same bottom tabs.
    addDockWidget(Qt::BottomDockWidgetArea, ids_panel_);
    tabifyDockWidget(text_digger_panel_, ids_panel_);
    // BonsaiViewer34: the IfcDiff panel, on the left (Diff workspace only).
    addDockWidget(Qt::LeftDockWidgetArea, diff_panel_);
    // Tables: on the left, tabbed with Models, and shown at start-up.
    addDockWidget(Qt::LeftDockWidgetArea, tables_panel_);
    tabifyDockWidget(models_panel_, tables_panel_);
    // BonsaiViewer35/36: the External Documents tree, next to the Tables
    // panel (bottom left of the Table tab); the External Table grid docks at
    // the bottom, tabbed with the Table panel, hidden until a Visualize.
    addDockWidget(Qt::LeftDockWidgetArea, ext_docs_panel_);
    tabifyDockWidget(tables_panel_, ext_docs_panel_);
    addDockWidget(Qt::BottomDockWidgetArea, ext_grid_panel_);
    tabifyDockWidget(table_panel_, ext_grid_panel_);
    ext_docs_panel_->hide();
    ext_grid_panel_->hide();
    // BonsaiViewer25: the Dashboards and the Dashboard View (Dashboard workspace).
    addDockWidget(Qt::LeftDockWidgetArea, dashboards_panel_);
    addDockWidget(Qt::LeftDockWidgetArea, dashboard_view_panel_);

    tabifyDockWidget(properties_panel_, layers_panel_);
    tabifyDockWidget(layers_panel_, stored_views_panel_);
    tabifyDockWidget(stored_views_panel_, search_panel_);
    tabifyDockWidget(search_panel_, filters_panel_);
    tabifyDockWidget(filters_panel_, measurement_panel_);
    tabifyDockWidget(measurement_panel_, audit_panel_);
    tabifyDockWidget(audit_panel_, issues_panel_);
    properties_panel_->raise();

    layers_panel_->hide();
    stored_views_panel_->hide();
    search_panel_->hide();
    filters_panel_->hide();
    measurement_panel_->raise();
    table_panel_->hide();
    text_digger_panel_->hide();
    ids_panel_->hide();
    diff_panel_->hide();
    dashboards_panel_->hide();
    dashboard_view_panel_->hide();
    tables_panel_->raise();
    audit_panel_->hide();
    for (QDockWidget* dock : {static_cast<QDockWidget*>(rule_dock_), static_cast<QDockWidget*>(rule_library_dock_),
                              static_cast<QDockWidget*>(rule_config_dock_), static_cast<QDockWidget*>(result_dock_),
                              static_cast<QDockWidget*>(result_info_dock_),
                              static_cast<QDockWidget*>(clash_filter_tools_dock_)}) {
        dock->hide();
    }
    issues_panel_->hide();

    resizeDocks({models_panel_, properties_panel_}, {290, 330}, Qt::Horizontal);
    resizeDocks({models_panel_, spatial_panel_}, {280, 240}, Qt::Vertical);
}

void MainWindow::setupStatus() {
    status_mode_label_ = new QLabel("Ready", this);
    status_selection_label_ = new QLabel("No selection", this);
    status_perf_label_ = new QLabel(this);
    status_memory_label_ = new QLabel(this);
    status_memory_label_->setVisible(false);
    status_memory_label_->setToolTip(
        "The geometry in view needs more GPU memory than is available, so the "
        "viewer keeps the largest on-screen parts resident and streams the rest "
        "as you move. Right-click a model in the Models panel and choose "
        "\"Unload Model\" to free its GPU memory for the others.");
    status_progress_bar_ = new QProgressBar(this);
    status_perf_label_->setVisible(AppSettings::instance().showStats());
    status_progress_bar_->setMaximumWidth(200);
    status_progress_bar_->setVisible(false);

    statusBar()->setSizeGripEnabled(false);
    statusBar()->addWidget(status_mode_label_);
    statusBar()->addWidget(status_selection_label_, 1);
    statusBar()->addPermanentWidget(status_memory_label_);
    statusBar()->addPermanentWidget(status_perf_label_);
    statusBar()->addPermanentWidget(status_progress_bar_);

    connect(&AppSettings::instance(), &AppSettings::showStatsChanged, this, [this](bool show) {
        status_perf_label_->setVisible(show);
        if (!show) status_perf_label_->clear();
    });

    // Nav mouse preset. The WGPU_NAV_PRESET env var is a dev override applied at
    // ViewportWindow construction; otherwise apply the persisted Settings choice
    // here, and re-apply live whenever the user changes it in the dialog.
    if (!std::getenv("WGPU_NAV_PRESET")) {
        if (auto* vp = viewport_widget_->viewport())
            vp->applyNavPreset(AppSettings::navPresetName(AppSettings::instance().navPreset()));
    }
    connect(&AppSettings::instance(), &AppSettings::navPresetChanged, this,
            [this](AppSettings::NavPreset preset) {
                if (auto* vp = viewport_widget_->viewport())
                    vp->applyNavPreset(AppSettings::navPresetName(preset));
            });

    // Backface culling: apply the persisted choice and re-apply live on change.
    if (auto* vp = viewport_widget_->viewport())
        vp->setBackfaceCulling(AppSettings::instance().backfaceCulling());
    connect(&AppSettings::instance(), &AppSettings::backfaceCullingChanged, this,
            [this](bool enabled) {
                if (auto* vp = viewport_widget_->viewport())
                    vp->setBackfaceCulling(enabled);
            });

    connect(session_state_, &bonsaiviewer::SessionState::statusMessageChanged,
            this, [this](const QString& mode, const QString& detail) {
        status_mode_label_->setText(mode);
        status_selection_label_->setText(detail);
    });
    connect(session_state_, &bonsaiviewer::SessionState::progressBegan, this, [this](const QString&) {
        // Start in indeterminate mode (spinning bar). The first concrete
        // setProgress(...) call below switches it to a determinate 0-100 bar.
        status_progress_bar_->setRange(0, 0);
        status_progress_bar_->setVisible(true);
    });
    connect(session_state_, &bonsaiviewer::SessionState::progressChanged, this, [this](int percent) {
        if (status_progress_bar_->maximum() == 0) status_progress_bar_->setRange(0, 100);
        status_progress_bar_->setValue(percent);
    });
    connect(session_state_, &bonsaiviewer::SessionState::progressEnded, this, [this]() {
        status_progress_bar_->setVisible(false);
    });
    session_state_->setStatusMessage("Ready", "No selection");
}

void MainWindow::setupLoader() {
    session_state_->createLoader(viewport_widget_->viewport());

    // TI00 phase 1 services. B01/B02/B03 drive the viewport and the
    // element registry; B05's index is (re)built as each model's geometry
    // becomes ready, and the category filter re-applies there too so a
    // freshly loaded model cannot resurrect a disabled category.
    selection_service_ = new bonsaiviewer::services::SelectionService(
        *session_state_, *viewport_widget_->viewport(), this);
    measurement_panel_->setSelectionService(selection_service_);
    connect(measurement_panel_, &modules::measurement::MeasurementPanel::openSettingsRequested,
            this, [this]() { modules::models::commands::openSettings(*session_state_, *this); });
    category_filter_ = new bonsaiviewer::services::CategoryOverrideFilter(
        *session_state_, *viewport_widget_->viewport(), this);
    active_view_ = new bonsaiviewer::services::ActiveView(
        *session_state_, *viewport_widget_->viewport(), *category_filter_);
    measurement_panel_->setActiveView(active_view_);
    property_index_ = new bonsaiviewer::services::PropertyIndex(
        *session_state_->elementRegistry(), this);
    connect(session_state_, &bonsaiviewer::SessionState::modelGeometryReady, this,
            [this](uint32_t session_model_id) {
                property_index_->indexModel(session_model_id);
                category_filter_->applyToViewport();
            });
    connect(session_state_, &bonsaiviewer::SessionState::federationChanged, this,
            [this]() { category_filter_->applyToViewport(); });

    // TI02 display-function services: B05's read path, B04 colour /
    // opacity, B10 fit view / perpendicular framing, B09 picking and B11
    // section toggles. All the display mutations below route through them.
    data_access_ = new bonsaiviewer::services::IfcDataAccess(
        *session_state_->elementRegistry());
    appearance_service_ = new bonsaiviewer::services::AppearanceService(
        *session_state_, *viewport_widget_->viewport(), this);
    // BonsaiViewer02 / 29: the Models panel's Colour, Isolate and Select Model
    // actions need these services; they exist only from this point on.
    if (models_view_ != nullptr) {
        models_view_->setAppearanceService(appearance_service_);
        models_view_->setModelServices(active_view_, selection_service_);
    }
    camera_service_ = new bonsaiviewer::services::CameraService(
        *session_state_, *viewport_widget_->viewport(), this);
    picking_service_ = new bonsaiviewer::services::PickingService(
        *viewport_widget_->viewport(), this);
    section_manager_ = new bonsaiviewer::services::SectionPlaneManager(
        *viewport_widget_->viewport(), this);
    // TI03: the search path — B07 (the -box scope), B06 (prefix grammar
    // evaluated against B05) and B08 (isolate / -add / -rm).
    entity_set_store_ = new bonsaiviewer::services::EntitySetStore(*session_state_, this);
    query_engine_ = new bonsaiviewer::services::QueryEngine(
        *session_state_, *property_index_, *data_access_);
    query_engine_->setActiveView(active_view_);
    query_engine_->setEntitySetStore(entity_set_store_);
    action_pipeline_ = new bonsaiviewer::services::ActionPipeline(
        *active_view_, *appearance_service_, *data_access_);
    // TI06 filter rules: the IfcTester IDS bridge, the persisted filter
    // tree (loads filters.json through B14) and the layer-semantics runner.
    ids_bridge_ = new bonsaiviewer::services::IdsBridge(this);
    // The IDS engine reads the files the viewer already has open.
    ids_bridge_->setFileProvider([this](const QString& ifc_path) -> ifcopenshell::file* {
        auto* loader = session_state_->loader();
        if (loader == nullptr) return nullptr;
        for (uint32_t session_model_id : session_state_->sessionModelIds()) {
            if (loader->filePath(session_model_id) == ifc_path) return loader->ifcFile(session_model_id);
        }
        return nullptr;
    });
    filter_store_ = new bonsaiviewer::services::FilterStore(this);
    filter_runner_ = new bonsaiviewer::services::FilterRunner(
        *session_state_, *ids_bridge_, *action_pipeline_, *entity_set_store_, this);
    // BonsaiViewer27: CTRL+Z. The display services record their state before
    // each user action; the filter runner suspends recording while it runs.
    undo_stack_ = new bonsaiviewer::services::UndoStack(*active_view_, *appearance_service_);
    active_view_->setUndoStack(undo_stack_);
    appearance_service_->setUndoStack(undo_stack_);
    filter_runner_->setUndoStack(undo_stack_);
    connect(session_state_, &bonsaiviewer::SessionState::projectReset, this,
            [this]() { undo_stack_->clear(); });
    filters_view_ = new modules::filters::FiltersPanelView(
        filters_panel_, *session_state_, *filter_store_, *filter_runner_, *ids_bridge_, this);
    filters_view_->setActionPipeline(action_pipeline_);
    // BonsaiViewer10: the BCF panel, and the bridge between viewpoints and the viewer.
    auto* bcf_viewpoints = new bonsaiviewer::services::BcfViewpoints(
        *session_state_, *viewport_widget_->viewport(), *selection_service_, *active_view_, *appearance_service_,
        *category_filter_, this);
    bcf_view_ = new modules::bcf::BcfView(static_cast<modules::bcf::BcfPanel*>(issues_panel_), *bcf_viewpoints, this);
    // BonsaiViewer50: the Mesure panel can create a BCF topic from a measure or a group.
    measurement_panel_->setBcfView(bcf_view_);
    // BonsaiViewer06 Activate: the colours of the activated filters, forced,
    // applied by a runner of their own so they never touch the view.
    auto* forced_runner = new bonsaiviewer::services::FilterRunner(
        *session_state_, *ids_bridge_, *action_pipeline_, *entity_set_store_, this,
        bonsaiviewer::services::FilterRunner::Mode::Forced);
    auto* active_filters = new bonsaiviewer::services::ActiveFilters(
        *session_state_, *filter_store_, *forced_runner, *action_pipeline_, this);
    connect(active_filters, &bonsaiviewer::services::ActiveFilters::applied, this,
            [this](const QString& summary) { session_state_->setStatusMessage("Filters", summary); });
    // TI07 table: the property catalog of all the loaded models (BonsaiViewer26)
    // and the table panel, evaluated through the same IDS bridge.
    property_catalog_ = new bonsaiviewer::services::PropertyCatalog(*session_state_, *data_access_, this);
    // TI07 phase 2: the saved tables (one JSON document) and their Tables panel.
    table_store_ = new modules::table::TableStore(this);
    table_view_ = new modules::table::TablePanelView(
        table_panel_, *session_state_, *ids_bridge_, *data_access_, *property_catalog_,
        *selection_service_, *action_pipeline_, *table_store_, *appearance_service_, *entity_set_store_, this);
    // BonsaiViewer50 — Mesure Plus columns in the tables: recompute each
    // measure from the 3D geometry of the row's element.
    table_view_->setMeasureProvider(
        [viewport = viewport_widget_->viewport(), registry = session_state_->elementRegistry()]
        (std::uint32_t object_id, const QString& measure_id, QString* unit) -> double {
            if (!viewport || !registry) return 0.0;
            auto r = modules::measurement::runMeasureById(*viewport, *registry, object_id, measure_id);
            if (unit) *unit = r.unit;
            return r.value;
        });
    tables_view_ = new modules::table::TablesView(tables_panel_, *table_store_, this);
    // BonsaiViewer35/36: the External Documents tree (tables joined to the
    // models, 2D plans as 3D-view backgrounds), persisted with the project.
    ext_docs_view_ = new modules::external_documents::ExternalDocumentsView(
        *session_state_, *viewport_widget_->viewport(), *data_access_, *selection_service_,
        *active_view_, *undo_stack_, *property_catalog_, ext_docs_panel_, ext_grid_panel_, this);
    // BonsaiViewer25: the Chart Viewer, evaluated through the same IDS bridge.
    dashboard_store_ = new modules::dashboard::DashboardStore(this);
    chart_evaluator_ = new modules::dashboard::ChartEvaluator(*session_state_, *ids_bridge_, *data_access_,
                                                              *entity_set_store_, this);
    dashboards_view_ = new modules::dashboard::DashboardsView(dashboards_panel_, *session_state_, *dashboard_store_,
                                                              *ids_bridge_, *property_catalog_, this);
    dashboard_view_ = new modules::dashboard::DashboardView(
        dashboard_view_panel_,
        modules::dashboard::DashboardView::Services{*session_state_, *dashboard_store_, *chart_evaluator_,
                                                    *dashboards_view_, *selection_service_, *action_pipeline_,
                                                    *appearance_service_},
        this);
    connect(dashboards_view_, &modules::dashboard::DashboardsView::showDashboardRequested, dashboard_view_,
            [this](const QString& id) { dashboard_view_->showDashboard(id); });
    connect(dashboards_view_, &modules::dashboard::DashboardsView::showChartRequested, dashboard_view_,
            [this](const QString& id) { dashboard_view_->showChart(id); });
    connect(dashboards_view_, &modules::dashboard::DashboardsView::refreshRequested, dashboard_view_,
            [this]() { dashboard_view_->refresh(); });
    // B06 Automatic Color: the values, counts and colours in a temporary table,
    // as "Colour by property" does in the Properties panel.
    connect(filter_runner_, &bonsaiviewer::services::FilterRunner::autoColoured, this,
            [this](const QString& pset, const QString& property, const QString& relation,
                   const std::vector<std::uint32_t>& ids,
                   const std::unordered_map<std::uint32_t, QColor>& colours) {
                // The grouping column: the property, or the relation (level, material...).
                modules::table::TableColumn value_column;
                value_column.kind = relation.isEmpty() ? modules::table::TableColumn::Kind::Property
                                                       : modules::table::TableColumn::Kind::Relation;
                value_column.pset = pset;
                value_column.property = relation.isEmpty() ? property : relation;
                if (!relation.isEmpty()) value_column.title = bonsaiviewer::services::relations::label(relation);
                value_column.group_key = true;
                modules::table::TableColumn count_column;
                count_column.kind = modules::table::TableColumn::Kind::Count;
                modules::table::TableColumn color_column;
                color_column.kind = modules::table::TableColumn::Kind::Color;
                table_view_->showTemporaryTable(QString("Colour by %1").arg(value_column.displayTitle()),
                                                {value_column, count_column, color_column}, ids, colours);
                // The Table panel is hidden in the Filter workspace: show it.
                panel_manager_->setPanelVisible(QStringLiteral("sheets"), true);
                table_panel_->raise();
            });
    // TI14: Select By Property, the right-click functions of the Properties panel.
    // Built here, once the services it uses exist; "Colour by property" shows its table here.
    properties_view_ = new modules::properties::PropertiesPanelView(
        properties_panel_, session_state_, *data_access_, *action_pipeline_, *selection_service_,
        *entity_set_store_, this);
    properties_view_->setTableView(table_view_);
    // BonsaiViewer24 "Color Properties": the IDS checks shown in the Properties panel.
    ids_property_checks_ = new bonsaiviewer::services::IdsPropertyChecks(this);
    properties_view_->setIdsChecks(ids_property_checks_);
    // BonsaiViewer16: the Ifc Text Digger reads the selection and the IFC text files.
    text_digger_view_ = new modules::text_digger::TextDiggerView(
        text_digger_panel_, *session_state_, *selection_service_, this);
    // BonsaiViewer24: the IDS panel, run on the C++ IDS engine.
    ids_view_ = new modules::ids::IdsPanelView(ids_panel_, *session_state_, *ids_bridge_, *action_pipeline_,
                                               *appearance_service_, this);
    ids_view_->setPropertyChecks(ids_property_checks_);
    // BonsaiViewer34: the IfcDiff panel; its property changes colour the Properties panel.
    diff_marks_ = new bonsaiviewer::services::ifcdiff::DiffMarks(this);
    properties_view_->setDiffMarks(diff_marks_);
    diff_view_ = new modules::diff::DiffPanelView(diff_panel_, *session_state_, *selection_service_, *action_pipeline_,
                                                  *appearance_service_, *undo_stack_, *property_catalog_,
                                                  *diff_marks_, this);
    // BonsaiViewer09 (TI09): the IfcClash_Plus rules, run on the C++ engine;
    // their results per object feed the Clash section of the Properties panel.
    clash_index_ = new bonsaiviewer::services::clash::ObjectClashIndex(this);
    properties_view_->setClashIndex(clash_index_);
    clash_view_ = new modules::rule::ClashView(
        modules::rule::ClashView::Services{*session_state_, *viewport_widget_->viewport(), *selection_service_,
                                           *action_pipeline_, *active_view_, *appearance_service_, *undo_stack_,
                                           *ids_bridge_, *clash_index_},
        this, this);
    clash_view_->setBcf(bcf_view_);
    rule_dock_->addBodyWidget(clash_view_->rulePanel());
    rule_library_dock_->addBodyWidget(clash_view_->libraryPanel());
    rule_config_dock_->addBodyWidget(clash_view_->configPanel());
    result_dock_->addBodyWidget(clash_view_->resultPanel());
    result_info_dock_->addBodyWidget(clash_view_->resultInfoPanel());
    clash_filter_tools_dock_->addBodyWidget(clash_view_->clashFilterRibbon());
    // On the top or the bottom: one row, as the band; on a side or floating:
    // the groups wrap on several rows.
    const auto wrapClashFilterTools = [this]() {
        auto* frame = dynamic_cast<components::FlowFrame*>(clash_view_->clashFilterRibbon());
        if (frame == nullptr) return;
        const Qt::DockWidgetArea area = dockWidgetArea(clash_filter_tools_dock_);
        const bool band = !clash_filter_tools_dock_->isFloating() &&
                          (area == Qt::TopDockWidgetArea || area == Qt::BottomDockWidgetArea);
        frame->setWrapping(!band);
        if (!band) return;
        // As high as one row, once the layout has followed (the next turn of the event loop).
        QTimer::singleShot(0, this, [this]() {
            resizeDocks({clash_filter_tools_dock_}, {clash_filter_tools_dock_->minimumSizeHint().height()}, Qt::Vertical);
        });
    };
    connect(clash_filter_tools_dock_, &QDockWidget::dockLocationChanged, this, wrapClashFilterTools);
    connect(clash_filter_tools_dock_, &QDockWidget::topLevelChanged, this, wrapClashFilterTools);
    wrapClashFilterTools();
    connect(clash_view_, &modules::rule::ClashView::showResultsRequested, this, [this]() {
        if (workspace_ids_.size() <= 6) return;
        const int index = ribbonIndexOf(workspace_ids_.at(6));
        if (index >= 0) ribbon_tabs_->setCurrentIndex(index);
    });
    // TI12: the Ifc Class Tree (B12 tree over the open models' IFC classes).
    auto* class_tree_data = new modules::class_tree::ClassTreeDataSource(
        *session_state_, *selection_service_, *action_pipeline_, this);
    auto* class_tree = new bonsaiviewer::services::tree::TreePanelWidget(class_tree_widget_, class_tree_data, this);
    class_tree->refresh();
    // Several nodes at once (Ctrl / Shift); the viewport selection follows the tree selection.
    class_tree_widget_->setSelectionMode(QAbstractItemView::ExtendedSelection);
    connect(class_tree_widget_, &QTreeWidget::itemSelectionChanged, class_tree_data, [this, class_tree_data]() {
        QStringList keys;
        for (QTreeWidgetItem* item : class_tree_widget_->selectedItems()) {
            keys << item->data(0, Qt::UserRole).toString();
        }
        class_tree_data->onSelectionChanged(keys);
    });
    // BonsaiViewer13: the Unified Tree view (Settings, Run, interactions).
    unified_tree_view_ = new modules::unified_tree::UnifiedTreeView(
        unified_tree_panel_, *session_state_, *viewport_widget_->viewport(),
        *selection_service_, *action_pipeline_, this);
    attachTreeExplorer(tree_panels_.front());
    // BonsaiViewer43: the SVG plans of the unified storeys, generated by
    // IfcConvert and added to the External Documents tree.
    auto* svg_plans = new modules::svg_plans::GenerationController(
        *session_state_, *viewport_widget_->viewport(), *data_access_, *ids_bridge_, *unified_tree_view_, *ext_docs_view_, this,
        this);
    connect(ext_docs_view_, &modules::external_documents::ExternalDocumentsView::generateSvgRequested, svg_plans,
            &modules::svg_plans::GenerationController::generate);
    connect(tables_view_, &modules::table::TablesView::openRequested,
            table_view_, &modules::table::TablePanelView::openTable);
    connect(tables_view_, &modules::table::TablesView::newTableRequested,
            table_view_, &modules::table::TablePanelView::newTable);
    // Perpendicular View (right click) and the section gizmo right-click
    // delete menu are viewport-level interactions owned by the shell.
    viewport_widget_->viewport()->installEventFilter(this);
    // BonsaiViewer31: the fly keys of the 3D view come from ShortcutStore.
    // (not window shortcuts: the 3D view reads them in fly mode).
    auto apply_fly_keys = [this]() {
        const auto& store = bonsaiviewer::services::ShortcutStore::instance();
        auto key = [&store](const char* id, int fallback) {
            const QKeySequence sequence = store.sequence(QString::fromLatin1(id));
            return sequence.isEmpty() ? fallback : int(sequence[0].key());
        };
        ViewportWindow::FlyKeys keys;
        keys.forward = key("fly.forward", 0);
        keys.back = key("fly.back", 0);
        keys.left = key("fly.left", 0);
        keys.right = key("fly.right", 0);
        keys.turn_left = key("fly.turn_left", 0);
        keys.turn_right = key("fly.turn_right", 0);
        keys.up = key("fly.up", 0);
        keys.down = key("fly.down", 0);
        viewport_widget_->viewport()->setFlyKeys(keys);
    };
    apply_fly_keys();
    connect(&bonsaiviewer::services::ShortcutStore::instance(),
            &bonsaiviewer::services::ShortcutStore::changed, this, apply_fly_keys);

    viewport_view_ = new modules::viewport::ViewportView(
        session_state_, viewport_widget_->viewport(), this);

    // BonsaiViewer22: IFC files and folders dropped on the Models panel.
    easy_load_view_ = new modules::easy_load::EasyLoadView(
        *session_state_, *viewport_widget_->viewport(), this, this);
    models_panel_->setFilesDropHandler([this](const QList<QUrl>& urls) {
        easy_load_view_->handleDrop(urls);
    });

    // Load errors surface through SessionState as a session-level signal; the
    // status text + progress are already cleared there, we only show the modal.
    connect(session_state_, &bonsaiviewer::SessionState::loadError, this,
            [this](const QString& message) {
        QMessageBox::warning(this, "Bonsai Viewer", message);
    });

    connect(viewport_widget_->viewport(), &ViewportWindow::frameStatsUpdated, this,
            [this](const ViewportWindow::FrameStats& stats) {
        const double mb = 1.0 / (1024.0 * 1024.0);

        // Missing chunks are normal for a moment after every camera move
        // while streaming catches up; only a shortfall that persists means
        // the view does not fit, and only that is worth telling the user.
        constexpr qint64 kShortfallNoticeMs = 3000;
        if (stats.chunks_wanted_missing == 0) {
            memory_shortfall_since_.invalidate();
            status_memory_label_->setVisible(false);
        } else {
            if (!memory_shortfall_since_.isValid()) memory_shortfall_since_.start();
            if (memory_shortfall_since_.elapsed() >= kShortfallNoticeMs) {
                status_memory_label_->setText(
                    QString("GPU memory full: %1 of %2 visible chunks (%3 MB) not loaded")
                        .arg(stats.chunks_wanted_missing)
                        .arg(stats.chunks_wanted)
                        .arg(double(stats.wanted_missing_bytes) * mb, 0, 'f', 0));
                status_memory_label_->setVisible(true);
            }
        }

        if (!status_perf_label_->isVisible()) return;
        QString text =
            QString("%1 fps | %2 ms | %3/%4 obj | %5/%6 tri | %7 draws | VRAM %8/%9 MB")
                .arg(stats.fps, 0, 'f', 1)
                .arg(stats.frame_time_ms, 0, 'f', 1)
                .arg(stats.visible_objects)
                .arg(stats.total_objects)
                .arg(stats.visible_triangles)
                .arg(stats.total_triangles)
                .arg(stats.gl_draw_calls)
                .arg(double(stats.vram_used_bytes) * mb, 0, 'f', 0)
                .arg(double(stats.vram_capacity_bytes) * mb, 0, 'f', 0);
        // The budget is where the pool may grow to; the pool can also sit
        // a sub-buffer above it (a release would undershoot). Show it
        // only when it tells the user something capacity does not.
        if (stats.vram_budget_bytes > 0
            && stats.vram_budget_bytes != stats.vram_capacity_bytes) {
            text += QString(" (budget %1)")
                .arg(double(stats.vram_budget_bytes) * mb, 0, 'f', 0);
        }
        // Device total is only known when a driver backend answered.
        if (stats.device_vram_total_bytes > 0) {
            text += QString(" | Device %1/%2 MB")
                .arg(double(stats.device_vram_used_bytes) * mb, 0, 'f', 0)
                .arg(double(stats.device_vram_total_bytes) * mb, 0, 'f', 0);
        }
        if (stats.chunks_wanted_missing > 0) {
            text += QString(" | %1/%2 chunks waiting")
                .arg(stats.chunks_wanted_missing)
                .arg(stats.chunks_wanted);
        }
        status_perf_label_->setText(text);
    });
    connect(viewport_widget_->viewport(), &ViewportWindow::objectPicked,
            this, [this](uint32_t object_id) {
        selection_service_->onViewportPicked(object_id);
    });
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    const bool is_viewport = watched == viewport_widget_->viewport();
    if (is_viewport && event->type() == QEvent::MouseButtonPress) {
        auto* mouse = static_cast<QMouseEvent*>(event);
        if (mouse->button() == Qt::LeftButton && perpendicular_mode_) {
            // TI02 Perpendicular View: the first left click retrieves
            // the surface normal, frames the view against it, and the
            // tool deactivates — cursor restored.
            const float dpr = viewport_widget_->viewport()->dpr();
            const int x_px = int(mouse->position().x() * dpr);
            const int y_px = int(mouse->position().y() * dpr);
            std::uint32_t object_id = 0;
            Eigen::Vector3f world_pos, world_normal;
            if (viewport_widget_->viewport()->pickSurfaceAt(
                    x_px, y_px, object_id, world_pos, world_normal)) {
                camera_service_->framePerpendicular(world_normal);
            }
            perpendicular_mode_ = false;
            viewport_widget_->viewport()->unsetCursor();
            return true;
        }
        if (mouse->button() == Qt::RightButton) {
            // TI02: right-click a plane gizmo → "Delete plane" (B15). Works
            // with or without the section tool armed — the tool one-shots
            // off after a plane was created; only a hit on a gizmo claims
            // the click, orbit elsewhere is untouched.
            const int hit = viewport_widget_->viewport()->hitTestSectionGizmo(
                int(mouse->position().x()), int(mouse->position().y()));
            if (hit >= 0) {
                bonsaiviewer::services::ContextMenuBuilder menu;
                menu.addItem({QStringLiteral("delete-plane"),
                              QStringLiteral("Delete plane"),
                              {},
                              {},
                              [this, hit]() {
                                  section_manager_->removePlaneAt(hit);
                              }});
                menu.exec(mouse->globalPosition().toPoint(), this);
                return true;
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::setupMenuBar() {
    // TI01: the docks are already created by setupPanels; B13 adopts them
    // so the Window menu toggles the same widgets the Panels ribbon
    // toggles. The menu bar itself needs category_filter_ from
    // setupLoader, hence this runs after it.
    panel_manager_ = new bonsaiviewer::services::PanelManager(this, this);
    panel_manager_->adoptPanel(QStringLiteral("models"),
                               QStringLiteral("Models"), models_panel_, QStringLiteral("Trees"));
    panel_manager_->adoptPanel(QStringLiteral("spatial"),
                               QStringLiteral("Spatial Tree"), spatial_panel_, QStringLiteral("Trees"));
    panel_manager_->adoptPanel(QStringLiteral("classtree"),
                               QStringLiteral("Ifc Tree"), class_tree_panel_, QStringLiteral("Trees"));
    panel_manager_->adoptPanel(QStringLiteral("unifiedtree"),
                               QStringLiteral("USpatial Tree"), unified_tree_panel_, QStringLiteral("Trees"));
    panel_manager_->adoptPanel(QStringLiteral("trees"),
                               QStringLiteral("Trees"), tree_panels_.front(), QStringLiteral("Trees"));
    panel_manager_->adoptPanel(QStringLiteral("layers"),
                               QStringLiteral("Layers"), layers_panel_, QStringLiteral("Trees"));
    panel_manager_->adoptPanel(QStringLiteral("properties"),
                               QStringLiteral("Properties"), properties_panel_, QStringLiteral("Properties"));
    panel_manager_->adoptPanel(QStringLiteral("views"),
                               QStringLiteral("Views"), stored_views_panel_, QStringLiteral("Properties"));
    panel_manager_->adoptPanel(QStringLiteral("search"),
                               QStringLiteral("Search"), search_panel_, QStringLiteral("Properties"));
    panel_manager_->adoptPanel(QStringLiteral("filters"),
                               QStringLiteral("Filters"), filters_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("measurement"),
                               QStringLiteral("Mesure"), measurement_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("sheets"),
                               QStringLiteral("Table"), table_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("text_digger"),
                               QStringLiteral("Ifc Text Digger"), text_digger_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("ids"),
                               QStringLiteral("IDS"), ids_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("diff"),
                               QStringLiteral("IfcDiff"), diff_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("tables"),
                               QStringLiteral("Tables"), tables_panel_, QStringLiteral("Analyze"));
    // BonsaiViewer35/36: registered like the other docks, so they appear in
    // the Window menu and the workspace defaults show / hide them (an
    // unregistered dock is left out of applyWorkspaceDefaults and hidden by
    // any restored layout).
    panel_manager_->adoptPanel(QStringLiteral("ext_docs"),
                               QStringLiteral("External Documents"), ext_docs_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("ext_grid"),
                               QStringLiteral("External Table"), ext_grid_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("audit"),
                               QStringLiteral("Audit"), audit_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("rules"),
                               QStringLiteral("Rule"), rule_dock_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("rule_library"),
                               QStringLiteral("Rule Library"), rule_library_dock_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("rule_config"),
                               QStringLiteral("Rule Config"), rule_config_dock_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("results"),
                               QStringLiteral("Result"), result_dock_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("result_info"),
                               QStringLiteral("Result Info"), result_info_dock_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("clash_filter_tools"),
                               QStringLiteral("Rule Result Tools"), clash_filter_tools_dock_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("issues"),
                               QStringLiteral("BCF"), issues_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("dashboards"),
                               QStringLiteral("Dashboards"), dashboards_panel_, QStringLiteral("Analyze"));
    panel_manager_->adoptPanel(QStringLiteral("dashboard_view"),
                               QStringLiteral("Dashboard View"), dashboard_view_panel_, QStringLiteral("Analyze"));

    menu_bar_ = new modules::menubar::MenuBar(
        this, session_state_, viewport_widget_->viewport(),
        category_filter_, panel_manager_, this);
    menu_bar_->setOpenRecentPopulator(
        [this](QMenu* menu) { populateRecentMenu(menu); });
    // BonsaiViewer34: Window > Diff switches to the Diff workspace.
    menu_bar_->setWindowMenuExtras([this](QMenu* menu) {
        menu->addSeparator();
        menu->addAction(QStringLiteral("New Tree Panel"), this, [this]() { addTreePanel(); });
        menu->addAction(QStringLiteral("Diff"), this, [this]() {
            if (workspace_ids_.size() <= 4) return;
            const int index = ribbonIndexOf(workspace_ids_.at(4));
            if (index >= 0) ribbon_tabs_->setCurrentIndex(index);
        });
    });
}

void MainWindow::attachTreeExplorer(modules::tree_explorer::TreeExplorerPanel* panel) {
    const modules::tree_explorer::Context context{*session_state_, *selection_service_, *action_pipeline_,
                                                  unified_tree_view_};
    new modules::tree_explorer::TreeExplorerView(panel, context, panel);
}

void MainWindow::addTreePanel() {
    // "Trees 2", "Trees 3"...: the title is also the dock's object name,
    // which the saved layouts and the remembered tree use.
    int number = 2;
    const auto taken = [this](const QString& title) {
        for (auto* panel : tree_panels_) {
            if (panel->objectName() == title) return true;
        }
        return false;
    };
    while (taken(QStringLiteral("Trees %1").arg(number))) ++number;
    const QString title = QStringLiteral("Trees %1").arg(number);
    auto* panel = new modules::tree_explorer::TreeExplorerPanel(title, this);
    tree_panels_.append(panel);
    addDockWidget(Qt::LeftDockWidgetArea, panel);
    tabifyDockWidget(tree_panels_.front(), panel);
    attachTreeExplorer(panel);
    const QString id = QStringLiteral("trees%1").arg(number);
    panel_manager_->adoptPanel(id, title, panel, QStringLiteral("Trees"));
    panel_manager_->setPanelVisible(id, true);
    panel->raise();
}

void MainWindow::updateWindowTitle() {
    auto* federation = session_state_->federation();
    const QString project_path = federation->filePath();
    if (project_path.isEmpty() && federation->models().empty()) {
        setWindowTitle("Bonsai Viewer");
    } else if (project_path.isEmpty()) {
        setWindowTitle("untitled[*] - Bonsai Viewer");
    } else {
        setWindowTitle(QFileInfo(project_path).fileName() + "[*] - Bonsai Viewer");
    }
}

} // namespace bonsaiviewer::shell
