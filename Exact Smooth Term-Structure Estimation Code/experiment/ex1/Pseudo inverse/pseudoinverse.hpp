#pragma once
#include "market.hpp"
#include <Eigen/Dense>
#include <algorithm>
#include <cmath>

using Matrix=Eigen::MatrixX<Real>;
using Vector=Eigen::VectorX<Real>;
constexpr Real half_spread=0.005L/2;
constexpr Real short_rate=0.055L;

// Eq. (8): minimize p'Qp over the nine dirty prices only.
// Exact one-dimensional minimization followed by projection onto the box.
inline Vector optimal_prices(const Vector& mid,const Matrix& Q,int bonds) {
    Vector p=mid;
    for (int sweep=0;sweep<100000;++sweep) {
        for (int i=1;i<=bonds;++i) {
            Real trial=p(i)-Q.row(i).dot(p)/Q(i,i);
            p(i)=std::clamp(trial,mid(i)*(1-half_spread),mid(i)*(1+half_spread));
        }
        Real residual=0;
        for (int i=1;i<=bonds;++i) {
            Real gradient=Q.row(i).dot(p);
            if (p(i)==mid(i)*(1-half_spread)) gradient=std::min(gradient,0.L);
            if (p(i)==mid(i)*(1+half_spread)) gradient=std::max(gradient,0.L);
            residual=std::max(residual,std::abs(gradient));
        }
        if (residual<1e-14L) return p;
    }
    throw std::runtime_error("Box optimization failed to converge");
}

struct Fit {
    bool fixed;
    Vector x,p,z;
    Matrix C,A;
    static Real phi(Real t,Real u) {
        Real h=std::min(t,u);
        return 1+t*u*(1+h/2)-h*h*h/6;
    }
    static Real psi(Real t) { return t; }

    Fit(const Market& m,bool optimize,bool fix):fixed(fix) {
        int n=m.index.size(), b=m.bonds.size();
        x.resize(n);
        C=Matrix::Zero(1+b+fixed,n+fixed);
        p=Vector::Ones(C.rows());
        A.resize(C.cols(),C.cols());
        for (auto [day,j]:m.index) x(j)=(day-m.today).count()/365.L;
        C(0,0)=1;
        for (int i=1;i<=b;++i) {
            p(i)=m.bonds[i-1].price;
            for (auto [day,amount]:m.bonds[i-1].payments)
                C(i,m.index.at(day))=amount;
        }
        for (int i=0;i<n;++i)
            for (int j=0;j<n;++j) A(i,j)=phi(x(i),x(j));
        if (fixed) {
            // Eq. (7): augment the basis with psi(t)=t for g'(0)=-r.
            C(b+1,n)=1;
            p(b+1)=-short_rate;
            for (int i=0;i<n;++i) A(i,n)=A(n,i)=psi(x(i));
            A(n,n)=1;
        }
        Matrix B=C*A*C.transpose();
        Eigen::LLT<Matrix> factor(B);
        if (factor.info()!=Eigen::Success) throw std::runtime_error("Cholesky failed");
        if (optimize) {
            Matrix Q=factor.solve(Matrix::Identity(B.rows(),B.cols()));
            p=optimal_prices(p,Q,b);
        }
        z=C.transpose()*factor.solve(p);
    }

    std::array<Real,3> operator()(Real t) const {
        Real extra=fixed?z(x.size()):0;
        Real g=extra*psi(t), dg=extra;
        for (int i=0;i<x.size();++i) {
            Real h=std::min(t,x(i));
            g+=z(i)*phi(t,x(i));
            dg+=z(i)*(x(i)*(1+h)-h*h/2);
        }
        if (!(g>0)) throw std::runtime_error("Non-positive discount factor");
        Real forward=-dg/g;
        return {g,t==0?forward:-std::log(g)/t,forward};
    }
};
