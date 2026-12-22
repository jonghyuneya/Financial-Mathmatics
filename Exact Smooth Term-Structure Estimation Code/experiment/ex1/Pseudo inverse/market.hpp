#pragma once
#include <chrono>
#include <cstdio>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

using Real=long double;
using namespace std::chrono;
inline year_month_day date(const std::string& s) {
    int y,m,d;
    if (std::sscanf(s.c_str(),"%d-%d-%d",&y,&m,&d)!=3)
        throw std::runtime_error(s);
    year_month_day result{year(y),month(m),day(d)};
    if (!result.ok()) throw std::runtime_error(s);
    return result;
}

struct Bond {
    Real price;
    std::map<sys_days,Real> payments;
};

struct Market {
    sys_days today=date("1996-09-04");
    std::vector<Bond> bonds;
    std::map<sys_days,int> index{{today,0}};

    explicit Market(const std::string& path) {
        std::ifstream in(path);
        std::string line;
        if (!getline(in,line)) throw std::runtime_error("Cannot read "+path);
        while (getline(in,line)) {
            std::istringstream row(line);
            std::string asof,id,coupon,next,end,price;
            for (auto field:{&asof,&id,&coupon,&next,&end,&price})
                if (!getline(row,*field,',')) throw std::runtime_error(line);
            auto first=date(next), last=date(end);
            if (sys_days(date(asof))!=today || sys_days(first)<=today ||
                first>last || std::stoul(id)!=bonds.size()+1)
                throw std::runtime_error(line);
            Bond b{std::stold(price),{}};
            for (auto d=first;d<=last;d+=months(6)) {
                if (!d.ok()) throw std::runtime_error(line);
                index.emplace(d,0);
                b.payments[d]=std::stold(coupon)/2;
            }
            b.payments.at(last)+=100;
            bonds.push_back(b);
        }
        if (bonds.size()!=9) throw std::runtime_error("Expected nine gilts");
        int col=0;
        for (auto& [d,j]:index) j=col++;
    }
};
