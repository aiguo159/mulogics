
print '#include <stdio.h>\n'

print 'static int nxy=0;'
#print 'static char nonst[100] __attribute__ ((section ("nonst"))) = { 0 };'
for j in range(0, 200):
	secName = 't_sec_' + str(j)
	for i in range(0, 1000):
		nx = j*1000+i
		#print 'static int n_' + str(nx) + ' __attribute__ ((section ("d_'+secName+'"))) = 0;'
		print 'static int n_' + str(nx) + '=0;'
		print 'void f_' + str(j) + '_' + str(i) + '(void)'
		#print 'CONSTRUCTOR(f_' + str(j) + '_' + str(i) + ')'
		print '{\n\tn_' + str(nx) + ' = ' + str(nx) + ';\n}\n'
		#print '{\n\t++nxy;\n}\n'

print '''
int main(void)
{
	printf( "%d, %d, %d, %d\\n", n_100, n_1345, n_31061, n_34953 );
	//printf( "%d\\n", nxy );
	return 0;
}
'''
