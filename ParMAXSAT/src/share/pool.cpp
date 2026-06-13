#include "pool.h"
#include "../PRS.hpp"

solution::solution(
    const int *cur_soln, const long long _obj,
    const int num_vars, const vector<double> &_clause_ratio,
    int *softunsat_stack, int softunsat_stack_fill_pointer)
    : obj(_obj)
{
  // diff = 0;
  diff_unsat = 0;
  sol.resize(num_vars + 1, 0);
  clause_ratio.resize(_clause_ratio.size());
  clause_ratio.assign(_clause_ratio.begin(), _clause_ratio.end());
  unsat_idx.resize(_clause_ratio.size(), 0);
  for (int i = 0; i < softunsat_stack_fill_pointer; ++i)
    unsat_idx[softunsat_stack[i]] = 1;
  for (int v = 1; v <= num_vars; ++v)
    sol[v] = cur_soln[v];
}

int &solution::operator[](int index)
{
  return sol[index];
}

bool solution::operator==(const solution &other) const
{
  if (other.obj != obj || sol.size() != other.sol.size())
    return false;
  for (int i = 1; i < sol.size(); i++)
    if (sol[i] != other.sol[i])
      return false;
  return true;
}

solution_pool::solution_pool()
{
  // temp_diff.resize(OPT(pool_size) + 1, 0);
  temp_diff_unsat.resize(OPT(pool_size) + 1, 0);
  focus_clause_score = -1;
}

solution &solution_pool::operator[](int index)
{
  return solutions[index];
}

int solution_pool::size()
{
  return solutions.size();
}

void Master::update_unsat(int *softunsat_stack, int softunsat_stack_fill_pointer, long long *org_clause_weight)
{
  for (int i = 0; i < softunsat_stack_fill_pointer; ++i)
  {
    int c = softunsat_stack[i];
    pool.unsat_count[c] += org_clause_weight[c];
    if (pool.unsat_count[c] > pool.focus_clause_score)
      pool.focus_clause_score = pool.unsat_count[c];
  }
}

void Master::pool_update(
    const int *cur_soln, const long long obj,
    const int num_vars, const vector<double> &clause_ratio,
    int *softunsat_stack, int softunsat_stack_fill_pointer, long long *org_clause_weight)
{
  boost::mutex::scoped_lock lock(pool.mtx_pool);
  solution sol(
      cur_soln, obj, num_vars, clause_ratio,
      softunsat_stack, softunsat_stack_fill_pointer);
  if (OPT(pool_size) < 1)
    return;
  if (pool.unsat_count.size() == 0)
    pool.unsat_count.resize(clause_ratio.size(), 0);
  if (pool.size() == 0)
  {
    pool.solutions.push_back(sol);
    if (OPT(fucos) == 1)
      update_unsat(softunsat_stack, softunsat_stack_fill_pointer, org_clause_weight);
    return;
  }
  for (auto &s : pool.solutions)
    if (sol == s)
      return;
  pool.solutions.push_back(sol);
  int pre_size = pool.size() - 1;
  int new_idx = pool.size() - 1;
  // pool.temp_diff[new_idx] = 0;
  pool.temp_diff_unsat[new_idx] = 0;
  for (int i = 0; i < pre_size; i++)
  {
    // pool.temp_diff[i] = pool[i].diff;
    pool.temp_diff_unsat[i] = pool[i].diff_unsat;
    // long long new_diff = 0;
    long long new_diff_unsat = 0;
    // for (int j = 1; j <= num_vars; j++)
    //   new_diff += pool[i][j] != cur_soln[j];
    for (int c = 0; c < pool[i].unsat_idx.size(); c++)
      new_diff_unsat += pool[i].unsat_idx[c] != pool[new_idx].unsat_idx[c];
    // pool.temp_diff[i] += new_diff;
    pool.temp_diff_unsat[i] += new_diff_unsat;
    // pool.temp_diff[new_idx] += new_diff;
    pool.temp_diff_unsat[new_idx] += new_diff_unsat;
  }
  if (pool.size() <= OPT(pool_size))
  {
    for (int i = 0; i < pool.size(); i++)
    {
      // pool[i].diff = pool.temp_diff[i];
      pool[i].diff_unsat = pool.temp_diff_unsat[i];
    }
    if (OPT(fucos) == 1)
      update_unsat(softunsat_stack, softunsat_stack_fill_pointer, org_clause_weight);
    return;
  }
  int worst_score, worst_index = -1;
  for (int i = 0; i < pool.size(); ++i)
  {
    int obj_rank = 1, /*diff_rank = 1,*/ diff_unsat_rank = 1;
    for (int j = 0; j < pool.size(); ++j)
    {
      if (i == j)
        continue;
      obj_rank += (pool[i].obj < pool[j].obj);
      // diff_rank += (pool.temp_diff[i] > pool.temp_diff[j]);
      diff_unsat_rank += (pool.temp_diff_unsat[i] > pool.temp_diff_unsat[j]);
    }
    // pool[i].score =
    //     diff_unsat_rank * OPT(rank_clause) + diff_rank * OPT(rank_var) +
    //     obj_rank * (100 - OPT(rank_var) - OPT(rank_clause)); // max is better
    pool[i].score =
        diff_unsat_rank * OPT(rank_clause) + obj_rank * (100 - OPT(rank_clause));
    if (worst_index == -1 || pool[i].score < worst_score)
    {
      worst_index = i;
      worst_score = pool[i].score;
    }
  }
  if (worst_index != new_idx)
  {
    for (int i = 0; i < pool.size(); i++)
    {
      if (i == worst_index)
        continue;
      // long long del_diff = 0;
      long long del_diff_unsat = 0;
      // for (int j = 1; j <= num_vars; j++)
      //   del_diff += pool[i][j] != pool[worst_index][j];
      for (int c = 0; c < pool[i].unsat_idx.size(); c++)
        del_diff_unsat += pool[i].unsat_idx[c] != pool[worst_index].unsat_idx[c];
      // pool.temp_diff[i] -= del_diff;
      pool.temp_diff_unsat[i] -= del_diff_unsat;
      // pool[i].diff = pool.temp_diff[i];
      pool[i].diff_unsat = pool.temp_diff_unsat[i];
    }
    pool[worst_index].obj = obj;
    // pool[worst_index].diff = pool[new_idx].diff;
    pool[worst_index].diff_unsat = pool[new_idx].diff_unsat;
    pool[worst_index].clause_ratio.assign(clause_ratio.begin(), clause_ratio.end());
    pool[worst_index].unsat_idx.assign(pool[new_idx].unsat_idx.begin(), pool[new_idx].unsat_idx.end());
    for (size_t idx = 1; idx <= num_vars; idx++)
      pool[worst_index][idx] = cur_soln[idx];
    if (OPT(fucos) == 1)
      update_unsat(softunsat_stack, softunsat_stack_fill_pointer, org_clause_weight);
  }
  pool.solutions.pop_back();
  return;
}

bool Master::get_sol(ISDist *solver)
{
  boost::mutex::scoped_lock lock(pool.mtx_pool);
  if (pool.size() == 0)
    return false;
  int idx = rand_r(&Mseed) % pool.size();
  vector<int> &get_var = solver->get_var;
  get_var.clear();
  const int *cur_soln = solver->cur_soln;
  for (int v = 1; v <= solver->num_vars; ++v)
  {
    if (cur_soln[v] != pool[idx][v])
      get_var.push_back(v);
  }
  return true;
}

bool Master::get_ratio(ISDist *solver)
{
  boost::mutex::scoped_lock lock(pool.mtx_pool);
  if (pool.size() == 0)
    return false;
  int idx = rand_r(&Mseed) % pool.size();
  vector<double> &clause_ratio = solver->clause_ratio;
  for (int c = 0; c < solver->num_clauses; ++c)
  {
    clause_ratio[c] = pool[idx].clause_ratio[c];
    if (rand_r(&Mseed) % 100 < OPT(m_prop))
      clause_ratio[c] = solver->real_rand(clause_ratio[c], 2);
  }
  if (OPT(fucos) == 1)
  {
    if (pool.focus_clause.size() == 0 ||
        pool.unsat_count[pool.focus_clause[0]] != pool.focus_clause_score)
    {
      pool.focus_clause.clear();
      for (int c = 0; c < solver->num_clauses; ++c)
        if (pool.focus_clause_score == pool.unsat_count[c])
          pool.focus_clause.push_back(c);
    }
    for (int c : pool.focus_clause)
      clause_ratio[c] = solver->real_rand(clause_ratio[c], 3);
  }
  return true;
}