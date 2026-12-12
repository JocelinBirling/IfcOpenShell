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

#include "SvgPlans.h"

#include <cmath>
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>

namespace bonsaiviewer::modules::svg_plans {

namespace {

QString number(double value) {
    return QString::number(value, 'g', 12);
}

} // namespace

ModelPlacement placementFromMatrix(const double m[4][4]) {
    ModelPlacement placement;
    placement.offset = {m[0][3], m[1][3], m[2][3]};
    // Rotation matrix to quaternion (Shepperd's method).
    const double trace = m[0][0] + m[1][1] + m[2][2];
    double x, y, z, w;
    if (trace > 0) {
        const double s = std::sqrt(trace + 1.0) * 2;
        w = 0.25 * s;
        x = (m[2][1] - m[1][2]) / s;
        y = (m[0][2] - m[2][0]) / s;
        z = (m[1][0] - m[0][1]) / s;
    } else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
        const double s = std::sqrt(1.0 + m[0][0] - m[1][1] - m[2][2]) * 2;
        w = (m[2][1] - m[1][2]) / s;
        x = 0.25 * s;
        y = (m[0][1] + m[1][0]) / s;
        z = (m[0][2] + m[2][0]) / s;
    } else if (m[1][1] > m[2][2]) {
        const double s = std::sqrt(1.0 + m[1][1] - m[0][0] - m[2][2]) * 2;
        w = (m[0][2] - m[2][0]) / s;
        x = (m[0][1] + m[1][0]) / s;
        y = 0.25 * s;
        z = (m[1][2] + m[2][1]) / s;
    } else {
        const double s = std::sqrt(1.0 + m[2][2] - m[0][0] - m[1][1]) * 2;
        w = (m[1][0] - m[0][1]) / s;
        x = (m[0][2] + m[2][0]) / s;
        y = (m[1][2] + m[2][1]) / s;
        z = 0.25 * s;
    }
    placement.rotation = {x, y, z, w};
    return placement;
}

QStringList ifcConvertArguments(const ConvertJob& job) {
    QStringList arguments;
    // The serializer settings of the Bonsai drawer (BonsaiViewer43, Reused
    // engine): GlobalId link, names of the spaces. The storey drawing is kept:
    // --svg-without-storeys leaves the plan empty when run from IfcConvert.
    arguments << "-y" << "-q"
              << "--use-element-guids"
              << "--svg-xmlns"
              << "--svg-poly"
              << "--svg-write-poly"
              << "--print-space-names";
    if (!job.space_names) {
        arguments.removeAll("--print-space-names");
    }
    arguments << QString("--section-height=%1").arg(number(job.section_height));
    const auto& t = job.placement.offset;
    const auto& r = job.placement.rotation;
    arguments << QString("--model-offset=%1;%2;%3").arg(number(t[0]), number(t[1]), number(t[2]));
    arguments << QString("--model-rotation=%1;%2;%3;%4").arg(number(r[0]), number(r[1]), number(r[2]), number(r[3]));
    // An explicit entity filter: without one, IfcConvert keeps only the
    // IfcSpace in an SVG and the other checked classes would be dropped.
    arguments << "--exclude" << "entities" << "IfcOpeningElement";
    arguments << QString("--filter-file=%1").arg(job.filter_path);
    arguments << job.ifc_path << job.svg_path;
    return arguments;
}

QString filterFileContent(const QStringList& guids) {
    return QStringLiteral("include arg GlobalId ") + guids.join(' ') + QLatin1Char('\n');
}

QString planFileName(const QString& storey_name, const QString& fallback) {
    QString name = storey_name.trimmed();
    if (name.isEmpty()) {
        name = fallback.trimmed();
    }
    // Letters, digits, space, dash, dot and underscore; the rest becomes "_".
    name.replace(QRegularExpression(QStringLiteral("[^\\w\\- .]"), QRegularExpression::UseUnicodePropertiesOption), QStringLiteral("_"));
    name = name.trimmed();
    while (name.startsWith('.')) {
        name.remove(0, 1);
    }
    if (name.isEmpty()) {
        name = QStringLiteral("storey");
    }
    return name + QStringLiteral(".svg");
}

QString freePath(const QString& path) {
    if (!QFileInfo::exists(path)) {
        return path;
    }
    const QFileInfo info(path);
    const QString base = info.dir().filePath(info.completeBaseName());
    for (int n = 1;; ++n) {
        const QString candidate = QString("%1_%2.%3").arg(base).arg(n).arg(info.suffix());
        if (!QFileInfo::exists(candidate)) {
            return candidate;
        }
    }
}

QStringList selectGuids(const std::vector<ElementRow>& rows,
                        const QSet<QString>& classes,
                        const QSet<QString>* ids_guids,
                        int& rejected_by_ids) {
    QStringList guids;
    for (const ElementRow& row : rows) {
        if (row.guid.isEmpty() || !classes.contains(row.ifc_class)) {
            continue;
        }
        if (ids_guids != nullptr && !ids_guids->contains(row.guid)) {
            ++rejected_by_ids;
            continue;
        }
        guids << row.guid;
    }
    return guids;
}

bool mergeSvgs(const std::vector<SvgPart>& parts, QString& merged, QString& error) {
    if (parts.empty()) {
        error = "no SVG to merge";
        return false;
    }
    struct Split {
        QString open_tag; // <svg ...>
        QString prelude;  // defs and CSS
        QString drawing;  // the groups
    };
    std::vector<Split> splits;
    for (const SvgPart& part : parts) {
        const qsizetype start = part.content.indexOf(QStringLiteral("<svg"));
        const qsizetype open_end = start < 0 ? -1 : part.content.indexOf('>', start);
        const qsizetype close = part.content.lastIndexOf(QStringLiteral("</svg>"));
        if (start < 0 || open_end < 0 || close < open_end) {
            error = QString("%1: not an SVG file").arg(part.model_name);
            return false;
        }
        Split split;
        split.open_tag = part.content.mid(start, open_end - start + 1);
        const QString inner = part.content.mid(open_end + 1, close - open_end - 1);
        // The prelude ends with the last </defs> or </style> before the first group.
        const qsizetype first_group = inner.indexOf(QStringLiteral("<g"));
        qsizetype prelude_end = 0;
        for (const QString& marker : {QStringLiteral("</defs>"), QStringLiteral("</style>")}) {
            const qsizetype at = inner.lastIndexOf(marker, first_group < 0 ? -1 : first_group);
            if (at >= 0 && (first_group < 0 || at < first_group)) {
                prelude_end = std::max(prelude_end, at + marker.size());
            }
        }
        split.prelude = inner.left(prelude_end);
        split.drawing = inner.mid(prelude_end);
        splits.push_back(split);
    }
    QString open_tag = splits.front().open_tag;
    if (!open_tag.contains(QStringLiteral("xmlns:ifc"))) {
        open_tag.insert(4, QStringLiteral(" xmlns:ifc=\"http://www.ifcopenshell.org/ns\""));
    }
    merged = QStringLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n") + open_tag + splits.front().prelude;
    for (size_t i = 0; i < splits.size(); ++i) {
        merged += QString("\n<g class=\"model\" ifc:model=\"%1\">").arg(parts[i].model_name.toHtmlEscaped());
        merged += splits[i].drawing;
        merged += QStringLiteral("</g>");
    }
    merged += QStringLiteral("\n</svg>\n");
    return true;
}

QStringList guidsInSvg(const QString& content) {
    QStringList guids;
    static const QRegularExpression guid(QStringLiteral("ifc:guid=\"([^\"]+)\""));
    for (auto it = guid.globalMatch(content); it.hasNext();) {
        guids << it.next().captured(1);
    }
    return guids;
}

} // namespace bonsaiviewer::modules::svg_plans
