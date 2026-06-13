#pragma once
#include <chrono>
#include "../PRS.hpp"
#include "../solvers/solver.h"
#include "utils/header.h"

class Master;

class basesolver
{
public:
  int tid;
  unsigned int seed;
  long long best_obj;
  double best_time;
  Master *master;
  vector<int> best_sol;
  bool feasible;
  ISDist *solver;
  int num_vars;

  void read_file(char *filename);
  void diversity();
  int solve();
  void terminate();
  void init_sol();
  void print_result();
  basesolver(int _tid, Master *_master);
  ~basesolver();
  friend void call_back_update_sol(void *_worker, const long long obj);
  friend void call_back_update_pool(
      void *_worker, const int *cur_soln, const long long obj,
      const int num_vars, const vector<double> &clause_ratio,
      int *softunsat_stack, int softunsat_stack_fill_pointer, long long *org_clause_weight);
  friend bool call_back_get_sol(void *_worker);
  friend bool call_back_get_ratio(void *_worker);
};