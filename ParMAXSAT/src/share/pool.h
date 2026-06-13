#pragma once
#include "../utils/header.h"

class solution
{
public:
  vector<int> sol;
  long long obj;
  // long long diff;
  long long diff_unsat;
  int score;
  vector<double> clause_ratio;
  vector<int> unsat_idx;

  solution(
      const int *cur_slon, const long long _obj,
      const int num_vars, const vector<double> &_clause_ratio,
      int *softunsat_stack, int softunsat_stack_fill_pointer);

  int &operator[](int index);

  bool operator==(const solution &other) const;
};

class solution_pool
{
public:
  vector<solution> solutions;
  // vector<long long> temp_diff;
  vector<long long> temp_diff_unsat;
  vector<__int128_t> unsat_count;
  vector<int> focus_clause;
  __int128_t focus_clause_score;
  mutable boost::mutex mtx_pool;
  solution_pool();
  solution &operator[](int index);
  int size();
};