#pragma once
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

using namespace std::chrono;
using Real = long double;
struct Point { Real g, yield, forward; };
struct Quote { std::string id; int n; Real rate; };

sys_days date(std::string s) {
    int y,m,d;
    if (std::sscanf(s.c_str(), "%d-%d-%d", &y,&m,&d)!=3)
        throw std::runtime_error("Invalid date: "+s);
    year_month_day result{year(y),month(m),day(d)};
    if (!result.ok()) throw std::runtime_error(s);
    return result;
}

struct Market {
    std::map<std::string,sys_days> dates;
    std::vector<Quote> quotes;
    std::vector<std::string> ids;
    std::map<std::string,int> index;

    explicit Market(const std::string& path) {
        std::ifstream file(path);
        std::string line;
        if (!getline(file,line)) throw std::runtime_error("Cannot read "+path);
        dates["0"]=date("2012-10-03");
        dates["T0"]=date("2012-12-19");
        while (getline(file,line)) {
            std::istringstream row(line);
            std::string asof,id,type,tenor,end,rate,price;
            for(auto field:{&asof,&id,&type,&tenor,&end,&rate,&price})
                getline(row,*field,',');
            if(asof!="2012-10-01" || dates.contains(id) || id.size()<2)
                throw std::runtime_error("Unexpected Table 2 row: "+line);
            bool future=type=="LIBOR_FUTURE";
            if(id[0]!=(future?'T':type=="IRS"?'U':type=="LIBOR"?'S':'?'))
                throw std::runtime_error("Instrument mismatch: "+id);
            dates[id]=date(end);
            quotes.push_back({id,std::stoi(id.substr(1)),
                              future ? 1-stold(price)/100 : stold(rate)/100});
        }
        // Fill missing annual dates, retaining all quoted maturities.
        for(int i=1;i<=30;++i) {
            sys_days d=year(2012+i)/October/3;
            while(weekday(d)==Saturday || weekday(d)==Sunday) d+=days(1);
            dates.try_emplace(U(i),d);
        }
        for(auto& [id,d]:dates) ids.push_back(id);
        std::sort(ids.begin(),ids.end(),[&](auto a,auto b){return dates.at(a)<dates.at(b);});
        if(ids.size()!=40 || quotes.size()!=17) throw std::runtime_error("Expected Table 2");
        for(int i=0;i<40;++i) index[ids[i]]=i;
    }
    static std::string U(int i) {return i ? "U"+std::to_string(i) : "0";}
    static std::string T(int i) {return "T"+std::to_string(i);}
    Real time(std::string id) const {return (dates.at(id)-dates.at("0")).count()/365.L;}
    Real delta(std::string a,std::string b) const {return (dates.at(b)-dates.at(a)).count()/360.L;}
    Real fixed(int i) const {return time(U(i))-time(U(i-1));}
};
