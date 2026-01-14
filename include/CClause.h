#pragma once
#include <iostream>
#include <vector>

#include "clause.h"
using namespace std;
class CClause {
    public:
        clause poly_clause;
        vector<int64_t> plain_clause;
        CClause() {}
        CClause(clause _poly_clause, vector<int64_t> _plain_clause)
            : poly_clause(_poly_clause), plain_clause(_plain_clause) {}
        friend ostream& operator<<(ostream& os, const CClause& clause) {
            for (const auto& lit : clause.plain_clause) os << lit << " ";
            return os;
        }
    };

