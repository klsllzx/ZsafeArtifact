//
// Created by anonymized on 12/7/21.
//
#pragma once
#include "emp-zk/emp-zk.h"
#include "emp-zk/extensions/ram-zk/ostriple.h"
#include <NTL/GF2EX.h>
#include <NTL/GF2E.h>
#include <NTL/GF2EXFactoring.h>
#include "emp-zk/emp-vole-f2k/base_svole.h"

using namespace emp;
using namespace NTL;


#define VAL_SZ 61
#define BOUND_SZ 30
extern int DEGREE;
extern SVoleF2k<BoolIO<NetIO>> *svole;
extern F2kOSTriple<BoolIO<NetIO>>* ostriple;
extern BoolIO<NetIO>* io;
extern uint64_t constant;
extern block *pdata;
extern block *pmac;
extern uint64_t data_mac_pointer;
extern int port, party;
extern string working_dir;
extern string base_name;
extern int max_cls_width;

