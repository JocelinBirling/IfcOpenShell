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

#ifndef IFCINTERFACE_MODULES_SVG_PLANS_SVGPLANS_H
#define IFCINTERFACE_MODULES_SVG_PLANS_SVGPLANS_H

#include <array>
#include <QSet>
#include <QString>
#include <QStringList>
#include <vector>

namespace bonsaiviewer::modules::svg_plans {

// BonsaiViewer43 — the generation of the SVG plans, without Qt widgets nor
// IFC access: what IfcConvert is asked for, and how the SVGs of the models
// of one unified storey become one file.

// The placement of a model in the federation (BonsaiViewer13 world): the
// model coordinates x become R x + t. IfcConvert applies the same
// placement (--model-offset t, then --model-rotation R), so the SVGs of the
// models of a storey share one frame.
struct ModelPlacement {
    std::array<double, 3> offset{0, 0, 0};
    // Quaternion x, y, z, w (IfcConvert's --model-rotation order).
    std::array<double, 4> rotation{0, 0, 0, 1};
};

// The placement of a row-major 4x4 matrix m[row][column]
// (rotation and translation only).
ModelPlacement placementFromMatrix(const double m[4][4]);

// One run of IfcConvert: the elements of one model on one storey.
struct ConvertJob {
    QString ifc_path;
    QString model_name;
    QString svg_path;    // where IfcConvert writes
    QString filter_path; // the GlobalId filter file of the run
    QStringList guids;   // the elements to draw
    ModelPlacement placement;
    double section_height = 1.2; // world Z of the cut plane, metres
    bool space_names = true;
};

// The arguments of IfcConvert for a job (the executable not included).
QStringList ifcConvertArguments(const ConvertJob& job);
// The content of the filter file of a job: its GlobalIds.
QString filterFileContent(const QStringList& guids);

// "<Storey>.svg" with safe characters; `fallback` (the storey GlobalId)
// when the name is empty.
QString planFileName(const QString& storey_name, const QString& fallback);
// The path itself when free, else "<name>_1.svg", "<name>_2.svg"...
QString freePath(const QString& path);

// One element of a storey: its GlobalId and IFC class.
struct ElementRow {
    QString guid;
    QString ifc_class;
};
// The GlobalIds to draw on a storey: a checked class and, with an IDS
// filter (`ids_guids`, the GlobalIds passing it; null = no filter), passing
// the filter. `rejected_by_ids` counts the elements of a checked class the
// filter leaves out.
QStringList selectGuids(const std::vector<ElementRow>& rows,
                        const QSet<QString>& classes,
                        const QSet<QString>* ids_guids,
                        int& rejected_by_ids);

// The SVG of one model on the storey.
struct SvgPart {
    QString model_name;
    QString content;
};
// One SVG for the storey: the header and CSS of the first part, then the
// drawing of each part in a <g class="model" ifc:model="..."> group. False
// (with `error`) when a part is not an SVG of the serializer.
bool mergeSvgs(const std::vector<SvgPart>& parts, QString& merged, QString& error);
// The ifc:guid of the groups of an SVG, in order.
QStringList guidsInSvg(const QString& content);

} // namespace bonsaiviewer::modules::svg_plans

#endif // IFCINTERFACE_MODULES_SVG_PLANS_SVGPLANS_H
