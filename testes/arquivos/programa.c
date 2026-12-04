#include <stdio.h>

/* Calcula a media de duas notas
   e mostra o resultado na tela. */
int main(void) {
	int a = 17, b = 2; // notas inteiras
	int media = (a + b) / 2;
	double razao = (double) a / b;
	const char *site = "https://exemplo.com/*docs*/";
	const char *aviso = "use \"//\" para comentar";
	int total = a + /* bonus */ b;

	printf("%s\n", site); // endereco
	printf("%s\n", aviso);
	printf("%d %d %.2f\n", media, total, razao);
	return 0; /* fim */
}
