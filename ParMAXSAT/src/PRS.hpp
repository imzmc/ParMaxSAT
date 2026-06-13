#pragma once
#include "utils/header.h"
#include "utils/paras.h"
#include "workers/basesolver.h"
#include "share/pool.h"
#include "solvers/solver.h"
class basesolver;
class solution_pool;
class solution;
class ISDist;

class Master
{
public:
  char *filename;
  unsigned int Mseed = 1;
  vector<basesolver *> workers;
  solution_pool pool;
  double best_time;
  std::chrono::_V2::system_clock::time_point clk_st_global =
      chrono::high_resolution_clock::now();

  Master();
  ~Master();
  void init_workers();
  void run();
  void solve();
  void terminate_workers();

  void pool_update(
      const int *var, const long long obj,
      const int num_vars, const vector<double> &clause_ratio,
      int *softunsat_stack, int softunsat_stack_fill_pointer, long long *org_clause_weight);
  bool get_sol(ISDist *solver);
  bool get_ratio(ISDist *solver);
  void update_unsat(
      int *softunsat_stack, int softunsat_stack_fill_pointer, long long *org_clause_weight);
};