# Exact Smooth Term-Structure Estimation

Filipović & Willems (2018), [논문 PDF](https://arxiv.org/pdf/1606.03899#page=21) 21–22쪽의 표 1–3에서 추출했다. 표 1의 원출처는 James and Webber (2000), 표 2와 3은 Bloomberg다.

날짜는 YYYY-MM-DD, as_of는 관측일이다. C++에서 소수 금리로 변환할 때 _pct는 100으로, _bps는 10000으로 나눈다. 빈 필드는 미제시 값이므로 0으로 채우지 않는다.

- data/table1_uk_gilts.csv — 1996-09-04 영국 국채 9종. 연 쿠폰율과 다음 지급일, 만기일, 경과이자 포함 가격을 담았다.
- data/table2_usd_single_curve.csv — 2012-10-01 USD LIBOR 3건, 3M LIBOR 선물 5건, IRS 9건. 표의 T+2 기준 만기일을 유지했다. 선물 tenor는 기초금리 기간이고 IRS tenor는 계약 기간이다. futures_price는 가격 그대로다.
- data/table3_eur_multi_curve.csv — 2013-11-04 EONIA OIS 21건, 6M Euribor IRS 16건, 베이시스 각 14건, Euribor 현물 3건. 11Y와 12Y의 두 스프레드는 모두 공란이다.

## 표 3의 1M 베이시스

[5.3절](https://arxiv.org/pdf/1606.03899#page=15) 일부 본문과 표 3 캡션은 1M–6M으로 표기한다. 열 제목과 15쪽의 1M 선도곡선 추정 설명은 1M–3M으로 일치하므로 basis_1m_3m_bps로 저장했다.

PV_m(X)를 m개월 주기 지급일마다 연수 비율 × OIS 할인계수 × X를 합한 값으로 정의한다. 논문에 명시된 식은 다음과 같다.

    PV_6(F6) = PV_3(F3 + S36)

지급 빈도가 높은 쪽에 스프레드를 더한다. 본문의 1M–3M 지시에 같은 규칙을 적용하면 다음 식을 얻는다.

    PV_3(F3) = PV_1(F1 + S13)
    PV_1(F1) = PV_3(F3) - S13 × PV_1(1)

예를 들어 1Y의 S13은 8.90 / 10000이다. 이 해석은 논문의 재현 절차에 근거하며 원 Bloomberg 종목은 별도로 확인하지 않았다.
