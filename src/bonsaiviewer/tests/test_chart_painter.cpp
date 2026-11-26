// This file was generated with the assistance of an AI coding tool.
// The drawing of the dashboard charts (target bonsaiviewer_chart_painter_tests):
// every chart type is drawn on an image and gives its clickable elements.
// An optional argument is a folder where the images are written.
#include "modules/dashboard/ChartPainter.h"

#include <iostream>
#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>

using namespace bonsaiviewer::modules::dashboard;

namespace {

int failures = 0, checks = 0;

void check(bool ok, const QString& what) {
    ++checks;
    if (!ok) {
        ++failures;
        std::cerr << "FAILED: " << what.toStdString() << "\n";
    }
}

ChartField field(ChartField::Source source, const QString& property = {}) {
    ChartField result;
    result.source = source;
    result.property = property;
    return result;
}

std::vector<ChartRecord> records() {
    std::vector<ChartRecord> result;
    const QStringList classes{"IfcWall", "IfcSlab", "IfcDoor", "IfcWindow"};
    const QStringList storeys{"Level 0", "Level 1", "Level 2"};
    for (std::uint32_t i = 1; i <= 60; ++i) {
        result.push_back({i,
                          {classes[i % classes.size()], storeys[i % storeys.size()], double(i % 17) * 1.5, double(i % 7) + 0.5, double(i % 5) + 1}});
    }
    return result;
}

} // namespace

int main(int argc, char** argv) {
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    const QString out = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QString();
    // values of the records: class, storey, area, volume, count
    const std::vector<QString> all_roles{"dimension", "subdimension", "metric", "y", "size"};

    for (ChartType type : allChartTypes()) {
        ChartDefinition definition;
        definition.type = type;
        definition.name = chartTypeLabel(type);
        definition.aggregation = Aggregation::Sum;
        definition.text = "A note on the dashboard.";
        definition.target = 500;
        std::vector<QString> roles;
        std::vector<ChartRecord> data;
        // Map the record columns to the roles of the type.
        const auto use = [&](const std::vector<std::pair<QString, int>>& mapping) {
            for (const auto& [role, column] : mapping) {
                roles.push_back(role);
                const ChartField f = column < 2 ? field(column == 0 ? ChartField::Source::IfcClass
                                                                    : ChartField::Source::IfcBuildingStorey)
                                                : field(ChartField::Source::Property, "Value" + QString::number(column));
                definition.fields.insert(role, f);
            }
            for (const ChartRecord& record : records()) {
                ChartRecord mapped{record.object_id, {}};
                for (const auto& entry : mapping) {
                    mapped.values.push_back(record.values[entry.second]);
                }
                data.push_back(mapped);
            }
        };
        switch (type) {
        case ChartType::Bubble:
            use({{"entity", 1}, {"x", 2}, {"y", 3}, {"size", 4}, {"group", 0}});
            break;
        case ChartType::Histogram:
            use({{"value", 2}});
            break;
        case ChartType::BigNumber:
        case ChartType::Gauge:
            use({{"metric", 2}});
            break;
        case ChartType::Pie:
            use({{"dimension", 0}, {"metric", 2}});
            break;
        case ChartType::TreeMap:
        case ChartType::Table:
            use({{"dimension", 1}, {"subdimension", 0}, {"metric", 2}});
            break;
        case ChartType::PivotTable:
            use({{"rows", 0}, {"columns", 1}, {"metric", 2}});
            break;
        case ChartType::Filter:
            use({{"dimension", 1}});
            break;
        case ChartType::Text:
            break;
        }
        const ChartResult result = computeChart(definition, roles, data);
        for (const QSize size : {QSize(640, 360), QSize(200, 140)}) {
            QImage image(size, QImage::Format_ARGB32);
            image.fill(Qt::white);
            QPainter painter(&image);
            ChartPaintState state;
            state.highlighted.insert(0);
            state.checked.insert("Level 1");
            const auto hits = paintChart(painter, QRectF(QPointF(0, 0), QSizeF(size)), definition, &result, state, ChartTheme::print());
            painter.end();
            if (size.width() == 640) {
                check(type == ChartType::Text || !hits.empty(),
                      QString("%1 gives clickable elements").arg(chartTypeLabel(type)));
                for (const ChartHit& hit : hits) {
                    check(hit.item >= 0 && hit.item < static_cast<int>(result.items.size()),
                          QString("%1: a hit points to an item").arg(chartTypeLabel(type)));
                }
                if (!out.isEmpty()) {
                    image.save(QDir(out).filePath(chartTypeKey(type) + ".png"));
                }
            }
        }
        if (!result.items.empty()) {
            check(!itemTooltip(definition, result, 0).isEmpty(), QString("%1 has a tooltip").arg(chartTypeLabel(type)));
            check(itemColour(definition, result, 0).isValid(), QString("%1 has colours").arg(chartTypeLabel(type)));
        }
    }
    // No result yet, and a message.
    ChartDefinition pie;
    pie.type = ChartType::Pie;
    QImage image(300, 200, QImage::Format_ARGB32);
    QPainter painter(&image);
    check(paintChart(painter, QRectF(0, 0, 300, 200), pie, nullptr, {}, ChartTheme::print()).empty(),
          "a chart still evaluating has no element");
    ChartResult message;
    message.message = "No model loaded";
    check(paintChart(painter, QRectF(0, 0, 300, 200), pie, &message, {}, ChartTheme::print()).empty(),
          "a message has no element");
    painter.end();
    check(paletteColour("superset", 0) != paletteColour("superset", 1), "a palette has distinct colours");
    {
        ChartDefinition histogram;
        histogram.type = ChartType::Histogram;
        ChartResult bins;
        bins.items.resize(3);
        check(itemColour(histogram, bins, 0) == itemColour(histogram, bins, 2), "the bars have one colour by default");
        histogram.colour_per_bar = true;
        check(itemColour(histogram, bins, 0) != itemColour(histogram, bins, 2), "or one colour per bar");
    }

    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
