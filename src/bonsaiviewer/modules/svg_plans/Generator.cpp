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

#include "Generator.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QTimer>

namespace bonsaiviewer::modules::svg_plans {

Generator::Generator(QString ifcconvert, std::vector<StoreyPlan> plans, bool space_names, QObject* parent)
    : QObject(parent), ifcconvert_(std::move(ifcconvert)), plans_(std::move(plans)), space_names_(space_names), temp_(std::make_unique<QTemporaryDir>()) {}

Generator::~Generator() {
    if (process_ != nullptr) {
        process_->kill();
        process_->waitForFinished(2000);
    }
}

int Generator::jobCount() const {
    int count = 0;
    for (const StoreyPlan& plan : plans_) {
        count += static_cast<int>(plan.models.size());
    }
    return count;
}

void Generator::start() {
    QTimer::singleShot(0, this, &Generator::next);
}

void Generator::cancel() {
    cancelled_ = true;
    report_.cancelled = true;
    if (process_ != nullptr) {
        process_->kill();
    }
}

void Generator::next() {
    if (cancelled_) {
        emit finished(report_);
        return;
    }
    if (storey_ >= plans_.size()) {
        emit finished(report_);
        return;
    }
    const StoreyPlan& plan = plans_[storey_];
    if (model_ >= plan.models.size()) {
        finishStorey();
        ++storey_;
        model_ = 0;
        parts_.clear();
        QTimer::singleShot(0, this, &Generator::next);
        return;
    }
    const ModelElements& model = plan.models[model_];
    const QString stem = QString("%1_%2").arg(storey_).arg(model_);
    job_ = ConvertJob();
    job_.ifc_path = model.ifc_path;
    job_.model_name = model.model_name;
    job_.svg_path = temp_->filePath(stem + ".svg");
    job_.filter_path = temp_->filePath(stem + "_filter.txt");
    job_.guids = model.guids;
    job_.placement = model.placement;
    job_.section_height = plan.elevation + plan.cut_height;
    job_.space_names = space_names_;
    QFile filter(job_.filter_path);
    if (!filter.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        report_.skipped << QString("%1 / %2: cannot write the filter file").arg(plan.name, model.model_name);
        ++model_;
        QTimer::singleShot(0, this, &Generator::next);
        return;
    }
    filter.write(filterFileContent(job_.guids).toUtf8());
    filter.close();

    emit progress(done_, jobCount(), QString("Storey %1 / %2: %3 — %4").arg(storey_ + 1).arg(plans_.size()).arg(plan.name, model.model_name));
    process_ = new QProcess(this);
    process_->setProcessChannelMode(QProcess::MergedChannels);
    connect(process_, &QProcess::finished, this, [this](int exit_code, QProcess::ExitStatus) { onProcessFinished(exit_code); });
    connect(process_, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            onProcessFinished(-1);
        }
    });
    process_->start(ifcconvert_, ifcConvertArguments(job_));
}

void Generator::onProcessFinished(int exit_code) {
    if (process_ == nullptr) {
        return;
    }
    const QString output = QString::fromLocal8Bit(process_->readAll()).trimmed();
    process_->deleteLater();
    process_ = nullptr;
    ++done_;
    const StoreyPlan& plan = plans_[storey_];
    const ModelElements& model = plan.models[model_];
    QFile svg(job_.svg_path);
    if (!cancelled_) {
        if (exit_code == 0 && svg.open(QIODevice::ReadOnly)) {
            parts_.push_back({model.model_name, QString::fromUtf8(svg.readAll())});
        } else {
            const QString reason = exit_code == -1 ? QString("IfcConvert could not be started (%1)").arg(ifcconvert_)
                                                   : QString("IfcConvert failed (%1)").arg(output.right(300));
            report_.skipped << QString("%1 / %2: %3").arg(plan.name, model.model_name, reason);
        }
    }
    ++model_;
    emit progress(done_, jobCount(), QString());
    QTimer::singleShot(0, this, &Generator::next);
}

void Generator::finishStorey() {
    const StoreyPlan& plan = plans_[storey_];
    if (parts_.empty()) {
        report_.skipped << QString("%1: no drawable object").arg(plan.name);
        return;
    }
    QString merged, error;
    if (!mergeSvgs(parts_, merged, error)) {
        report_.skipped << QString("%1: %2").arg(plan.name, error);
        return;
    }
    QDir().mkpath(QFileInfo(plan.output_path).absolutePath());
    QSaveFile file(plan.output_path);
    if (!file.open(QIODevice::WriteOnly) || file.write(merged.toUtf8()) < 0 || !file.commit()) {
        report_.skipped << QString("%1: cannot write %2").arg(plan.name, plan.output_path);
        return;
    }
    report_.written.push_back({plan.output_path, plan.name, plan.elevation + plan.cut_height});
}

} // namespace bonsaiviewer::modules::svg_plans
