#include "basesolver.h"

void call_back_update_sol(void *_worker, const long long obj)
{
  basesolver *worker = (basesolver *)_worker;
  Master *master = worker->master;
  if (worker->feasible == false || worker->best_obj > obj)
  {
    worker->best_obj = obj;
    worker->feasible = true;
    auto now = chrono::high_resolution_clock::now();
    worker->best_time = chrono::duration_cast<chrono::milliseconds>(now - master->clk_st_global).count() / 1000.0;
    // printf("c %-10d\t%-40lld\t%-20f\n", worker->tid, worker->best_obj, worker->best_time);
  }
}

void call_back_update_pool(
    void *_worker, const int *cur_soln, const long long obj,
    const int num_vars, const vector<double> &clause_ratio,
    int *softunsat_stack, int softunsat_stack_fill_pointer, long long *org_clause_weight)
{
  basesolver *worker = (basesolver *)_worker;
  Master *master = worker->master;
  master->pool_update(
      cur_soln, obj, num_vars, clause_ratio,
      softunsat_stack, softunsat_stack_fill_pointer, org_clause_weight);
}

bool call_back_get_sol(void *_worker)
{
  basesolver *worker = (basesolver *)_worker;
  Master *master = worker->master;
  return master->get_sol(worker->solver);
}

bool call_back_get_ratio(void *_worker)
{
  basesolver *worker = (basesolver *)_worker;
  Master *master = worker->master;
  return master->get_ratio(worker->solver);
}

basesolver::basesolver(int _tid, Master *_master)
    : tid(_tid), master(_master), best_obj(value_MAX)
{
  solver = new ISDist();
  solver->worker = this;
  solver->cbkUpdateSol = call_back_update_sol;
  solver->cbkUpdatePool = call_back_update_pool;
  solver->cbkGetSol = call_back_get_sol;
  solver->cbkGetRatio = call_back_get_ratio;
  solver->terminated = 0;
  solver->seed = tid + OPT(nThreads) * OPT(seed);
  solver->tid = tid;
  this->feasible = false;
  this->seed = tid + OPT(nThreads) * OPT(seed);
}

void basesolver::read_file(char *filename)
{
  num_vars = solver->build_instance(filename);
  return;
}
void basesolver::diversity()
{
  return;
}

void basesolver::init_sol()
{
}

int basesolver::solve()
{
  solver->settings();
  solver->div_param();
  return solver->local_search_with_decimation();
}

void basesolver::terminate()
{
  solver->terminated = 1;
}

void basesolver::print_result()
{
  // solver->print_result();
}

basesolver::~basesolver()
{
  solver->free_memory();
  delete solver;
  master = nullptr;
  best_sol.clear();
}
