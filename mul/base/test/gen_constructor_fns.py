
print '#include <stdio.h>\n#include "mul/base/constructor.h"\n'

for i in range(0, 10000):
	print 'static int n_' + str(i) + ' = 0;'
	print 'CONSTRUCTOR(f_' + str(i) + ')'
	print '{\n\tn_' + str(i) + ' = ' + str(i) + ';\n}\n'

print '''
int main(void)
{
	printf( "%d, %d, %d, %d\\n", n_100, n_345, n_1061, n_8953 );
	return 0;
}
'''
