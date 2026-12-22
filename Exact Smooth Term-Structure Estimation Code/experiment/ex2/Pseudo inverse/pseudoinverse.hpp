#pragma once
#include "../traditional bootstrap/market.hpp"
#include <Eigen/Dense>

struct Pseudoinverse {
    using Matrix=Eigen::MatrixX<long double>;
    using Vector=Eigen::VectorX<long double>;
    Matrix C=Matrix::Zero(18,40), A{40,40};
    Vector p=Vector::Ones(18), x{40}, z;

    static Real phi(Real t,Real u) {
        Real h=std::min(t,u);
        return 1-h*h*h/6+t*u*(1+h/2);
    }
    explicit Pseudoinverse(const Market& m) {
        for(int j=0;j<40;++j) x(j)=m.time(m.ids[j]);
        for(int i=0;i<40;++i)
            for(int j=0;j<40;++j) A(i,j)=phi(x(i),x(j));
        C(0,0)=1;
        int row=0;
        for(auto [id,i,r]:m.quotes) {
            ++row;
            int col=m.index.at(id);
            C(row,col)=1;
            if(id[0]=='U') {
                for(int j=1;j<=i;++j) C(row,m.index.at(m.U(j)))+=r*m.fixed(j);
            } else {
                auto start=id[0]=='T'?m.T(i-1):std::string("0");
                C(row,col)+=r*m.delta(start,id);
                if(id[0]=='T') {
                    p(row)=0;
                    C(row,m.index.at(start))=-1;
                }
            }
        }
        // Theorem 3.2. Solve the SPD system without forming its inverse.
        Matrix B=C*A*C.transpose();
        Eigen::LLT<Matrix> factor(B);
        if(factor.info()!=Eigen::Success) throw std::runtime_error("Cholesky failed");
        z=C.transpose()*factor.solve(p);
    }
    Point operator()(Real t) const {
        Real g=0,dg=0;
        for(int i=0;i<x.size();++i) {
            Real u=x(i), h=std::min(t,u);
            g+=z(i)*phi(t,u);
            dg+=z(i)*(u+u*h-h*h/2);
        }
        return {g,t==0?-dg/g:-std::log(g)/t,-dg/g};
    }
};
