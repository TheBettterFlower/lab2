#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr double PI = 3.14159265358979323846;

struct EofInput : std::runtime_error {
    EofInput() : std::runtime_error("Конец ввода") {}
};

std::string trim(const std::string& s) {
    size_t first = 0;
    while (first < s.size() && std::isspace(static_cast<unsigned char>(s[first]))) ++first;
    size_t last = s.size();
    while (last > first && std::isspace(static_cast<unsigned char>(s[last - 1]))) --last;
    return s.substr(first, last - first);
}

std::string num(double v) {
    if (std::abs(v) < 1e-12) v = 0.0;
    std::ostringstream os;
    os << std::setprecision(12) << v;
    return os.str();
}

std::string pointStr(double x, double y) {
    return num(x) + " " + num(y);
}

std::string attr(const std::string& name, const std::string& value) {
    if (value.empty()) return "";
    return " " + name + "=\"" + value + "\"";
}

std::string translate(double dx, double dy) {
    return "translate(" + num(dx) + " " + num(dy) + ") ";
}

std::string rotate(double angle, double cx = 0.0, double cy = 0.0) {
    return "rotate(" + num(angle) + " " + num(cx) + " " + num(cy) + ") ";
}

std::string scale(double s) {
    return "scale(" + num(s) + ") ";
}

std::string matrix(double a, double b, double c, double d, double e, double f) {
    return "matrix(" + num(a) + " " + num(b) + " " + num(c) + " " +
           num(d) + " " + num(e) + " " + num(f) + ")";
}

std::string readLinePrompt(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw EofInput();
    }
    return trim(line);
}

template <typename T>
T readNumber(const std::string& prompt, T minVal, T maxVal) {
    while (true) {
        std::string line = readLinePrompt(prompt);
        std::istringstream iss(line);
        T val{};
        char extra = '\0';
        if ((iss >> val) && !(iss >> extra) && std::isfinite(static_cast<double>(val)) &&
            val >= minVal && val <= maxVal) {
            return val;
        }
        std::cout << "Нужно число от " << num(static_cast<double>(minVal))
                  << " до " << num(static_cast<double>(maxVal)) << ".\n";
    }
}

double readCoord(const std::string& prompt) {
    return readNumber<double>(prompt, -100000.0, 100000.0);
}

double readPositive(const std::string& prompt) {
    return readNumber<double>(prompt, 0.01, 100000.0);
}

bool isValidRgb(const std::string& c) {
    if (c.rfind("rgb(", 0) != 0 || c.back() != ')') return false;
    std::string inside = c.substr(4, c.size() - 5);
    std::istringstream iss(inside);
    int r = -1, g = -1, b = -1;
    char c1 = '\0', c2 = '\0', extra = '\0';
    if (!(iss >> r >> c1 >> g >> c2 >> b) || (iss >> extra)) return false;
    if (c1 != ',' || c2 != ',') return false;
    return r >= 0 && r <= 255 && g >= 0 && g <= 255 && b >= 0 && b <= 255;
}

bool isValidColor(const std::string& c) {
    static const std::vector<std::string> names = {
        "none", "black", "white", "red", "green", "blue", "yellow", "orange",
        "purple", "pink", "brown", "cyan", "magenta", "gray", "grey",
        "navy", "teal", "lime", "gold"
    };
    if (std::find(names.begin(), names.end(), c) != names.end()) return true;
    if (!c.empty() && c[0] == '#' && (c.size() == 4 || c.size() == 7)) {
        return std::all_of(c.begin() + 1, c.end(),
                           [](unsigned char ch) { return std::isxdigit(ch) != 0; });
    }
    return isValidRgb(c);
}

std::string readColor(const std::string& prompt) {
    while (true) {
        std::string c = readLinePrompt(prompt);
        if (isValidColor(c)) return c;
        std::cout << "Примеры: red, none, #fff, #123456, rgb(0,0,0)\n";
    }
}

std::string readChoice(const std::string& prompt, const std::vector<std::string>& allowed) {
    while (true) {
        std::string val = readLinePrompt(prompt);
        if (std::find(allowed.begin(), allowed.end(), val) != allowed.end()) return val;
        std::cout << "Выберите значение из списка.\n";
    }
}

std::string readSvgFilename(const std::string& prompt) {
    while (true) {
        std::string name = readLinePrompt(prompt);
        if (name.empty()) {
            std::cout << "Введите непустую строку.\n";
            continue;
        }
        if (name.size() < 4 || name.substr(name.size() - 4) != ".svg") {
            name += ".svg";
        }
        return name;
    }
}

}

class SVGElement {
protected:
    std::string id_;
    std::string className_;
    std::string fill_;
    std::string stroke_;
    double strokeWidth_ = 1.0;
    double opacity_ = 1.0;
    std::string transform_;

public:
    virtual ~SVGElement() = default;
    virtual std::string render(int indent = 0) const = 0;
    virtual std::unique_ptr<SVGElement> clone() const = 0;

    std::string style() const {
        std::ostringstream os;
        os << attr("id", id_)
           << attr("class", className_)
           << attr("fill", fill_)
           << attr("stroke", stroke_)
           << attr("stroke-width", num(strokeWidth_))
           << attr("opacity", num(opacity_))
           << attr("transform", transform_);
        return os.str();
    }

    void setId(const std::string& v) { id_ = v; }
    void setClass(const std::string& v) { className_ = v; }
    void setFill(const std::string& v) { fill_ = v; }
    void setStroke(const std::string& v) { stroke_ = v; }
    void setStrokeWidth(double v) { strokeWidth_ = v; }
    void setOpacity(double v) { opacity_ = v; }
    void setTransform(const std::string& v) { transform_ = v; }
};

class Shape : public SVGElement {
public:
    ~Shape() override = default;
};

class Group : public SVGElement {
    std::vector<std::unique_ptr<SVGElement>> children_;

public:
    void add(std::unique_ptr<SVGElement> el) {
        children_.push_back(std::move(el));
    }

    std::string render(int indent = 0) const override {
        std::ostringstream os;
        std::string pad(static_cast<size_t>(indent), ' ');
        os << pad << "<g" << style() << ">\n";
        for (const auto& ch : children_) {
            os << ch->render(indent + 2);
        }
        os << pad << "</g>\n";
        return os.str();
    }

    std::unique_ptr<SVGElement> clone() const override {
        auto copy = std::make_unique<Group>();
        copy->id_ = id_;
        copy->className_ = className_;
        copy->fill_ = fill_;
        copy->stroke_ = stroke_;
        copy->strokeWidth_ = strokeWidth_;
        copy->opacity_ = opacity_;
        copy->transform_ = transform_;
        for (const auto& ch : children_) {
            copy->add(ch->clone());
        }
        return copy;
    }
};

class Rect : public Shape {
    double x_, y_, w_, h_, rx_, ry_;

public:
    Rect(double x, double y, double w, double h, double rx = 0.0, double ry = 0.0)
        : x_(x), y_(y), w_(w), h_(h), rx_(rx), ry_(ry) {}

    std::string render(int indent = 0) const override {
        std::ostringstream os;
        os << std::string(static_cast<size_t>(indent), ' ')
           << "<rect"
           << attr("x", num(x_))
           << attr("y", num(y_))
           << attr("width", num(w_))
           << attr("height", num(h_))
           << attr("rx", num(rx_))
           << attr("ry", num(ry_))
           << style() << "/>\n";
        return os.str();
    }

    std::unique_ptr<SVGElement> clone() const override {
        return std::make_unique<Rect>(*this);
    }
};

class Circle : public Shape {
    double cx_, cy_, r_;

public:
    Circle(double cx, double cy, double r) : cx_(cx), cy_(cy), r_(r) {}

    std::string render(int indent = 0) const override {
        std::ostringstream os;
        os << std::string(static_cast<size_t>(indent), ' ') << "<circle";
        if (cx_ != 0.0 || cy_ != 0.0) {
            os << attr("cx", num(cx_)) << attr("cy", num(cy_));
        }
        os << attr("r", num(r_)) << style() << "/>\n";
        return os.str();
    }

    std::unique_ptr<SVGElement> clone() const override {
        return std::make_unique<Circle>(*this);
    }
};

class Line : public Shape {
    double x1_, y1_, x2_, y2_;

public:
    Line(double x1, double y1, double x2, double y2)
        : x1_(x1), y1_(y1), x2_(x2), y2_(y2) {}

    std::string render(int indent = 0) const override {
        std::ostringstream os;
        os << std::string(static_cast<size_t>(indent), ' ')
           << "<line"
           << attr("x1", num(x1_))
           << attr("y1", num(y1_))
           << attr("x2", num(x2_))
           << attr("y2", num(y2_))
           << style() << "/>\n";
        return os.str();
    }

    std::unique_ptr<SVGElement> clone() const override {
        return std::make_unique<Line>(*this);
    }
};

class Polyline : public Shape {
    std::vector<std::pair<double, double>> pts_;

public:
    explicit Polyline(std::vector<std::pair<double, double>> pts) : pts_(std::move(pts)) {}

    std::string render(int indent = 0) const override {
        std::ostringstream ptsStr;
        for (size_t i = 0; i < pts_.size(); ++i) {
            if (i > 0) ptsStr << ' ';
            ptsStr << num(pts_[i].first) << ',' << num(pts_[i].second);
        }
        std::ostringstream os;
        os << std::string(static_cast<size_t>(indent), ' ')
           << "<polyline" << attr("points", ptsStr.str()) << style() << "/>\n";
        return os.str();
    }

    std::unique_ptr<SVGElement> clone() const override {
        return std::make_unique<Polyline>(*this);
    }
};

class Path : public Shape {
    std::string d_;
    std::string dasharray_;
    std::string linecap_;
    std::string linejoin_;

    void appendCmd(const std::string& cmd) {
        if (!d_.empty()) d_ += ' ';
        d_ += cmd;
    }

public:
    Path& moveTo(const std::string& p) {
        appendCmd("M " + p);
        return *this;
    }

    Path& cubicTo(const std::string& p1, const std::string& p2, const std::string& p) {
        appendCmd("C " + p1 + " " + p2 + " " + p);
        return *this;
    }

    Path& quadTo(const std::string& p1, const std::string& p) {
        appendCmd("Q " + p1 + " " + p);
        return *this;
    }

    Path& lineTo(const std::string& p) {
        appendCmd("L " + p);
        return *this;
    }

    Path& closePath() {
        appendCmd("Z");
        return *this;
    }

    void setDashArray(const std::string& v) { dasharray_ = v; }
    void setLineCap(const std::string& v) { linecap_ = v; }
    void setLineJoin(const std::string& v) { linejoin_ = v; }

    std::string render(int indent = 0) const override {
        std::ostringstream os;
        os << std::string(static_cast<size_t>(indent), ' ')
           << "<path"
           << attr("d", d_)
           << attr("stroke-dasharray", dasharray_)
           << attr("stroke-linecap", linecap_)
           << attr("stroke-linejoin", linejoin_)
           << style() << "/>\n";
        return os.str();
    }

    std::unique_ptr<SVGElement> clone() const override {
        return std::make_unique<Path>(*this);
    }
};

class Use : public Shape {
    std::string href_;
    double x_, y_;

public:
    Use(std::string href, double x, double y) : href_(std::move(href)), x_(x), y_(y) {}

    std::string render(int indent = 0) const override {
        std::ostringstream os;
        os << std::string(static_cast<size_t>(indent), ' ')
           << "<use"
           << attr("href", "#" + href_)
           << attr("xlink:href", "#" + href_)
           << attr("x", num(x_))
           << attr("y", num(y_))
           << style() << "/>\n";
        return os.str();
    }

    std::unique_ptr<SVGElement> clone() const override {
        return std::make_unique<Use>(*this);
    }
};

class SVGDocument {
    double w_, h_;
    std::string viewBox_;
    std::vector<std::string> rawDefs_;
    std::vector<std::unique_ptr<SVGElement>> defs_;
    std::vector<std::unique_ptr<SVGElement>> elements_;

public:
    SVGDocument(double w, double h, std::string vb,
                std::vector<std::string> rawDefs,
                std::vector<std::unique_ptr<SVGElement>> defs,
                std::vector<std::unique_ptr<SVGElement>> elements)
        : w_(w), h_(h), viewBox_(std::move(vb)),
          rawDefs_(std::move(rawDefs)), defs_(std::move(defs)),
          elements_(std::move(elements)) {}

    bool save(const std::string& filename) const {
        std::ofstream out(filename);
        if (!out.is_open()) return false;

        out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            << "<svg xmlns:xlink=\"http://www.w3.org/1999/xlink\""
            << " xmlns=\"http://www.w3.org/2000/svg\""
            << attr("width", num(w_))
            << attr("height", num(h_))
            << attr("viewBox", viewBox_) << ">\n";

        out << "  <defs>\n";
        for (const auto& raw : rawDefs_) {
            out << raw;
            if (!raw.empty() && raw.back() != '\n') out << '\n';
        }
        for (const auto& def : defs_) {
            out << def->render(4);
        }
        out << "  </defs>\n";

        for (const auto& el : elements_) {
            out << el->render(2);
        }
        out << "</svg>\n";

        out.close();
        return !out.fail();
    }
};

class SVGDocumentBuilder {
    double w_ = 640.0;
    double h_ = 420.0;
    std::string viewBox_;
    std::vector<std::string> rawDefs_;
    std::vector<std::unique_ptr<SVGElement>> defs_;
    std::vector<std::unique_ptr<SVGElement>> elements_;

public:
    SVGDocumentBuilder& canvas(double w, double h) {
        w_ = w;
        h_ = h;
        return *this;
    }

    SVGDocumentBuilder& view(const std::string& vb) {
        viewBox_ = vb;
        return *this;
    }

    SVGDocumentBuilder& define(const std::string& rawXml) {
        rawDefs_.push_back(rawXml);
        return *this;
    }

    SVGDocumentBuilder& define(std::unique_ptr<SVGElement> el) {
        defs_.push_back(std::move(el));
        return *this;
    }

    SVGDocumentBuilder& add(std::unique_ptr<SVGElement> el) {
        elements_.push_back(std::move(el));
        return *this;
    }

    SVGDocument build() {
        std::string vb = viewBox_.empty() ? ("0 0 " + num(w_) + " " + num(h_)) : viewBox_;
        SVGDocument doc(w_, h_, vb, std::move(rawDefs_), std::move(defs_), std::move(elements_));
        viewBox_.clear();
        rawDefs_.clear();
        defs_.clear();
        elements_.clear();
        return doc;
    }
};

std::string inputPoint(const std::string& label) {
    double x = readCoord(label + " x: ");
    double y = readCoord(label + " y: ");
    return pointStr(x, y);
}

void rectangle(SVGDocumentBuilder& doc) {
    double vx = readCoord("Начало viewBox x: ");
    double vy = readCoord("Начало viewBox y: ");
    double vw = readPositive("Ширина viewBox: ");
    double vh = readPositive("Высота viewBox: ");
    doc.view(num(vx) + " " + num(vy) + " " + num(vw) + " " + num(vh));

    double cx = readCoord("Центр x: ");
    double cy = readCoord("Центр y: ");
    double w  = readPositive("Ширина: ");
    double h  = readPositive("Высота: ");
    double rx = readNumber<double>("rx: ", 0.0, 100000.0);
    double ry = readNumber<double>("ry: ", 0.0, 100000.0);
    double angle = readNumber<double>("Угол: ", -3600.0, 3600.0);
    double dx = readCoord("dx: ");
    double dy = readCoord("dy: ");
    double sc = readNumber<double>("Масштаб: ", 0.01, 100.0);
    std::string stroke = readColor("Контур: ");
    std::string fill   = readColor("Заливка: ");
    double sw = readNumber<double>("Толщина: ", 0.0, 1000.0);

    auto r = std::make_unique<Rect>(cx - w / 2.0, cy - h / 2.0, w, h, rx, ry);
    r->setStroke(stroke);
    r->setFill(fill);
    r->setStrokeWidth(sw);
    r->setTransform(translate(dx, dy) + rotate(angle, cx, cy) +
                    translate(cx, cy) + scale(sc) + translate(-cx, -cy));
    doc.add(std::move(r));
}

std::unique_ptr<Group> levels(int n, double size, double sc, double shift) {
    auto g = std::make_unique<Group>();
    auto rect = std::make_unique<Rect>(-size / 2.0, -size / 2.0, size, size);
    rect->setFill("url(#blue)");
    g->add(std::move(rect));

    auto circle = std::make_unique<Circle>(0.0, 0.0, 0.48 * size);
    circle->setFill("white");
    g->add(std::move(circle));

    if (n > 1) {
        auto child = levels(n - 1, size, sc, shift);
        child->setTransform(translate(shift, shift) + scale(sc));
        g->add(std::move(child));
    }
    return g;
}

void nested(SVGDocumentBuilder& doc, double w, double h) {
    int n = readNumber<int>("Уровни: ", 2, 50);
    double sc = readNumber<double>("Масштаб: ", 0.01, 0.99);
    double shift = readNumber<double>("Шаг сдвига: ", -1000.0, 1000.0);
    double dx = readCoord("dx: ");
    double dy = readCoord("dy: ");
    double angle = readNumber<double>("Угол: ", -3600.0, 3600.0);

    const std::vector<std::string> stops = {"#142951", "#2360ab", "#32c4b6"};
    std::ostringstream grad;
    grad << "    <linearGradient id=\"blue\" x2=\"100%\" y2=\"100%\">\n";
    for (size_t i = 0; i < stops.size(); ++i) {
        double offset = static_cast<double>(i) / static_cast<double>(stops.size() - 1);
        grad << "      <stop offset=\"" << num(offset) << "\" stop-color=\"" << stops[i] << "\"/>\n";
    }
    grad << "    </linearGradient>\n";
    doc.define(grad.str());

    double size = 0.72 * std::min(w, h);
    auto root = levels(n, size, sc, shift);
    root->setTransform(translate(w / 2.0 + dx, h / 2.0 + dy) + rotate(angle, 0.0, 0.0));
    doc.add(std::move(root));
}

void curve(SVGDocumentBuilder& doc) {
    std::string p0 = inputPoint("Начало");
    std::string c1 = inputPoint("C1");
    std::string c2 = inputPoint("C2");
    std::string cEnd = inputPoint("Конец C");
    std::string q1 = inputPoint("Q1");
    std::string qEnd = inputPoint("Конец Q");
    std::string lEnd = inputPoint("Конец линии");
    int closeFlag = readNumber<int>("Замкнуть? 1 да, 0 нет: ", 0, 1);
    double dash = readNumber<double>("Штрих: ", 0.0, 1000.0);
    double gap  = readNumber<double>("Пробел: ", 0.0, 1000.0);
    std::string linecap  = readChoice("Концы (round butt square): ", {"round", "butt", "square"});
    std::string linejoin = readChoice("Углы (round bevel miter): ", {"round", "bevel", "miter"});

    auto p = std::make_unique<Path>();
    p->moveTo(p0).cubicTo(c1, c2, cEnd).quadTo(q1, qEnd).lineTo(lEnd);
    if (closeFlag == 1) p->closePath();
    if (dash > 0.0 || gap > 0.0) {
        p->setDashArray(num(dash) + " " + num(gap));
    }
    p->setLineCap(linecap);
    p->setLineJoin(linejoin);
    p->setFill("none");
    p->setStroke("#184aa0");
    p->setStrokeWidth(5.0);
    doc.add(std::move(p));
}

void board(SVGDocumentBuilder& doc, double w, double h) {
    int rows = readNumber<int>("Строки: ", 1, 30);
    int cols = readNumber<int>("Столбцы: ", 1, 30);

    double s = 0.9 * std::min(w, 2.0 * h) * std::sqrt(2.0) / static_cast<double>(rows + cols);

    auto cellDef = std::make_unique<Rect>(0.0, 0.0, s, s);
    cellDef->setId("cell");
    doc.define(std::move(cellDef));

    auto whiteGroup = std::make_unique<Group>();
    whiteGroup->setFill("white");
    auto blackGroup = std::make_unique<Group>();
    blackGroup->setFill("black");

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            double x = static_cast<double>(j) * s;
            double y = static_cast<double>(i) * s;
            auto cell = std::make_unique<Use>("cell", x, y);
            if ((i + j) % 2 == 0) {
                whiteGroup->add(std::move(cell));
            } else {
                cell->setTransform(rotate(90.0, x + s / 2.0, y + s / 2.0));
                blackGroup->add(std::move(cell));
            }
        }
    }

    double k = std::cos(PI / 4.0);
    auto boardGroup = std::make_unique<Group>();
    boardGroup->setStroke("black");
    boardGroup->setTransform(
        matrix(k, 0.5 * k, -k, 0.5 * k, w / 2.0, h / 2.0) +
        translate(-static_cast<double>(cols) * s / 2.0, -static_cast<double>(rows) * s / 2.0)
    );
    boardGroup->add(std::move(whiteGroup));
    boardGroup->add(std::move(blackGroup));
    doc.add(std::move(boardGroup));
}

int main() {
    try {
        while (true) {
            std::cout << "\nГенератор SVG\n"
                      << "1. Прямоугольник\n"
                      << "2. Вложенные группы\n"
                      << "3. Кривые Безье\n"
                      << "4. Шахматная доска\n"
                      << "0. Выход\n";
            int choice = readNumber<int>("Пункт: ", 0, 4);
            if (choice == 0) break;

            double w = readPositive("Ширина холста: ");
            double h = readPositive("Высота холста: ");

            SVGDocumentBuilder builder;
            builder.canvas(w, h);

            if (choice == 1) rectangle(builder);
            else if (choice == 2) nested(builder, w, h);
            else if (choice == 3) curve(builder);
            else if (choice == 4) board(builder, w, h);

            std::string filename = readSvgFilename("Файл .svg: ");
            SVGDocument doc = builder.build();
            if (doc.save(filename)) {
                std::cout << "Сохранено: " << filename << "\n";
            } else {
                std::cout << "Ошибка записи\n";
            }
        }
    } catch (const EofInput&) {
        std::cout << "\nВвод завершён.\n";
    }
    return 0;
}
