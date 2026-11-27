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

#ifndef IFCINTERFACE_MODULES_SVG_PLANS_GENERATOR_H
#define IFCINTERFACE_MODULES_SVG_PLANS_GENERATOR_H

#include "SvgPlans.h"

#include <memory>
#include <QObject>
#include <QStringList>
#include <vector>

class QProcess;
class QTemporaryDir;

namespace bonsaiviewer::modules::svg_plans {

// The elements of one model on a unified storey.
struct ModelElements {
    QString ifc_path;
    QString model_name;
    ModelPlacement placement;
    QStringList guids;
};

// One SVG to write: a unified storey (BonsaiViewer13) and its models.
struct StoreyPlan {
    QString name;
    QString fallback_name; // when the name is empty
    double elevation = 0;  // world, metres
    double cut_height = 1.2;
    QString output_path; // the final .svg
    std::vector<ModelElements> models;
};

struct GenerationReport {
    struct Written {
        QString path;
        QString storey;
        double height_z = 0; // elevation + cut height
    };
    std::vector<Written> written;
    QStringList skipped; // storeys or models that produced nothing, with the reason
    bool cancelled = false;
};

// BonsaiViewer43 — runs IfcConvert in a separate process, one model of one
// storey at a time, then merges the SVGs of the models of each storey into
// its file. Cancel kills the running process.
class Generator : public QObject {
    Q_OBJECT

  public:
    Generator(QString ifcconvert, std::vector<StoreyPlan> plans, bool space_names, QObject* parent = nullptr);
    ~Generator() override;

    int jobCount() const;
    void start();
    void cancel();

  signals:
    void progress(int done, int total, const QString& label);
    void finished(const bonsaiviewer::modules::svg_plans::GenerationReport& report);

  private:
    void next();
    void onProcessFinished(int exit_code);
    void finishStorey();

    QString ifcconvert_;
    std::vector<StoreyPlan> plans_;
    bool space_names_ = true;
    std::unique_ptr<QTemporaryDir> temp_;
    QProcess* process_ = nullptr;
    size_t storey_ = 0;
    size_t model_ = 0;
    int done_ = 0;
    std::vector<SvgPart> parts_;
    ConvertJob job_;
    GenerationReport report_;
    bool cancelled_ = false;
};

} // namespace bonsaiviewer::modules::svg_plans

#endif // IFCINTERFACE_MODULES_SVG_PLANS_GENERATOR_H
