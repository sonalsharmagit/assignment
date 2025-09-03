#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <map>
#include <json/json.h>  // sudo apt-get install libjsoncpp-dev
#include <boost/multiprecision/cpp_int.hpp>

using namespace std;
using namespace boost::multiprecision;

cpp_int gcd(cpp_int a, cpp_int b) {
    if (a < 0) a = -a;
    if (b < 0) b = -b;
    while (b != 0) {
        cpp_int temp = a % b;
        a = b;
        b = temp;
    }
    return a;
}

class Fraction {
private:
    cpp_int numerator, denominator;
    
    void reduce() {
        if (denominator == 0) {
            throw runtime_error("Division by zero");
        }
        if (denominator < 0) {
            numerator = -numerator;
            denominator = -denominator;
        }
        cpp_int g = gcd(numerator, denominator);
        numerator /= g;
        denominator /= g;
    }
    
public:
    Fraction(cpp_int n = 0, cpp_int d = 1) : numerator(n), denominator(d) {
        reduce();
    }
    
    Fraction operator+(const Fraction& other) const {
        return Fraction(numerator * other.denominator + other.numerator * denominator,
                       denominator * other.denominator);
    }
    
    Fraction operator*(const Fraction& other) const {
        return Fraction(numerator * other.numerator, denominator * other.denominator);
    }
    
    Fraction operator/(const Fraction& other) const {
        if (other.numerator == 0) {
            throw runtime_error("Division by zero");
        }
        return Fraction(numerator * other.denominator, denominator * other.numerator);
    }
    
    bool isInteger() const {
        return denominator == 1;
    }
    
    cpp_int toInteger() const {
        if (!isInteger()) {
            throw runtime_error("Fraction is not an integer");
        }
        return numerator;
    }
    
    string toString() const {
        if (isInteger()) {
            return numerator.str();
        }
        return numerator.str() + "/" + denominator.str();
    }
};

cpp_int decodeValue(const string& value, int base) {
    cpp_int result = 0;
    cpp_int baseMultiplier = 1;
    
    for (int i = value.length() - 1; i >= 0; i--) {
        char c = value[i];
        int digit;
        
        if (c >= '0' && c <= '9') {
            digit = c - '0';
        } else if (c >= 'a' && c <= 'z') {
            digit = 10 + (c - 'a');
        } else if (c >= 'A' && c <= 'Z') {
            digit = 10 + (c - 'A');
        } else {
            throw runtime_error("Invalid character: " + string(1, c));
        }
        
        if (digit >= base) {
            throw runtime_error("Digit " + to_string(digit) + " invalid for base " + to_string(base));
        }
        
        result += digit * baseMultiplier;
        baseMultiplier *= base;
    }
    
    return result;
}

struct Point {
    cpp_int x, y;
    Point(cpp_int x, cpp_int y) : x(x), y(y) {}
};

Fraction lagrangeAtZero(const vector<Point>& points) {
    Fraction result(0);
    
    for (size_t i = 0; i < points.size(); i++) {
        Fraction term(points[i].y);
        
        for (size_t j = 0; j < points.size(); j++) {
            if (i != j) {
                Fraction numerator(-points[j].x);
                Fraction denominator(points[i].x - points[j].x);
                term = term * numerator / denominator;
            }
        }
        
        result = result + term;
    }
    
    return result;
}

int main(int argc, char* argv[]) {
    string filename = (argc > 1) ? argv[1] : "input.json";
    
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: Cannot open file " << filename << endl;
        return 1;
    }
    
    Json::Value root;
    Json::Reader reader;
    
    if (!reader.parse(file, root)) {
        cerr << "Error: Failed to parse JSON" << endl;
        return 1;
    }
    
    int k = root["keys"]["k"].asInt();
    vector<Point> points;
    
    for (auto it = root.begin(); it != root.end(); ++it) {
        string key = it.key().asString();
        if (key == "keys") continue;
        
        Json::Value point = *it;
        int base = point["base"].asInt();
        string value = point["value"].asString();
        
        cpp_int x(key);
        cpp_int y = decodeValue(value, base);
        
        points.emplace_back(x, y);
    }
    
    // Sort points by x coordinate
    sort(points.begin(), points.end(), [](const Point& a, const Point& b) {
        return a.x < b.x;
    });
    
    // Take first k points
    vector<Point> selectedPoints(points.begin(), points.begin() + k);
    
    Fraction secret = lagrangeAtZero(selectedPoints);
    
    if (secret.isInteger()) {
        cout << secret.toInteger() << endl;
    } else {
        cout << secret.toString() << endl;
    }
    
    return 0;
}

// Compilation:
// g++ -std=c++17 -O2 shamir.cpp -ljsoncpp -lboost_system -o shamir
// Usage: ./shamir input.json