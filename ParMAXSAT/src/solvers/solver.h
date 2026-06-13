#pragma once
#include "../utils/header.h"
#include "../utils/paras.h"

// Define a data structure for a literal.
struct lit
{
  int clause_num; // clause num, begin with 0
  int var_num;    // variable num, begin with 1
  bool sense;     // is 1 for true literals, 0 for false literals.
};

class ISDist
{
public:
  /*********** for parallel ****************/
  void *worker;
  int terminated;
  int tid;
  unsigned int seed;
  long long total_step = 0;
  char *file_name = NULL;
  vector<int> get_var;
  vector<double> clause_ratio;
  long long MNI = 0; // Max no improve steps
  void (*cbkUpdateSol)(void *_worker, const long long obj);
  void (*cbkUpdatePool)(
      void *_worker, const int *cur_soln,
      const long long obj, int num_var, const vector<double> &clause_ratio,
      int *softunsat_stack, int softunsat_stack_fill_pointer, long long *org_clause_weight);
  bool (*cbkGetSol)(void *_worker);
  bool (*cbkGetRatio)(void *_worker);
  ISDist();
  void settings();
  int build_instance(char *filename);
  int local_search_with_decimation();
  void simple_print();
  void print_best_solution();
  void free_memory();
  bool verify_sol();
  void div_param();
  double real_rand(double param, int type);

  /***********non-algorithmic information ****************/
  int problem_weighted;

  // size of the instance
  int num_vars;    // var index from 1 to num_vars
  int num_clauses; // clause index from 0 to num_clauses-1
  int num_hclauses;
  int num_sclauses;

  // steps and time
  int tries;
  int max_tries;
  unsigned int max_flips;
  unsigned int max_non_improve_flip;
  unsigned int step;

  /**********end non-algorithmic information*****************/
  /* literal arrays */
  lit **var_lit;         // var_lit[i][j] means the j'th literal of var i.
  int *var_lit_count;    // amount of literals of each var
  lit **clause_lit;      // clause_lit[i][j] means the j'th literal of clause i.
  int *clause_lit_count; // amount of literals in each clause

  /* Information about the variables. */
  double *score;
  long long *time_stamp;
  int **var_neighbor;
  int *var_neighbor_count;

  /* Information about the clauses */
  long long top_clause_weight;
  long long *org_clause_weight;
  double *clause_weight;
  double *tuned_org_clause_weight;
  double coe_tuned_weight;
  int *sat_count;
  int *sat_var;
  long long total_soft_length;
  long long total_hard_length;

  // original unit clause stack
  lit *unit_clause;
  int unit_clause_count;

  // unsat clauses stack
  int *hardunsat_stack;          // store the unsat clause number
  int *index_in_hardunsat_stack; // which position is a clause in the unsat_stack
  int hardunsat_stack_fill_pointer;

  int *softunsat_stack;          // store the unsat clause number
  int *index_in_softunsat_stack; // which position is a clause in the unsat_stack
  int softunsat_stack_fill_pointer;

  // good decreasing variables (dscore>0 and confchange=1)
  int *goodvar_stack;
  int goodvar_stack_fill_pointer;
  int *already_in_goodvar_stack;

  /* Information about solution */
  int *cur_soln; // the current solution, with 1's for True variables, and 0's for False variables
  int *best_soln;
  int best_soln_feasible; // when find a feasible solution, this is marked as 1.
  int local_soln_feasible;
  int hard_unsat_nb;
  long long soft_unsat_weight;
  long long opt_unsat_weight;

  // clause weighting
  int *large_weight_clauses;
  int large_weight_clauses_count;
  int large_clause_count_threshold;

  int *soft_large_weight_clauses;
  int *already_in_soft_large_weight_stack;
  int soft_large_weight_clauses_count;
  int soft_large_clause_count_threshold;

  // tem data structure used in algorithm
  int *best_array;
  int *temp_lit;

  // parameters used in algorithm
  float rwprob;
  float rdprob;
  float smooth_probability;
  float soft_smooth_probability;
  int hd_count_threshold;
  double h_inc;
  double s_inc;
  double softclause_weight_threshold;
  int coe_soft_clause_weight;
  // long long *soft_clause_weight_upper_bound;

  // function used in algorithm
  void allocate_memory();

  void increase_weights();
  void hard_increase_weights();

  void soft_increase_weights();
  void soft_increase_weights_large();
  void soft_increase_weights_small();
  void smooth_weights();
  void hard_smooth_weights();
  void soft_smooth_weights();
  void update_clause_weights();
  void unsat(int clause);
  void sat(int clause);
  void init(vector<int> &init_solution);
  void flip(int flipvar);
  int pick_var();
};

class Decimation
{
public:
  Decimation(lit **ls_var_lit, int *ls_var_lit_count, lit **ls_clause_lit, long long *ls_org_clause_weight, long long ls_top_clause_weight);

  void make_space(int max_c, int max_v);
  void free_memory();
  void init(int *ls_global_opt, lit *ls_unit_clause, int ls_unit_clause_count, int *ls_clause_lit_count);
  void push_unit_clause_to_queue(lit tem_l);
  void assign(int v, int sense);
  void remove_unassigned_var(int v);
  void hunit_propagation();
  void sunit_propagation();
  void random_propagation();
  void unit_prosess();
  bool choose_sense(int v);

  vector<int> fix;
  unsigned int seed;

  int num_vars;
  int num_clauses;

  long long *h_true_score;
  long long *h_false_score;
  long long *hscore;
  long long *s_true_score;
  long long *s_false_score;
  long long *sscore;

  lit **clause_lit;
  lit **var_lit;
  int *var_lit_count;

  int *global_opt;
  long long *org_clause_weight;
  long long top_clause_weight;

  lit *hunit_clause_queue;
  int *sense_in_hunit_clause_queue;
  int hunit_beg_pointer;
  int hunit_end_pointer;

  lit *sunit_clause_queue;
  int *sense_in_sunit_clause_queue;
  int sunit_beg_pointer;
  int sunit_end_pointer;

  int *unassigned_var;
  int *index_in_unassigned_var;
  int unassigned_var_count;

  int *clause_delete;
  int *clause_lit_count;
};