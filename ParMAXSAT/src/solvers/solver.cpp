#include "solver.h"

int ISDist::local_search_with_decimation()
{
	Decimation deci(var_lit, var_lit_count, clause_lit,
									org_clause_weight, top_clause_weight);
	deci.make_space(num_clauses, num_vars);

	opt_unsat_weight = __LONG_LONG_MAX__;
	for (tries = 1; tries < max_tries; ++tries)
	{
		deci.init(best_soln, unit_clause,
							unit_clause_count, clause_lit_count);
		deci.seed = seed;
		deci.unit_prosess();
		init(deci.fix);

		long long local_opt = __LONG_LONG_MAX__;
		max_flips = max_non_improve_flip;
		for (step = 1; step < max_flips; ++step)
		{
			if (terminated)
				return 0;
			if (hard_unsat_nb == 0)
			{
				local_soln_feasible = 1;
				if (local_opt > soft_unsat_weight)
				{
					local_opt = soft_unsat_weight;
					max_flips = step + max_non_improve_flip;
				}
				if (soft_unsat_weight < opt_unsat_weight)
				{
					opt_unsat_weight = soft_unsat_weight;
					for (int v = 1; v <= num_vars; ++v)
						best_soln[v] = cur_soln[v];
					MNI = 0;
					cbkUpdateSol(worker, opt_unsat_weight);
					cbkUpdatePool(
							worker, cur_soln, opt_unsat_weight, num_vars,
							clause_ratio, softunsat_stack, softunsat_stack_fill_pointer, org_clause_weight);
					if (opt_unsat_weight == 0)
						return 1;
				}
				if (best_soln_feasible == 0)
					best_soln_feasible = 1;
			}
			int flipvar = pick_var();
			flip(flipvar);
			time_stamp[flipvar] = step;
			total_step++;
			MNI++;
			if (MNI % OPT(sol_period) == 0 && OPT(sol_period) != -1)
			{
				cbkGetSol(worker);
				for (int i = 0; i < get_var.size(); i++)
				{
					int temp_var = get_var[i];
					flip(temp_var);
					time_stamp[temp_var] = step;
				}
				get_var.clear();
			}
			if (MNI % OPT(ratio_period) == 0 && OPT(ratio_period) != -1)
			{
				cbkGetRatio(worker);
				break;
			}
		}
	}
	return 0;
}

void ISDist::flip(int flipvar)
{
	int i, v, c;
	int index;
	lit *clause_c;

	double org_flipvar_score = score[flipvar];
	cur_soln[flipvar] = 1 - cur_soln[flipvar];

	for (i = 0; i < var_lit_count[flipvar]; ++i)
	{
		c = var_lit[flipvar][i].clause_num;
		clause_c = clause_lit[c];

		if (cur_soln[flipvar] == var_lit[flipvar][i].sense)
		{
			++sat_count[c];
			if (sat_count[c] == 2) // sat_count from 1 to 2
			{
				score[sat_var[c]] += clause_ratio[c] * clause_weight[c];
				if (score[sat_var[c]] > 0 && -1 == already_in_goodvar_stack[sat_var[c]])
				{
					already_in_goodvar_stack[sat_var[c]] = goodvar_stack_fill_pointer;
					mypush(sat_var[c], goodvar_stack);
				}
			}
			else if (sat_count[c] == 1) // sat_count from 0 to 1
			{
				sat_var[c] = flipvar; // record the only true lit's var
				for (lit *p = clause_c; (v = p->var_num) != 0; p++)
				{
					score[v] -= clause_ratio[c] * clause_weight[c];
					if (score[v] <= 0 && -1 != already_in_goodvar_stack[v])
					{
						int index = already_in_goodvar_stack[v];
						int last_v = mypop(goodvar_stack);
						goodvar_stack[index] = last_v;
						already_in_goodvar_stack[last_v] = index;
						already_in_goodvar_stack[v] = -1;
					}
				}
				sat(c);
			}
		}
		else // cur_soln[flipvar] != cur_lit.sense
		{
			--sat_count[c];
			if (sat_count[c] == 1) // sat_count from 2 to 1
			{
				for (lit *p = clause_c; (v = p->var_num) != 0; p++)
				{
					if (p->sense == cur_soln[v])
					{
						score[v] -= clause_ratio[c] * clause_weight[c];
						if (score[v] <= 0 && -1 != already_in_goodvar_stack[v])
						{
							int index = already_in_goodvar_stack[v];
							int last_v = mypop(goodvar_stack);
							goodvar_stack[index] = last_v;
							already_in_goodvar_stack[last_v] = index;
							already_in_goodvar_stack[v] = -1;
						}
						sat_var[c] = v;
						break;
					}
				}
			}
			else if (sat_count[c] == 0) // sat_count from 1 to 0
			{
				for (lit *p = clause_c; (v = p->var_num) != 0; p++)
				{
					score[v] += clause_ratio[c] * clause_weight[c];
					if (score[v] > 0 && -1 == already_in_goodvar_stack[v])
					{
						already_in_goodvar_stack[v] = goodvar_stack_fill_pointer;
						mypush(v, goodvar_stack);
					}
				}
				unsat(c);
			} // end else if
		}		// end else
	}

	// update information of flipvar
	score[flipvar] = -org_flipvar_score;
	if (score[flipvar] > 0 && already_in_goodvar_stack[flipvar] == -1)
	{
		already_in_goodvar_stack[flipvar] = goodvar_stack_fill_pointer;
		mypush(flipvar, goodvar_stack);
	}
	else if (score[flipvar] <= 0 && already_in_goodvar_stack[flipvar] != -1)
	{
		int index = already_in_goodvar_stack[flipvar];
		int last_v = mypop(goodvar_stack);
		goodvar_stack[index] = last_v;
		already_in_goodvar_stack[last_v] = index;
		already_in_goodvar_stack[flipvar] = -1;
	}
}

void ISDist::print_best_solution()
{
	if (best_soln_feasible == 0)
		return;

	printf("v ");
	for (int i = 1; i <= num_vars; i++)
	{
		// printf(" ");
		if (best_soln[i] == 0)
			printf("0");
		else
			printf("1");
		// printf("%d", i);
	}
	printf("\n");
}

bool ISDist::verify_sol()
{
	int c, j, flag;
	long long verify_unsat_weight = 0;

	for (c = 0; c < num_clauses; ++c)
	{
		flag = 0;
		for (j = 0; j < clause_lit_count[c]; ++j)
			if (best_soln[clause_lit[c][j].var_num] == clause_lit[c][j].sense)
			{
				flag = 1;
				break;
			}

		if (flag == 0)
		{
			if (org_clause_weight[c] == top_clause_weight) // verify hard clauses
			{
				// output the clause unsatisfied by the solution
				cout << "c Error: hard clause " << c << " is not satisfied" << endl;

				cout << "c ";
				for (j = 0; j < clause_lit_count[c]; ++j)
				{
					if (clause_lit[c][j].sense == 0)
						cout << "-";
					cout << clause_lit[c][j].var_num << " ";
				}
				cout << endl;
				cout << "c ";
				for (j = 0; j < clause_lit_count[c]; ++j)
					cout << best_soln[clause_lit[c][j].var_num] << " ";
				cout << endl;
				return 0;
			}
			else
			{
				verify_unsat_weight += org_clause_weight[c];
			}
		}
	}

	if (verify_unsat_weight == opt_unsat_weight)
		return 1;
	else
	{
		cout << "c Error: find opt=" << opt_unsat_weight << ", but verified opt=" << verify_unsat_weight << endl;
	}
	return 0;
}

void ISDist::simple_print()
{
	if (best_soln_feasible != 0)
	{
		if (verify_sol() == 1)
			cout << opt_unsat_weight << endl;
		else
			cout << "solution is wrong " << endl;
	}
	else
		cout << -1 << '\t' << -1 << endl;
}

inline void ISDist::unsat(int clause)
{
	if (org_clause_weight[clause] == top_clause_weight)
	{
		index_in_hardunsat_stack[clause] = hardunsat_stack_fill_pointer;
		mypush(clause, hardunsat_stack);
		hard_unsat_nb++;
	}
	else
	{
		index_in_softunsat_stack[clause] = softunsat_stack_fill_pointer;
		mypush(clause, softunsat_stack);
		soft_unsat_weight += org_clause_weight[clause];
	}
}

inline void ISDist::sat(int clause)
{
	int index, last_unsat_clause;

	if (org_clause_weight[clause] == top_clause_weight)
	{
		last_unsat_clause = mypop(hardunsat_stack);
		index = index_in_hardunsat_stack[clause];
		hardunsat_stack[index] = last_unsat_clause;
		index_in_hardunsat_stack[last_unsat_clause] = index;

		hard_unsat_nb--;
	}
	else
	{
		last_unsat_clause = mypop(softunsat_stack);
		index = index_in_softunsat_stack[clause];
		softunsat_stack[index] = last_unsat_clause;
		index_in_softunsat_stack[last_unsat_clause] = index;

		soft_unsat_weight -= org_clause_weight[clause];
	}
}
ISDist::ISDist() {}

double ISDist::real_rand(double param, int type)
{
	double p = OPT(div_param);
	if (type == 2 || type == 3)
		p = OPT(m_param);
	default_random_engine e(seed);
	double div = uniform_real_distribution<double>(param * (1 - p), param * (1 + p))(e);
	if (type == 3)
		div = uniform_real_distribution<double>(param, param * (1 + p))(e);
	return div;
}

void ISDist::div_param()
{
	if (tid == 0)
		return;
	if (1 == problem_weighted) // Weighted Partial MaxSAT
	{
		coe_soft_clause_weight = 1500 + rand_r(&seed) % 3000;
		if (0 != num_hclauses)
		{
			hd_count_threshold = 13 + rand_r(&seed) % 25;
			rdprob = real_rand(0.036, 1);
			rwprob = real_rand(0.48, 1);
			soft_smooth_probability = real_rand(9.9E-7, 1);
			smooth_probability = real_rand(6.8E-5, 1);
			h_inc = 15 + rand_r(&seed) % 30;
			s_inc = 5 + rand_r(&seed) % 10;
			softclause_weight_threshold = 100 + rand_r(&seed) % 200;
		}
		else
		{
			softclause_weight_threshold = 0 + rand_r(&seed) % 2;
			soft_smooth_probability = real_rand(1E-3, 1);
			hd_count_threshold = 11 + rand_r(&seed) % 22;
			rdprob = real_rand(0.036, 1);
			rwprob = real_rand(0.48, 1);
			s_inc = 1 + rand_r(&seed) % 2;
		}
	}
	else // Unweighted Partial Maxsat
	{
		if (0 != num_hclauses)
		{
			hd_count_threshold = 48 + rand_r(&seed) % 96;
			coe_soft_clause_weight = 500 + rand_r(&seed) % 1000;
			h_inc = 1 + rand_r(&seed) % 2;
			s_inc = 1 + rand_r(&seed) % 2;
			rdprob = real_rand(0.079, 1);
			rwprob = real_rand(0.087, 1);
			soft_smooth_probability = real_rand(6.6E-5, 1);
			softclause_weight_threshold = 91 + rand_r(&seed) % 183;
			smooth_probability = real_rand(2E-4, 1);
		}
		else
		{
			hd_count_threshold = 47 + rand_r(&seed) % 94;
			coe_soft_clause_weight = 198 + rand_r(&seed) % 397;
			s_inc = 1 + rand_r(&seed) % 2;
			rdprob = real_rand(0.007, 1);
			rwprob = real_rand(0.047, 1);
			soft_smooth_probability = real_rand(0.002, 1);
			softclause_weight_threshold = 275 + rand_r(&seed) % 550;
		}
	}

	if (1 == problem_weighted)
	{
		if (total_soft_length / num_sclauses > 100)
		{
			h_inc = 150 + rand_r(&seed) % 300;
			s_inc = 50 + rand_r(&seed) % 100;
		}
		if (0 != num_hclauses)
		{
			coe_tuned_weight =
					(double)(coe_soft_clause_weight * num_sclauses) / double(top_clause_weight - 1);
			for (int c = 0; c < num_clauses; c++)
			{
				if (org_clause_weight[c] != top_clause_weight)
				{
					tuned_org_clause_weight[c] = (double)org_clause_weight[c] * coe_tuned_weight;
				}
			}
		}
		else
		{
			softclause_weight_threshold = 0 + rand_r(&seed) % 2;
			soft_smooth_probability = real_rand(1E-3, 1);
			hd_count_threshold = 11 + rand_r(&seed) % 22;
			rdprob = real_rand(0.036, 1);
			rwprob = real_rand(0.48, 1);
			s_inc = 1 + rand_r(&seed) % 2;
			for (int c = 0; c < num_clauses; c++)
				tuned_org_clause_weight[c] = org_clause_weight[c];
		}
	}
	else
	{
		if (0 == num_hclauses)
		{
			hd_count_threshold = 47 + rand_r(&seed) % 94;
			coe_soft_clause_weight = 198 + rand_r(&seed) % 397;
			rdprob = real_rand(0.007, 1);
			rwprob = real_rand(0.047, 1);
			soft_smooth_probability = real_rand(0.002, 1);
			softclause_weight_threshold = 275 + rand_r(&seed) % 550;
		}
	}
	if (tid == 1 && num_hclauses > 0) // focus on feasible sol
	{
		for (int c = 0; c < num_clauses; c++)
			if (org_clause_weight[c] != top_clause_weight)
				clause_ratio[c] = 0;
	}
	else
	{
		for (int c = 0; c < num_clauses; c++)
			if (rand_r(&seed) % 100 < OPT(m_prop))
				clause_ratio[c] = real_rand(clause_ratio[c], 2);
	}
}

void ISDist::settings()
{
	local_soln_feasible = 1;
	max_tries = 100000000;
	max_flips = 200000000;
	max_non_improve_flip = 10000000;
	large_clause_count_threshold = 0;
	soft_large_clause_count_threshold = 0;

	if (1 == problem_weighted) // Weighted Partial MaxSAT
	{
		coe_soft_clause_weight = 3000;
		if (0 != num_hclauses)
		{
			hd_count_threshold = 25;
			rdprob = 0.036;
			rwprob = 0.48;
			soft_smooth_probability = 9.9E-7;
			smooth_probability = 6.8E-5;
			h_inc = 30;
			s_inc = 10;
			softclause_weight_threshold = 200;
		}
		else
		{
			softclause_weight_threshold = 0;
			soft_smooth_probability = 1E-3;
			hd_count_threshold = 22;
			rdprob = 0.036;
			rwprob = 0.48;
			s_inc = 1.0;
		}
	}
	else // Unweighted Partial Maxsat
	{
		if (0 != num_hclauses)
		{
			hd_count_threshold = 96;
			coe_soft_clause_weight = 1000;
			h_inc = 1;
			s_inc = 1;
			rdprob = 0.079;
			rwprob = 0.087;
			soft_smooth_probability = 6.6E-5;
			softclause_weight_threshold = 183;
			smooth_probability = 2E-4;
		}
		else
		{
			hd_count_threshold = 94;
			coe_soft_clause_weight = 397;
			s_inc = 1;
			rdprob = 0.007;
			rwprob = 0.047;
			soft_smooth_probability = 0.002;
			softclause_weight_threshold = 550;
		}
	}

	if (1 == problem_weighted)
	{
		if (total_soft_length / num_sclauses > 100)
		{
			h_inc = 300;
			s_inc = 100;
		}
		if (0 != num_hclauses)
		{
			coe_tuned_weight =
					(double)(coe_soft_clause_weight * num_sclauses) / double(top_clause_weight - 1);
			for (int c = 0; c < num_clauses; c++)
			{
				if (org_clause_weight[c] != top_clause_weight)
				{
					tuned_org_clause_weight[c] = (double)org_clause_weight[c] * coe_tuned_weight;
				}
			}
		}
		else
		{
			softclause_weight_threshold = 0;
			soft_smooth_probability = 1E-3;
			hd_count_threshold = 22;
			rdprob = 0.036;
			rwprob = 0.48;
			s_inc = 1.0;
			for (int c = 0; c < num_clauses; c++)
				tuned_org_clause_weight[c] = org_clause_weight[c];
		}
	}
	else
	{
		if (0 == num_hclauses)
		{
			hd_count_threshold = 94;
			coe_soft_clause_weight = 397;
			rdprob = 0.007;
			rwprob = 0.047;
			soft_smooth_probability = 0.002;
			softclause_weight_threshold = 550;
		}
	}
	clause_ratio.resize(num_clauses, 1);
}

int ISDist::build_instance(char *filename)
{
	total_soft_length = 0;
	total_hard_length = 0;
	istringstream iss;
	string line;
	char tempstr1[10];
	char tempstr2[10];

	ifstream infile(filename);
	if (!infile)
	{
		cout << "c the input filename " << filename << " is invalid, please input the correct filename." << endl;
		exit(-1);
	}

	/*** build problem data structures of the instance ***/
	while (getline(infile, line))
	{
		if (line[0] == 'p')
		{
			int read_items;
			num_vars = num_clauses = 0;
			read_items = sscanf(line.c_str(), "%s %s %d %d %lld", tempstr1, tempstr2, &num_vars, &num_clauses, &top_clause_weight);

			if (read_items < 5)
			{
				cout << "read item < 5 " << endl;
				exit(-1);
			}
			break;
		}
	}

	allocate_memory();

	int v, c;
	for (c = 0; c < num_clauses; c++)
	{
		clause_lit_count[c] = 0;
		clause_lit[c] = NULL;
	}
	for (v = 1; v <= num_vars; ++v)
	{
		var_lit_count[v] = 0;
		var_lit[v] = NULL;
	}

	int cur_lit;
	c = 0;
	problem_weighted = 0;
	num_hclauses = num_sclauses = 0;
	unit_clause_count = 0;

	int *redunt_test = new int[num_vars + 1];
	memset(redunt_test, 0, sizeof(int) * num_vars + 1);
	// Now, read the clauses, one at a time.
	while (getline(infile, line))
	{
		if (line[0] == 'c')
			continue;
		else
		{
			iss.clear();
			iss.str(line);
			iss.seekg(0, ios::beg);
		}
		clause_lit_count[c] = 0;

		iss >> org_clause_weight[c];
		if (org_clause_weight[c] != top_clause_weight)
		{
			if (org_clause_weight[c] != 1)
				problem_weighted = 1;
			num_sclauses++;
		}
		else
		{
			num_hclauses++;
		}

		iss >> cur_lit;
		int clause_reduent = 0;
		while (cur_lit != 0)
		{
			if (redunt_test[abs(cur_lit)] == 0)
			{
				temp_lit[clause_lit_count[c]] = cur_lit;
				clause_lit_count[c]++;
				redunt_test[abs(cur_lit)] = cur_lit;
			}
			else if (redunt_test[abs(cur_lit)] != cur_lit)
			{
				clause_reduent = 1;
				break;
			}
			iss >> cur_lit;
		}
		if (clause_reduent == 1)
		{
			for (int i = 0; i < clause_lit_count[c]; ++i)
				redunt_test[abs(temp_lit[i])] = 0;

			num_clauses--;
			clause_lit_count[c] = 0;
			continue;
		}

		clause_lit[c] = new lit[clause_lit_count[c] + 1];

		int i;
		for (i = 0; i < clause_lit_count[c]; ++i)
		{
			clause_lit[c][i].clause_num = c;
			clause_lit[c][i].var_num = abs(temp_lit[i]);
			redunt_test[abs(temp_lit[i])] = 0;
			if (temp_lit[i] > 0)
				clause_lit[c][i].sense = 1;
			else
				clause_lit[c][i].sense = 0;

			var_lit_count[clause_lit[c][i].var_num]++;
		}
		clause_lit[c][i].var_num = 0;
		clause_lit[c][i].clause_num = -1;

		if (clause_lit_count[c] == 1)
			unit_clause[unit_clause_count++] = clause_lit[c][0];
		if (top_clause_weight == org_clause_weight[c])
		{
			total_hard_length += clause_lit_count[c];
		}
		else
		{
			total_soft_length += clause_lit_count[c];
		}
		c++;
	}

	infile.close();

	// creat var literal arrays
	for (v = 1; v <= num_vars; ++v)
	{
		var_lit[v] = new lit[var_lit_count[v] + 1];
		var_lit_count[v] = 0; // reset to 0, for build up the array
	}
	// scan all clauses to build up var literal arrays
	for (c = 0; c < num_clauses; ++c)
	{
		for (int i = 0; i < clause_lit_count[c]; ++i)
		{
			v = clause_lit[c][i].var_num;
			var_lit[v][var_lit_count[v]] = clause_lit[c][i];
			++var_lit_count[v];
		}
	}
	for (v = 1; v <= num_vars; ++v)
		var_lit[v][var_lit_count[v]].clause_num = -1;

	best_soln_feasible = 0;
	return num_vars;
}

void ISDist::allocate_memory()
{
	int malloc_var_length = num_vars + 10;
	int malloc_clause_length = num_clauses + 10;

	unit_clause = new lit[malloc_clause_length];

	var_lit = new lit *[malloc_var_length];
	var_lit_count = new int[malloc_var_length];
	clause_lit = new lit *[malloc_clause_length];
	clause_lit_count = new int[malloc_clause_length];

	score = new double[malloc_var_length];
	time_stamp = new long long[malloc_var_length];

	org_clause_weight = new long long[malloc_clause_length];
	clause_weight = new double[malloc_clause_length];
	tuned_org_clause_weight = new double[malloc_clause_length];
	sat_count = new int[malloc_clause_length];
	sat_var = new int[malloc_clause_length];

	hardunsat_stack = new int[malloc_clause_length];
	index_in_hardunsat_stack = new int[malloc_clause_length];
	softunsat_stack = new int[malloc_clause_length];
	index_in_softunsat_stack = new int[malloc_clause_length];

	// soft_clause_weight_upper_bound = new long long[malloc_clause_length];

	goodvar_stack = new int[malloc_var_length];
	already_in_goodvar_stack = new int[malloc_var_length];

	cur_soln = new int[malloc_var_length];
	best_soln = new int[malloc_var_length];

	large_weight_clauses = new int[malloc_clause_length];
	soft_large_weight_clauses = new int[malloc_clause_length];
	already_in_soft_large_weight_stack = new int[malloc_clause_length];

	best_array = new int[malloc_var_length];
	temp_lit = new int[malloc_var_length];
}

void ISDist::free_memory()
{
	int i;
	for (i = 0; i < num_clauses; i++)
		delete[] clause_lit[i];

	for (i = 1; i <= num_vars; ++i)
	{
		delete[] var_lit[i];
	}

	delete[] var_lit;
	delete[] var_lit_count;
	delete[] clause_lit;
	delete[] clause_lit_count;

	delete[] score;
	delete[] time_stamp;

	delete[] org_clause_weight;
	delete[] clause_weight;
	delete[] tuned_org_clause_weight;
	delete[] sat_count;
	delete[] sat_var;

	delete[] hardunsat_stack;
	delete[] index_in_hardunsat_stack;
	delete[] softunsat_stack;
	delete[] index_in_softunsat_stack;

	delete[] goodvar_stack;
	delete[] already_in_goodvar_stack;

	// delete [] fix;
	delete[] cur_soln;
	delete[] best_soln;

	delete[] large_weight_clauses;
	delete[] soft_large_weight_clauses;
	delete[] already_in_soft_large_weight_stack;

	delete[] best_array;
	delete[] temp_lit;

	// delete[] soft_clause_weight_upper_bound;
}

Decimation::Decimation(lit **ls_var_lit, int *ls_var_lit_count, lit **ls_clause_lit, long long *ls_org_clause_weight, long long ls_top_clause_weight)
{
	var_lit = ls_var_lit;
	var_lit_count = ls_var_lit_count;
	clause_lit = ls_clause_lit;
	org_clause_weight = ls_org_clause_weight;
	top_clause_weight = ls_top_clause_weight;
}

void Decimation::make_space(int max_c, int max_v)
{
	num_vars = max_v;
	num_clauses = max_c;

	max_c += 10;
	max_v += 10;

	h_true_score = new long long[max_v];
	h_false_score = new long long[max_v];
	hscore = new long long[max_v];
	s_true_score = new long long[max_v];
	s_false_score = new long long[max_v];
	sscore = new long long[max_v];

	fix.resize(max_v);
	fix.reserve(max_v);

	hunit_clause_queue = new lit[max_v];
	sense_in_hunit_clause_queue = new int[max_v];

	sunit_clause_queue = new lit[max_v];
	sense_in_sunit_clause_queue = new int[max_v];

	unassigned_var = new int[max_v];
	index_in_unassigned_var = new int[max_v];

	clause_delete = new int[max_c];
	clause_lit_count = new int[max_c];
}

void Decimation::free_memory()
{
	fix.clear();
	delete[] h_true_score;
	delete[] h_false_score;
	delete[] hscore;
	delete[] s_true_score;
	delete[] s_false_score;
	delete[] sscore;

	delete[] hunit_clause_queue;
	delete[] sense_in_hunit_clause_queue;

	delete[] sunit_clause_queue;
	delete[] sense_in_sunit_clause_queue;

	delete[] unassigned_var;
	delete[] index_in_unassigned_var;

	delete[] clause_delete;
	delete[] clause_lit_count;
}

void Decimation::init(
		int *ls_global_opt, lit *ls_unit_clause,
		int ls_unit_clause_count, int *ls_clause_lit_count)
{
	int v;
	int c;
	// parameters used in decimation
	hunit_beg_pointer = 0;
	hunit_end_pointer = 0;

	sunit_beg_pointer = 0;
	sunit_end_pointer = 0;

	unassigned_var_count = num_vars;

	// data structure of the instance
	global_opt = ls_global_opt;

	for (int i = 0; i < num_vars; ++i)
	{
		v = i + 1;
		unassigned_var[i] = v;
		index_in_unassigned_var[v] = i;

		fix[v] = -1;
		sense_in_hunit_clause_queue[v] = -1; // not in hunit queue
		sense_in_sunit_clause_queue[v] = -1; // not in sunit queue
	}

	for (int i = 0; i < num_clauses; ++i)
	{
		clause_lit_count[i] = ls_clause_lit_count[i];
		clause_delete[i] = 0;
	}

	for (int i = 0; i < ls_unit_clause_count; ++i)
	{
		push_unit_clause_to_queue(ls_unit_clause[i]);
	}

	// figout score
	for (v = 1; v <= num_vars; ++v)
	{
		h_false_score[v] = 0;
		h_true_score[v] = 0;
		s_false_score[v] = 0;
		s_true_score[v] = 0;
		for (int i = 0; i < var_lit_count[v]; ++i)
		{
			c = var_lit[v][i].clause_num;
			if (org_clause_weight[c] == top_clause_weight)
			{
				if (var_lit[v][i].sense == 1)
					++h_true_score[v];
				else
					++h_false_score[v];
			}
			else
			{
				if (var_lit[v][i].sense == 1)
					s_true_score[v] += org_clause_weight[c];
				else
					s_false_score[v] += org_clause_weight[c];
			}
		}
		hscore[v] = max(h_false_score[v], h_true_score[v]);
		sscore[v] = max(s_false_score[v], s_true_score[v]);
	}
}

void Decimation::push_unit_clause_to_queue(lit tem_lit)
{
	int v = tem_lit.var_num;
	int c = tem_lit.clause_num;
	if (org_clause_weight[c] == top_clause_weight)
	{
		if (sense_in_hunit_clause_queue[v] == -1)
		{
			sense_in_hunit_clause_queue[v] = tem_lit.sense;
			hunit_clause_queue[hunit_end_pointer++] = tem_lit;
		}
		else
		{
			if (sense_in_hunit_clause_queue[v] != tem_lit.sense) // conflict var in hard unit queue
				sense_in_hunit_clause_queue[v] = -2;							 // means this variable is conflict in hard unit queue
		}
	}
	else
	{
		if (sense_in_hunit_clause_queue[v] != -1)
			return; // be defined by hard unit queue

		if (sense_in_sunit_clause_queue[v] == -1)
		{
			sense_in_sunit_clause_queue[v] = tem_lit.sense;
			sunit_clause_queue[sunit_end_pointer++] = tem_lit;
		}
		else
		{
			if (sense_in_sunit_clause_queue[v] != tem_lit.sense) // conflict var in soft unit queue
			{
				sense_in_sunit_clause_queue[v] = -3; // means this variable is conflict in soft unit queue
			}
		}
	}
}

void Decimation::remove_unassigned_var(int v)
{
	int index = index_in_unassigned_var[v];
	int last_var = unassigned_var[--unassigned_var_count];
	unassigned_var[index] = last_var;
	index_in_unassigned_var[last_var] = index;
}

void Decimation::assign(int v, int sense)
{
	int c, l;
	lit tem_lit;
	fix[v] = sense;
	remove_unassigned_var(v);

	for (int i = 0; i < var_lit_count[v]; ++i)
	{
		c = var_lit[v][i].clause_num;
		if (clause_delete[c] == 1)
			continue;

		if (sense == var_lit[v][i].sense)
		{
			clause_delete[c] = 1;
			if (org_clause_weight[c] == top_clause_weight)
			{
				for (int j = 0; j < clause_lit_count[c]; j++)
				{
					tem_lit = clause_lit[c][j];
					if (tem_lit.sense == 1)
					{
						h_true_score[tem_lit.var_num]--;
					}
					else
						h_false_score[tem_lit.var_num]--;
					hscore[tem_lit.var_num] = max(
							h_true_score[tem_lit.var_num], h_false_score[tem_lit.var_num]);
				}
			}
			else
			{
				for (int j = 0; j < clause_lit_count[c]; j++)
				{
					tem_lit = clause_lit[c][j];
					if (tem_lit.sense == 1)
					{
						s_true_score[tem_lit.var_num] -= org_clause_weight[c];
					}
					else
						s_false_score[tem_lit.var_num] -= org_clause_weight[c];
					sscore[tem_lit.var_num] = max(
							s_true_score[tem_lit.var_num], s_false_score[tem_lit.var_num]);
				}
			}
			continue;
		}

		for (int j = 0; j < clause_lit_count[c]; j++)
		{
			if (clause_lit[c][j].var_num == v)
			{
				swap(clause_lit[c][j], clause_lit[c][--clause_lit_count[c]]);
				break;
			}
		}
		if (clause_lit_count[c] == 1)
		{
			push_unit_clause_to_queue(clause_lit[c][0]);
		}
	}
}

bool Decimation::choose_sense(int v)
{
	return rand_r(&seed) % 2;
}

void Decimation::hunit_propagation()
{
	int v, c, sense, rd;

	v = hunit_clause_queue[hunit_beg_pointer].var_num;
	sense = hunit_clause_queue[hunit_beg_pointer].sense; // literal
	hunit_beg_pointer++;

	if (sense_in_hunit_clause_queue[v] == -2) // conflict in hard clause
	{
		if (sscore[v] > 0)
		{
			if (sscore[v] == s_true_score[v])
				sense = 1;
			else
				sense = 0;
		}
		else
		{
			sense = choose_sense(v);
		}
	}
	assign(v, sense);
}

void Decimation::sunit_propagation()
{
	int v, c, sense, rd;

	int best_v = sunit_clause_queue[sunit_beg_pointer].var_num;
	int best_score = sscore[best_v];
	int index = sunit_beg_pointer;
	int count = sunit_end_pointer - sunit_beg_pointer;
	if (count > 15)
	{
		for (int i = 0; i < 15; ++i)
		{
			rd = rand_r(&seed) % count;

			v = sunit_clause_queue[sunit_beg_pointer + rd].var_num;
			if (sscore[v] > best_score)
			{
				best_score = sscore[v];
				index = sunit_beg_pointer + rd;
			}
		}
	}
	else
	{
		for (int i = sunit_beg_pointer; i < sunit_end_pointer; ++i)
		{
			v = sunit_clause_queue[i].var_num;
			if (sscore[v] > best_score)
			{
				best_score = sscore[v];
				index = i;
			}
		}
	}
	swap(sunit_clause_queue[sunit_beg_pointer], sunit_clause_queue[index]);
	v = sunit_clause_queue[sunit_beg_pointer].var_num;
	sense = sunit_clause_queue[sunit_beg_pointer].sense;
	sunit_beg_pointer++;

	if (fix[v] != -1)
		return;

	if (sense_in_sunit_clause_queue[v] == -3)
	{
		sense = choose_sense(v);
	}
	assign(v, sense);
}

void Decimation::random_propagation()
{
	int v, sense;
	v = unassigned_var[rand_r(&seed) % unassigned_var_count];
	sense = rand_r(&seed) % 2;
	assign(v, sense);
}

void Decimation::unit_prosess()
{

	while (unassigned_var_count > 0)
	{
		if (hunit_beg_pointer != hunit_end_pointer)
		{
			hunit_propagation();
		}
		else if (sunit_beg_pointer != sunit_end_pointer)
		{
			sunit_propagation();
		}
		else
		{
			random_propagation();
		}
	}
}

void ISDist::init(vector<int> &init_solution)
{
	soft_large_weight_clauses_count = 0;
	if (1 == problem_weighted) // weighted partial MaxSAT
	{
		if (0 != num_hclauses)
		{
			if ((0 == local_soln_feasible || 0 == best_soln_feasible))
				for (int c = 0; c < num_clauses; c++)
				{
					already_in_soft_large_weight_stack[c] = 0;
					clause_weight[c] = 1;
				}
			else
				for (int c = 0; c < num_clauses; c++)
				{
					already_in_soft_large_weight_stack[c] = 0;
					if (org_clause_weight[c] == top_clause_weight)
						clause_weight[c] = 1;
					else
					{
						clause_weight[c] = tuned_org_clause_weight[c];
						if (clause_weight[c] > s_inc && already_in_soft_large_weight_stack[c] == 0)
						{
							already_in_soft_large_weight_stack[c] = 1;
							soft_large_weight_clauses[soft_large_weight_clauses_count++] = c;
						}
					}
				}
		}
		else
		{
			for (int c = 0; c < num_clauses; c++)
			{
				already_in_soft_large_weight_stack[c] = 0;
				clause_weight[c] = tuned_org_clause_weight[c];
				if (clause_weight[c] > s_inc && already_in_soft_large_weight_stack[c] == 0)
				{
					already_in_soft_large_weight_stack[c] = 1;
					soft_large_weight_clauses[soft_large_weight_clauses_count++] = c;
				}
			}
		}
	}
	else // unweighted partial MaxSAT
	{
		for (int c = 0; c < num_clauses; c++)
		{
			already_in_soft_large_weight_stack[c] = 0;
			if (org_clause_weight[c] == top_clause_weight)
				clause_weight[c] = 1;
			else
			{
				if ((0 == local_soln_feasible || 0 == best_soln_feasible) && num_hclauses > 0)
					clause_weight[c] = 1;
				else
				{
					clause_weight[c] = coe_soft_clause_weight;
					if (clause_weight[c] > 1 && already_in_soft_large_weight_stack[c] == 0)
					{
						already_in_soft_large_weight_stack[c] = 1;
						soft_large_weight_clauses[soft_large_weight_clauses_count++] = c;
					}
				}
			}
		}
	}

	if (init_solution.size() == 0)
	{
		for (int v = 1; v <= num_vars; v++)
		{
			cur_soln[v] = rand_r(&seed) % 2;
			time_stamp[v] = 0;
		}
	}
	else
	{
		for (int v = 1; v <= num_vars; v++)
		{
			cur_soln[v] = init_solution[v];
			if (cur_soln[v] != 0 && cur_soln[v] != 1)
				cur_soln[v] = rand_r(&seed) % 2;
			time_stamp[v] = 0;
		}
	}
	local_soln_feasible = 0;
	// init stacks
	hard_unsat_nb = 0;
	soft_unsat_weight = 0;
	hardunsat_stack_fill_pointer = 0;
	softunsat_stack_fill_pointer = 0;
	large_weight_clauses_count = 0;

	/* figure out sat_count, sat_var and init unsat_stack */
	for (int c = 0; c < num_clauses; ++c)
	{
		sat_count[c] = 0;
		for (int j = 0; j < clause_lit_count[c]; ++j)
		{
			if (cur_soln[clause_lit[c][j].var_num] == clause_lit[c][j].sense)
			{
				sat_count[c]++;
				sat_var[c] = clause_lit[c][j].var_num;
			}
		}
		if (sat_count[c] == 0)
		{
			unsat(c);
		}
	}

	/*figure out score*/
	for (int v = 1; v <= num_vars; v++)
	{
		score[v] = 0.0;
		for (int i = 0; i < var_lit_count[v]; ++i)
		{
			int c = var_lit[v][i].clause_num;
			if (sat_count[c] == 0)
				score[v] += clause_ratio[c] * clause_weight[c];
			else if (sat_count[c] == 1 && var_lit[v][i].sense == cur_soln[v])
				score[v] -= clause_ratio[c] * clause_weight[c];
		}
	}

	// init goodvars stack
	goodvar_stack_fill_pointer = 0;
	for (int v = 1; v <= num_vars; v++)
	{
		if (score[v] > 0)
		{
			already_in_goodvar_stack[v] = goodvar_stack_fill_pointer;
			mypush(v, goodvar_stack);
		}
		else
			already_in_goodvar_stack[v] = -1;
	}
}

int ISDist::pick_var()
{
	int i, v;
	int best_var;
	int sel_c;
	lit *p;

	if (goodvar_stack_fill_pointer > 0)
	{
		int best_array_count = 0;
		if ((rand_r(&seed) % MY_RAND_MAX_INT) * BASIC_SCALE < rdprob)
			return goodvar_stack[rand_r(&seed) % goodvar_stack_fill_pointer];

		if (goodvar_stack_fill_pointer < hd_count_threshold)
		{
			best_var = goodvar_stack[0];
			for (i = 1; i < goodvar_stack_fill_pointer; ++i)
			{
				v = goodvar_stack[i];
				if (score[v] > score[best_var])
					best_var = v;
				else if (score[v] == score[best_var])
					if (time_stamp[v] < time_stamp[best_var])
						best_var = v;
			}
			return best_var; // best_array[rand_r(&seed) % best_array_count];
		}
		else
		{
			best_var = goodvar_stack[rand_r(&seed) % goodvar_stack_fill_pointer];
			for (i = 1; i < hd_count_threshold; ++i)
			{
				v = goodvar_stack[rand_r(&seed) % goodvar_stack_fill_pointer];
				if (score[v] > score[best_var])
					best_var = v;
				else if (score[v] == score[best_var])
					if (time_stamp[v] < time_stamp[best_var])
						best_var = v;
			}
			return best_var; // best_array[rand_r(&seed) % best_array_count];
		}
	}

	update_clause_weights();

	if (hardunsat_stack_fill_pointer > 0)
		sel_c = hardunsat_stack[rand_r(&seed) % hardunsat_stack_fill_pointer];
	else
		sel_c = softunsat_stack[rand_r(&seed) % softunsat_stack_fill_pointer];
	if ((rand_r(&seed) % MY_RAND_MAX_INT) * BASIC_SCALE < rwprob)
		return clause_lit[sel_c][rand_r(&seed) % clause_lit_count[sel_c]].var_num;

	best_var = clause_lit[sel_c][0].var_num;
	p = clause_lit[sel_c];
	for (p++; (v = p->var_num) != 0; p++)
	{
		if (score[v] > score[best_var])
			best_var = v;
		else if (score[v] == score[best_var])
			if (time_stamp[v] < time_stamp[best_var])
				best_var = v;
	}

	return best_var;
}

void ISDist::hard_increase_weights()
{
	int i, c, v;
	for (i = 0; i < hardunsat_stack_fill_pointer; ++i)
	{
		c = hardunsat_stack[i];
		clause_weight[c] += h_inc;

		if (clause_weight[c] == (h_inc + 1))
			large_weight_clauses[large_weight_clauses_count++] = c;

		for (lit *p = clause_lit[c]; (v = p->var_num) != 0; p++)
		{
			score[v] += h_inc;
			if (score[v] > 0 && already_in_goodvar_stack[v] == -1)
			{
				already_in_goodvar_stack[v] = goodvar_stack_fill_pointer;
				mypush(v, goodvar_stack);
			}
		}
	}
	return;
}

void ISDist::soft_increase_weights()
{
	int i, c, v;

	if (1 == problem_weighted)
	{
		for (i = 0; i < softunsat_stack_fill_pointer; ++i)
		{
			c = softunsat_stack[i];
			if (clause_weight[c] >= tuned_org_clause_weight[c] + softclause_weight_threshold)
				continue;
			else
				clause_weight[c] += s_inc;

			if (clause_weight[c] > s_inc && already_in_soft_large_weight_stack[c] == 0)
			{
				already_in_soft_large_weight_stack[c] = 1;
				soft_large_weight_clauses[soft_large_weight_clauses_count++] = c;
			}
			for (lit *p = clause_lit[c]; (v = p->var_num) != 0; p++)
			{
				score[v] += s_inc;
				if (score[v] > 0 && already_in_goodvar_stack[v] == -1)
				{
					already_in_goodvar_stack[v] = goodvar_stack_fill_pointer;
					mypush(v, goodvar_stack);
				}
			}
		}
	}
	else
	{
		for (i = 0; i < softunsat_stack_fill_pointer; ++i)
		{
			c = softunsat_stack[i];
			if (clause_weight[c] >= coe_soft_clause_weight + softclause_weight_threshold)
				continue;
			else
				clause_weight[c] += s_inc;

			if (clause_weight[c] > s_inc && already_in_soft_large_weight_stack[c] == 0)
			{
				already_in_soft_large_weight_stack[c] = 1;
				soft_large_weight_clauses[soft_large_weight_clauses_count++] = c;
			}
			for (lit *p = clause_lit[c]; (v = p->var_num) != 0; p++)
			{
				score[v] += s_inc;
				if (score[v] > 0 && already_in_goodvar_stack[v] == -1)
				{
					already_in_goodvar_stack[v] = goodvar_stack_fill_pointer;
					mypush(v, goodvar_stack);
				}
			}
		}
	}
	return;
}

void ISDist::hard_smooth_weights()
{
	int i, clause, v;
	for (i = 0; i < large_weight_clauses_count; i++)
	{
		clause = large_weight_clauses[i];
		if (sat_count[clause] > 0)
		{
			clause_weight[clause] -= h_inc;

			if (clause_weight[clause] == 1)
			{
				large_weight_clauses[i] = large_weight_clauses[--large_weight_clauses_count];
				i--;
			}
			if (sat_count[clause] == 1)
			{
				v = sat_var[clause];
				score[v] += h_inc;
				if (score[v] > 0 && already_in_goodvar_stack[v] == -1)
				{
					already_in_goodvar_stack[v] = goodvar_stack_fill_pointer;
					mypush(v, goodvar_stack);
				}
			}
		}
	}
	return;
}

void ISDist::soft_smooth_weights()
{
	int i, clause, v;

	for (i = 0; i < soft_large_weight_clauses_count; i++)
	{
		clause = soft_large_weight_clauses[i];
		if (sat_count[clause] > 0)
		{
			clause_weight[clause] -= s_inc;
			if (clause_weight[clause] <= s_inc && already_in_soft_large_weight_stack[clause] == 1)
			{
				already_in_soft_large_weight_stack[clause] = 0;
				soft_large_weight_clauses[i] = soft_large_weight_clauses[--soft_large_weight_clauses_count];
				i--;
			}
			if (sat_count[clause] == 1)
			{
				v = sat_var[clause];
				score[v] += s_inc;
				if (score[v] > 0 && already_in_goodvar_stack[v] == -1)
				{
					already_in_goodvar_stack[v] = goodvar_stack_fill_pointer;
					mypush(v, goodvar_stack);
				}
			}
		}
	}
	return;
}

void ISDist::update_clause_weights()
{
	if (num_hclauses > 0)
	{
		// update hard clause weight
		if (1 == local_soln_feasible &&
				((rand_r(&seed) % MY_RAND_MAX_INT) * BASIC_SCALE) < smooth_probability &&
				large_weight_clauses_count > large_clause_count_threshold)
			hard_smooth_weights();
		else
			hard_increase_weights();

		// update soft clause weight
		if (soft_unsat_weight >= opt_unsat_weight)
		{
			if (((rand_r(&seed) % MY_RAND_MAX_INT) * BASIC_SCALE) < soft_smooth_probability &&
					soft_large_weight_clauses_count > soft_large_clause_count_threshold)
				soft_smooth_weights();
			else if (0 == hard_unsat_nb)
				soft_increase_weights();
		}
	}
	else
	{
		if (((rand_r(&seed) % MY_RAND_MAX_INT) * BASIC_SCALE) < soft_smooth_probability &&
				soft_large_weight_clauses_count > soft_large_clause_count_threshold)
			soft_smooth_weights();
		else
			soft_increase_weights();
	}
}