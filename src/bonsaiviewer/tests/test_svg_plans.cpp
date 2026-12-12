// This file was generated with the assistance of an AI coding tool.
// The generation of the SVG plans, without IfcConvert (target bonsaiviewer_svg_plans_tests).
#include "modules/svg_plans/SvgPlans.h"

#include <cmath>
#include <iostream>
#include <QFile>
#include <QTemporaryDir>

using namespace bonsaiviewer::modules::svg_plans;

namespace {

int failures = 0, checks = 0;

void check(bool ok, const QString& what) {
    ++checks;
    if (!ok) {
        ++failures;
        std::cerr << "FAILED: " << what.toStdString() << "\n";
    }
}

bool near(double a, double b) {
    return std::abs(a - b) < 1e-9;
}

// The shape of the serializer's output (header, defs, CSS, one group per element).
QString svg(const QString& guid, const QString& name, bool with_ns = true) {
    return QString("<svg xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\"%3>\n"
                   "    <defs>\n        <marker id=\"arrowend\"><polygon points=\"0 0, 10 3.5, 0 7\" /></marker>\n    </defs>\n"
                   "    <style type=\"text/css\" ><![CDATA[ .cut path { fill: #444444; } ]]></style>\n"
                   "    <g id=\"%1\" class=\"IfcSpace cut\" ifc:name=\"%2\" ifc:guid=\"%1\"><path d=\"M0,0 L1,0 L1,1 Z\"/></g>\n"
                   "</svg>\n")
        .arg(guid, name, with_ns ? QString(" xmlns:ifc=\"http://www.ifcopenshell.org/ns\"") : QString());
}

} // namespace

int main() {
    // The placement of a model: translation, then rotation.
    {
        const double identity[4][4] = {{1, 0, 0, 5}, {0, 1, 0, -2}, {0, 0, 1, 3}, {0, 0, 0, 1}};
        const auto p = placementFromMatrix(identity);
        check(near(p.offset[0], 5) && near(p.offset[1], -2) && near(p.offset[2], 3), "the offset is the translation");
        check(near(p.rotation[3], 1) && near(p.rotation[0], 0) && near(p.rotation[2], 0), "no rotation: the unit quaternion");
        const double quarter[4][4] = {{0, -1, 0, 0}, {1, 0, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
        const auto q = placementFromMatrix(quarter);
        check(near(q.rotation[2], std::sqrt(0.5)) && near(q.rotation[3], std::sqrt(0.5)) && near(q.rotation[0], 0),
              "a quarter turn about Z");
        const double half[4][4] = {{-1, 0, 0, 0}, {0, -1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
        const auto h = placementFromMatrix(half);
        check(near(std::abs(h.rotation[2]), 1) && near(h.rotation[3], 0), "a half turn about Z");
    }

    // The arguments of IfcConvert.
    {
        ConvertJob job;
        job.ifc_path = "/m/a.ifc";
        job.svg_path = "/out/a.svg";
        job.filter_path = "/tmp/f.txt";
        job.section_height = 4.2;
        job.placement.offset = {1, 2, 3};
        const QStringList args = ifcConvertArguments(job);
        check(args.contains("--use-element-guids") && args.contains("--svg-xmlns") && args.contains("--print-space-names"),
              "the GlobalId link and the space names");
        check(args.contains("--section-height=4.2"), "the cut plane");
        check(args.contains("--model-offset=1;2;3") && args.contains("--model-rotation=0;0;0;1"), "the placement of the model");
        check(args.contains("--filter-file=/tmp/f.txt"), "the filter file");
        check(!args.contains("--svg-without-storeys"), "the storey drawing is kept (else the plan is empty)");
        check(args.indexOf("--exclude") >= 0 && args.indexOf("--exclude") < args.indexOf("--filter-file=/tmp/f.txt")
                  && args.mid(args.indexOf("--exclude") + 1, 2) == QStringList({"entities", "IfcOpeningElement"}),
              "an explicit entity filter, so that the classes other than IfcSpace are drawn");
        check(args.size() >= 2 && args[args.size() - 2] == "/m/a.ifc" && args.last() == "/out/a.svg", "input then output last");
        job.space_names = false;
        check(!ifcConvertArguments(job).contains("--print-space-names"), "no space names on request");
        check(filterFileContent({"A", "B"}) == "include arg GlobalId A B\n", "the filter file holds the GlobalIds");
    }

    // File names.
    check(planFileName("Level 1", "G") == "Level 1.svg", "the storey name");
    check(planFileName("RDC/Étage:2*", "G") == "RDC_Étage_2_.svg", "unsafe characters are replaced");
    check(planFileName("  ", "2O2Fr$t4X7Zf8NOew3FLOH") == "2O2Fr_t4X7Zf8NOew3FLOH.svg", "an empty name uses the GlobalId");
    check(planFileName("..", "") == "storey.svg", "never an empty or hidden name");
    {
        QTemporaryDir dir;
        const QString path = dir.filePath("Level.svg");
        check(freePath(path) == path, "a free path is kept");
        QFile(path).open(QIODevice::WriteOnly);
        check(freePath(path) == dir.filePath("Level_1.svg"), "an existing file is never overwritten: _1");
        QFile(dir.filePath("Level_1.svg")).open(QIODevice::WriteOnly);
        check(freePath(path) == dir.filePath("Level_2.svg"), "then _2");
    }

    // Two models on one storey: one SVG.
    {
        QString merged, error;
        check(mergeSvgs({{"Architecture", svg("1111", "Room A")}, {"Structure", svg("2222", "Room B", false)}}, merged, error),
              "two SVGs merge");
        check(merged.count("<svg") == 1 && merged.count("</svg>") == 1, "one root");
        check(merged.count("<style") == 1 && merged.count("<defs>") == 1, "one CSS and one defs, from the first model");
        check(guidsInSvg(merged) == QStringList({"1111", "2222"}), "the elements of both models, in order");
        check(merged.contains("<g class=\"model\" ifc:model=\"Architecture\">") &&
                  merged.contains("<g class=\"model\" ifc:model=\"Structure\">"),
              "one group per model");
        check(merged.contains("xmlns:ifc=") && merged.startsWith("<?xml"), "the ifc namespace is declared");
        QString single;
        check(mergeSvgs({{"Only", svg("3333", "R", false)}}, single, error) && single.contains("xmlns:ifc=") &&
                  guidsInSvg(single) == QStringList({"3333"}),
              "one model: the namespace is added if missing");
        check(!mergeSvgs({{"Bad", "not an svg"}}, merged, error) && error.contains("Bad"), "a part that is not an SVG");
        check(!mergeSvgs({}, merged, error), "nothing to merge");
    }

    // The elements drawn on a storey: a checked class, passing the IDS filter.
    {
        const std::vector<ElementRow> rows{{"S1", "IfcSpace"}, {"S2", "IfcSpace"}, {"W1", "IfcWall"}, {"D1", "IfcDoor"}, {"", "IfcSpace"}};
        int rejected = 0;
        check(selectGuids(rows, {"IfcSpace"}, nullptr, rejected) == QStringList({"S1", "S2"}) && rejected == 0,
              "no IDS: the checked classes only");
        check(selectGuids(rows, {"IfcSpace", "IfcWall"}, nullptr, rejected) == QStringList({"S1", "S2", "W1"}),
              "several classes");
        const QSet<QString> passing{"S2", "W1", "D1"};
        rejected = 0;
        check(selectGuids(rows, {"IfcSpace", "IfcWall"}, &passing, rejected) == QStringList({"S2", "W1"}) && rejected == 1,
              "the IDS refines the checked classes and counts what it leaves out");
        const QSet<QString> none;
        rejected = 0;
        check(selectGuids(rows, {"IfcSpace"}, &none, rejected).isEmpty() && rejected == 2, "an IDS passing nothing");
    }

    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
