// This file was generated with the assistance of an AI coding tool.
// The drawing of the dashboard charts (target bonsaiviewer_chart_painter_tests):
// every chart type is drawn on an image and gives its clickable elements.
// An optional argument is a folder where the images are written.
#include "modules/dashboard/ChartPainter.h"
#include "modules/dashboard/DashboardModel.h"

#include <algorithm>
#include <iostream>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPdfWriter>
#include <QTemporaryDir>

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
    // The previews of the Chart Edition window: a drawing and an example per type.
    for (ChartType type : allChartTypes()) {
        const ChartTheme theme = ChartTheme::print();
        for (const QSize size : {QSize(96, 64), QSize(240, 150)}) {
            const QImage preview = chartPreview(type, size, theme);
            int drawn = 0;
            for (int y = 0; y < preview.height(); ++y) {
                for (int x = 0; x < preview.width(); ++x) {
                    drawn += preview.pixelColor(x, y) != theme.background ? 1 : 0;
                }
            }
            check(preview.size() == size && drawn > size.width() * size.height() / 100,
                  QString("%1: the preview %2 px wide is drawn").arg(chartTypeLabel(type)).arg(size.width()));
            if (!out.isEmpty() && size.width() == 240) {
                preview.save(QDir(out).filePath("preview_" + chartTypeKey(type) + ".png"));
            }
        }
        check(!chartExample(type).isEmpty(), QString("%1 has an example").arg(chartTypeLabel(type)));
    }
    // The PDF of a row of 4 charts (the layout "4 Equal Charts"), as the
    // PDF export lays it out.
    {
        QTemporaryDir folder;
        const QString path = (out.isEmpty() ? folder.path() : out) + "/row_of_4.pdf";
        QPdfWriter writer(path);
        writer.setPageSize(QPageSize(QPageSize::A4));
        writer.setPageOrientation(QPageLayout::Landscape);
        writer.setResolution(96);
        QPainter pdf(&writer);
        check(pdf.isActive(), "the PDF opens");
        const QRectF row(0, 40, writer.width(), (writer.height() - 40) / 2.0);
        const auto cells = rowCells(DashboardRow::Layout::Four, row, 6);
        check(cells.size() == 4, "a row of 4 has 4 cells");
        int drawn = 0;
        for (size_t c = 0; c < cells.size(); ++c) {
            ChartDefinition filter;
            filter.type = c % 2 == 0 ? ChartType::Filter : ChartType::Pie;
            filter.fields.insert("dimension", field(ChartField::Source::IfcClass));
            const ChartResult result = computeChart(filter, {"dimension"}, {{1, {QString("IfcWall")}}, {2, {QString("IfcSlab")}}});
            pdf.drawRect(cells[c]);
            drawn += paintChart(pdf, cells[c].adjusted(4, 4, -4, -4), filter, &result, {}, ChartTheme::print()).empty() ? 0 : 1;
            check(cells[c].left() >= row.left() && cells[c].right() <= row.right() && (c == 0 || cells[c].left() > cells[c - 1].right()),
                  QString("the cell %1 of the row of 4 is in the row, after the previous one").arg(c));
            check(std::abs(cells[c].width() - cells[0].width()) < 1e-6, "the 4 cells have the same width");
        }
        pdf.end();
        check(drawn == 4, "the 4 charts are drawn in the PDF");
        check(QFileInfo(path).size() > 1000, "the PDF is written");
    }
    // Long lists: cut in the PDF, scrolled on screen.
    for (ChartType type : {ChartType::Table, ChartType::PivotTable, ChartType::Filter}) {
        ChartDefinition definition;
        definition.type = type;
        const QString role = type == ChartType::PivotTable ? "rows" : "dimension";
        definition.fields.insert(role, field(ChartField::Source::IfcClass));
        std::vector<QString> roles{role};
        if (type == ChartType::PivotTable) {
            definition.fields.insert("columns", field(ChartField::Source::IfcBuildingStorey));
            roles.push_back("columns");
        }
        std::vector<ChartRecord> data;
        for (std::uint32_t i = 1; i <= 80; ++i) {
            ChartRecord record{i, {QString("Value %1").arg(i, 3, 10, QChar('0'))}};
            if (type == ChartType::PivotTable) {
                record.values.push_back(QString("A"));
            }
            data.push_back(record);
        }
        const ChartResult result = computeChart(definition, roles, data);
        const QString label = chartTypeLabel(type);
        QImage canvas(400, 200, QImage::Format_ARGB32);
        QPainter list_painter(&canvas);
        int max_first = -1;
        ChartPaintState cut;
        const auto cut_hits = paintChart(list_painter, QRectF(0, 0, 400, 200), definition, &result, cut, ChartTheme::print(), &max_first);
        check(max_first == 0 && !cut_hits.empty() && cut_hits.size() < result.items.size(),
              QString("%1: cut without scrolling (the PDF)").arg(label));
        ChartPaintState scrolled;
        scrolled.scroll = true;
        scrolled.first_row = 5;
        const auto hits = paintChart(list_painter, QRectF(0, 0, 400, 200), definition, &result, scrolled, ChartTheme::print(), &max_first);
        check(max_first > 0, QString("%1: scrolls on screen").arg(label));
        int lowest = static_cast<int>(result.items.size());
        for (const ChartHit& hit : hits) {
            lowest = std::min(lowest, hit.item);
        }
        check(lowest > 0, QString("%1: the first rows scrolled out of view").arg(label));
        scrolled.first_row = 10000;
        const auto end_hits = paintChart(list_painter, QRectF(0, 0, 400, 200), definition, &result, scrolled, ChartTheme::print(), &max_first);
        int highest = -1;
        for (const ChartHit& hit : end_hits) {
            highest = std::max(highest, hit.item);
        }
        check(highest == static_cast<int>(result.items.size()) - 1, QString("%1: scrolled to the end, the last row shows").arg(label));
        list_painter.end();
    }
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
