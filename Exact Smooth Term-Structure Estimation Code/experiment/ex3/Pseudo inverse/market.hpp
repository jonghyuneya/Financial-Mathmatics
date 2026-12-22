#pragma once
#include <array>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

using Real = long double;
using Quotes = std::map<int,Real>; // maturity in months, 0 denotes O/N
struct Market {
    Quotes ois, irs, basis36, basis13, spot;

    explicit Market(const std::string& path) {
        std::ifstream in(path);
        std::string line;
        if (!getline(in,line)) throw std::runtime_error("Cannot read "+path);
        while (getline(in,line)) {
            if (!line.empty() && line.back()=='\r') line.pop_back();
            if (line.empty()) continue;
            std::istringstream row(line);
            std::string date,tenor;
            getline(row,date,',');
            getline(row,tenor,',');
            if (date!="2013-11-04" || tenor.empty())
                throw std::runtime_error("Unexpected Table 3 row: "+line);
            int n=tenor=="O/N" ? 0 : std::stoi(tenor)*(tenor.back()=='Y'?12:1);
            for (Quotes* q:{&ois,&irs,&basis36,&basis13,&spot}) {
                std::string field;
                getline(row,field,',');
                if (field.empty()) continue;
                Real scale=(q==&basis36 || q==&basis13)?10000.L:100.L;
                q->emplace(n,std::stold(field)/scale);
            }
        }
        if (ois.size()!=21 || irs.size()!=16 || basis36.size()!=14 ||
            basis13.size()!=14 || spot.size()!=3)
            throw std::runtime_error("Incomplete Table 3");
    }
};
