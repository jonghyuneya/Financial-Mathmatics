#pragma once
#include "market.hpp"
#include <Eigen/Dense>
#include <algorithm>
#include <cmath>

using Matrix = Eigen::MatrixX<Real>;
using Vector = Eigen::VectorX<Real>;

struct Curve {
    Vector x,p,z;
    Matrix C,A;
    Curve(int rows,int cols): x(cols),p(rows),C(Matrix::Zero(rows,cols)),A(cols,cols) {}

    static Real phi(Real t,Real u) {
        Real h=std::min(t,u);
        return 1+t*u*(1+h/2)-h*h*h/6;
    }
    void solve() {
        for (int i=0;i<x.size();++i)
            for (int j=0;j<x.size();++j) A(i,j)=phi(x(i),x(j));
        Matrix B=C*A*C.transpose();
        Eigen::LLT<Matrix> factor(B);
        if (factor.info()!=Eigen::Success) throw std::runtime_error("Cholesky failed");
        z=C.transpose()*factor.solve(p);
    }
    Real operator()(Real t) const {
        Real value=0;
        for (int i=0;i<x.size();++i) value+=z(i)*phi(t,x(i));
        return value;
    }
    Real derivative(Real t) const {
        Real value=0;
        for (int i=0;i<x.size();++i) {
            Real h=std::min(t,x(i));
            value+=z(i)*(x(i)*(1+h)-h*h/2);
        }
        return value;
    }
};

inline Curve discount_curve(const Market& m) {
    // Origin, overnight, four short maturities, then 30 annual payments.
    Curve d(1+m.ois.size(),36);
    d.x.head(6)<<0,1.L/365,1.L/12,3.L/12,6.L/12,9.L/12;
    for (int y=1;y<=30;++y) d.x(5+y)=y;
    d.p.setOnes();
    d.C(0,0)=1;
    int row=0;
    for (auto [months,r]:m.ois) {
        ++row;
        if (months<12) {
            d.C(row,row)=1+r*d.x(row);
        } else {
            int years=months/12;
            d.C.row(row).segment(6,years).setConstant(r);
            d.C(row,5+years)+=1;
        }
    }
    d.solve();
    return d;
}

// The longer leg is already known. For the 6M IRS it is the annual fixed leg.
inline Curve forward_curve(const Market& m,int k,const Curve& discount,
                           const Curve* longer=nullptr) {
    const Quotes& quotes=k==6?m.irs:(k==3?m.basis36:m.basis13);
    Curve f(1+quotes.size(),360/k);
    Vector weights(f.x.size());
    for (int i=0;i<f.x.size();++i) {
        f.x(i)=(i+1)*k/12.L;
        weights(i)=k/12.L*discount(f.x(i));
    }
    f.C(0,0)=1;
    f.p(0)=m.spot.at(k);
    int row=0;
    int step=k==6?12:(k==3?6:3);
    for (auto [months,quote]:quotes) {
        ++row;
        int n=months/k;
        f.C.row(row).head(n)=weights.head(n).transpose();
        Real pv=0;
        for (int j=step;j<=months;j+=step) {
            Real t=j/12.L;
            Real rate=longer?(*longer)(t):quote;
            pv+=step/12.L*discount(t)*rate;
        }
        // Spread is paid on the higher-frequency leg.
        f.p(row)=longer?pv-quote*weights.head(n).sum():pv;
    }
    f.solve();
    return f;
}
