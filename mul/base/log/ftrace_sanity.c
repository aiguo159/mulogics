#include <stdio.h>

#include "mul/base/log/ftrace.h"
#include "mul/base/log/logger_printf.h"

void t_fn1(int nIn)
{
	mul_ftr_enter( mul_ftr_logmod_dflt(), "in-%d", nIn );

	int NOEFFECT_VAR(nx) = nIn+103;

	++nx;

	mul_ftr_exit( mul_ftr_logmod_dflt(), "out-%d", nx );
}

int t_fn2(void)
{
	mul_ftr_enter( mul_ftr_logmod_dflt(), "" );

	mul_ftr_mssg( mul_ftr_logmod_dflt(), "calling t_fn1" );
	t_fn1(378);
	int nrtn = 1234;

	mul_ftr_exit( mul_ftr_logmod_dflt(), "return-%d", nrtn );
	return nrtn;
}

int t_fn3(void)
{
	mul_ftr_enter( mul_ftr_logmod_dflt(), "" );

	mul_ftr_mssg( mul_ftr_logmod_dflt(), "calling t_fn1" );
	t_fn1(569);

	mul_ftr_mssg( mul_ftr_logmod_dflt(), "calling t_fn2" );
	t_fn2();

	int nrtn = 898;
	mul_ftr_exit( mul_ftr_logmod_dflt(), "return-%d", nrtn );
	return nrtn;
}

int main(void)
{
	MUL_LOGGER_SETUP_PRINTF(mul_ftr_logger_dflt());
	MUL_LOGGER_SET_TAG_FN(mul_ftr_logger_dflt(), NULL,
			mul_ftr_tag_name_depth );

	mul_logmod_set_lvl( mul_ftr_logmod_dflt(), 10, -1 );

	t_fn1(5);
	t_fn3();

	mulFtrIndStrInfo_t ftS2 = { 2, "  ", 0, mul_ftr_tag_name_depth };
	MUL_LOGGER_SET_TAG_FN(mul_ftr_logger_dflt(),
			&ftS2, mul_ftr_tag_ind1);

	printf( "\nwith indentation:\n" );
	t_fn1(5);
	t_fn3();

	MUL_LOGGER_SET_TAG_FN(mul_ftr_logger_dflt(),
			&ftS2, mul_ftr_tag_ind2);

	printf( "\nwith indentation-2:\n" );
	t_fn1(8);
	t_fn3();
	return 0;
}
