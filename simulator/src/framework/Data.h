// Reads back what the programs have written, for analysis afterwards
#ifndef DATA_H
#define DATA_H
#include "Run.h"
#include <map>
#include <string>
#include <vector>

// Columns of numbers with names: series.dat, rdf.dat, autocorrelation.dat
class Table {
public:
    Table() = default;
    Table(std::vector<std::string> names, std::vector<std::vector<double>> columns);

    size_t rows() const { return _columns.empty() ? 0 : _columns.front().size(); }
    const std::vector<std::string>& names() const { return _names; }
    const std::vector<std::vector<double>>& columns() const { return _columns; }
    bool has(const std::string& name) const;

    // A column by its name
    const std::vector<double>& operator[](const std::string& name) const;

    // The entries of a column in the rows where another column is not zero
    std::vector<double> where(const std::string& flag, const std::string& name) const;

private:
    std::vector<std::string> _names;
    std::vector<std::vector<double>> _columns;
};

// A text file of numbers in columns: comma-separated with a line of names (series.csv),
// or separated by spaces with the names in a comment line (older .dat files)
Table readTable(const std::string& path);

// One run in summary.csv: its name, its method
struct Record {
    std::string name, method;
    std::map<std::string, double> values;

    bool has(const std::string& key) const { return values.count(key) > 0; }
    double operator[](const std::string& key) const;   // throws std::out_of_range naming the key
};

std::vector<Record> readSummaryTable(const std::string& path);
// The run of that name; throws std::out_of_range if there is none
const Record& find(const std::vector<Record>& records, const std::string& name);

// The atoms as writeConfiguration() left them in final.xyz
Snapshot readConfiguration(const std::string& path);

#endif
