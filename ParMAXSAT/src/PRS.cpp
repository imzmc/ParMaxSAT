#include "PRS.hpp"

std::atomic<int> terminated;

void *solve_worker(void *arg)
{
  basesolver *worker = (basesolver *)arg;
  Master *prs = worker->master;
  worker->read_file(prs->filename);
  worker->diversity();
  worker->init_sol();
  int res = worker->solve();
  if (res == 1)
  {
    terminated = 1;
    prs->terminate_workers();
  }
  return NULL;
}

void Master::init_workers()
{
  terminated = 0;
  for (int tid = 0; tid < OPT(nThreads); tid++)
  {
    basesolver *solver = new basesolver(tid, this);
    workers.push_back(solver);
  }
}

void Master::terminate_workers()
{
  for (int tid = 0; tid < OPT(nThreads); tid++)
    workers[tid]->terminate();
}

void Master::solve()
{
  printf("c -----------------solve start----------------------\n");
  printf("c %-10s\t%-40s\t%-20s\n", "Thread ID", "Obj Value", "Found Time");
  pthread_t *ptr = new pthread_t[OPT(nThreads)];
  for (int tid = 0; tid < OPT(nThreads); tid++)
    pthread_create(&ptr[tid], NULL, solve_worker, workers[tid]);

  while (!terminated)
  {
    usleep(100000);
    auto clk_now = chrono::high_resolution_clock::now();
    int solve_time = chrono::duration_cast<chrono::seconds>(clk_now - clk_st_global).count();
    if (solve_time >= OPT(cutoff))
    {
      terminated = 1;
      terminate_workers();
    }
  }
  printf("c -----------------ending solve----------------------\n");

  for (int i = 0; i < OPT(nThreads); i++)
    pthread_join(ptr[i], NULL);
  printf("c -----------------ending join----------------------\n");

  int winner_tid = -1;
  for (int tid = 0; tid < OPT(nThreads); tid++)
  {
    if (workers[tid]->feasible == false)
      continue;
    if (winner_tid == -1)
      winner_tid = tid;
    else if (workers[tid]->best_obj < workers[winner_tid]->best_obj ||
             workers[tid]->best_obj == workers[winner_tid]->best_obj &&
                 workers[tid]->best_time < workers[winner_tid]->best_time)
      winner_tid = tid;
  }
  if (winner_tid != -1)
  {
    printf("o winner thread is %d\no found time is %.3f seconds.\no best found objective value is %lld\n",
           winner_tid, workers[winner_tid]->best_time, workers[winner_tid]->best_obj);
    workers[winner_tid]->print_result();
    printf("o %lld %.3f\n", workers[winner_tid]->best_obj, workers[winner_tid]->best_time);
  }
  else
    printf("o no feasible solution found\n");
  delete[] ptr;
}

void Master::run()
{
  init_workers();
  solve();
}

Master::Master()
{
  filename = (char *)OPT(instance).c_str();
}

Master::~Master()
{
  for (int tid = 0; tid < workers.size(); tid++)
    delete (workers[tid]);
}
