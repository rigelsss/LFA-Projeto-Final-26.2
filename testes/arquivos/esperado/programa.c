#include <stdio.h>


int main(void) {
	int a = 17, b = 2; 
	int media = (a + b) / 2;
	double razao = (double) a / b;
	const char *site = "https://exemplo.com/*docs*/";
	const char *aviso = "use \"//\" para comentar";
	int total = a +  b;

	printf("%s\n", site); 
	printf("%s\n", aviso);
	printf("%d %d %.2f\n", media, total, razao);
	return 0; 
}
