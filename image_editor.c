#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#define MAX_VAL 255
#define MIN_VAL 0

typedef struct {
	char format[3];
	int width, height;
	int maxval;
	int **mat_grey;					// for PGM format
	int **mat_r, **mat_g, **mat_b;	// for PPM format
	int loaded;						// to check if there is a loaded matrix
	int x1, x2, y1, y2;				// to mark the selection. If nothing is
} image;							// selected, x1 = y1 = -1

// Switch the values of 2 int variables
void switch_int(int *a, int *b)
{
	int aux = *a;
	*a = *b;
	*b = aux;
}

// Check if a string is a number
int check_num(char s[])
{
	for (int i = 0; s[i] != 0; i++)
		if ((isdigit(s[i]) == 0) && (s[i] != '-'))
			return 0;
	return 1;
}

// Check if n is a power of 2
int check_div_2(int n)
{
	while (n % 2 == 0)
		n = n / 2;
	if (n == 1)
		return 1;
	return 0;
}

void coords(image *img, int *x1, int *y1, int *x2, int *y2)
{
	(*x1) = img->x1;
	(*y1) = img->y1;
	(*x2) = img->x2;
	(*y2) = img->y2;
}

// Check if the currently loaded image has any pixels or
// all of the pixels selected (or none)
int check_select(image *img)
{
	if (img->x1 == -1)
		return 0;
	else if (img->x1 == 0 && img->y1 == 0 && img->x2 == img->width &&
			 img->y2 == img->height)
		return 1;
	else
		return 2;
}

// Dinamically allocate a (m x n) matrix with elements of type int
void alloc_int_matrix(int ***a, int m, int n)
{
	(*a) = (int **)malloc(m * sizeof(int *));
	if (!(*a))
		return;
	for (int i = 0; i < m; i++) {
		(*a)[i] = (int *)malloc(n * sizeof(int));
		if (!(*a)[i])
			return;
	}
}

// Dinamically allocate a (m x n) matrix with elements of type double
void alloc_double_matrix(double ***a, int m, int n)
{
	(*a) = (double **)malloc(m * sizeof(double *));
	if (!(*a))
		return;
	for (int i = 0; i < m; i++) {
		(*a)[i] = (double *)malloc(n * sizeof(double));
		if (!(*a)[i])
			return;
	}
}

// Free a (m x n) matrix with elements of type int from memory
void free_int_matrix(int **a, int m)
{
	for (int i = 0; i < m; i++)
		free(a[i]);
	free(a);
}

// Free a (m x n) matrix with elements of type double from memory
void free_double_matrix(double **a, int m)
{
	for (int i = 0; i < m; i++)
		free(a[i]);
	free(a);
}

// Skip the comments (lines that start with '#') when reading the contents of
// the PGM or PPM image
void skip_comments(FILE *in)
{
	char ch;
	fscanf(in, "%c", &ch);
	if (ch == '\n')
		fscanf(in, "%c", &ch);
	if (ch == '#')
         while ((ch = fgetc(in)) != '\n' && ch != EOF)
        	continue;
	else
		fseek(in, -1, SEEK_CUR);
}

// Free the pixel matrix of the currently loaded image from memory
void free_image(image *img)
{
	// Image is of type PGM
	if (strcmp(img->format, "P2") == 0 || strcmp(img->format, "P5") == 0) {
		for (int i = 0 ; i < img->height; i++)
			free(img->mat_grey[i]);
		free(img->mat_grey);
	} else {										//Image is of type PPM
		for (int i = 0 ; i < img->height; i++) {
			free(img->mat_r[i]);
			free(img->mat_g[i]);
			free(img->mat_b[i]);
		}
		free(img->mat_r);
		free(img->mat_g);
		free(img->mat_b);
	}
}

// Load a new matrix
void load_image(char *file_name, image *img)
{
	// If an image is already loaded, then erase it from memory
	if (img->loaded == 1) {
		free_image(img);
		img->loaded = 0;
		img->x1 = -1;
		img->y1 = -1;
	}
	FILE *file = fopen(file_name, "rb");
	// If file does not exist, then return fail error
	if (!file) {
		printf("Failed to load %s\n", file_name);
		img->loaded = 0;
		return;
	}
	// Extract the image's parameters
	skip_comments(file);
	fscanf(file, "%s", img->format);
	skip_comments(file);
	fscanf(file, "%d %d", &img->width, &img->height);
	skip_comments(file);
	fscanf(file, "%d", &img->maxval);
	skip_comments(file);
	if (strcmp(img->format, "P2") == 0) {
		//Allocate memory for the pixel matrix
		alloc_int_matrix(&img->mat_grey, img->height, img->width);
		if (img->maxval <= MAX_VAL)
			// Read the contents of the pixel matrix
			for (int i = 0; i < img->height; i++)
				for (int j = 0; j < img->width; j++) {
					int pix;
					fscanf(file, "%d", &pix);
					img->mat_grey[i][j] = pix;
				}
	} else if (strcmp(img->format, "P5") == 0) {
		alloc_int_matrix(&img->mat_grey, img->height, img->width);
		if (img->maxval <= MAX_VAL)
			for (int i = 0; i < img->height; i++)
				for (int j = 0; j < img->width; j++) {
					unsigned char ch;
					fread(&ch, sizeof(unsigned char), 1, file);
					img->mat_grey[i][j] = (int)ch;
				}
	} else if (strcmp(img->format, "P3") == 0) {
		alloc_int_matrix(&img->mat_r, img->height, img->width);
		alloc_int_matrix(&img->mat_g, img->height, img->width);
		alloc_int_matrix(&img->mat_b, img->height, img->width);
		if (img->maxval <= MAX_VAL)
			for (int i = 0; i < img->height; i++)
				for (int j = 0; j < img->width; j++) {
					int pix_r, pix_g, pix_b;
					fscanf(file, "%d %d %d", &pix_r, &pix_g, &pix_b);
					img->mat_r[i][j] = pix_r;
					img->mat_g[i][j] = pix_g;
					img->mat_b[i][j] = pix_b;
				}
	} else if (strcmp(img->format, "P6") == 0) {
		alloc_int_matrix(&img->mat_r, img->height, img->width);
		alloc_int_matrix(&img->mat_g, img->height, img->width);
		alloc_int_matrix(&img->mat_b, img->height, img->width);
		if (img->maxval <= MAX_VAL)
			for (int i = 0; i < img->height; i++)
				for (int j = 0; j < img->width; j++) {
					unsigned char ch_r, ch_g, ch_b;
					fread(&ch_r, sizeof(unsigned char), 1, file);
					fread(&ch_g, sizeof(unsigned char), 1, file);
					fread(&ch_b, sizeof(unsigned char), 1, file);
					img->mat_r[i][j] = (int)ch_r;
					img->mat_g[i][j] = (int)ch_g;
					img->mat_b[i][j] = (int)ch_b;
				}
	}
	printf("Loaded %s\n", file_name);
	img->loaded = 1;	// to show that a matrix is loaded
	img->x1 = -1;		// to show that no pixels are selected
	img->y1 = -1;
	fclose(file);
}

// Save the current image
void save_image(image *img)
{
	if (img->loaded == 0) {
		printf("No image loaded\n");
		char junk[50];
		fgets(junk, 50, stdin);
		return;
	}
	char ch1, ch2, file_name[50], type[50] = "0";
	scanf("%s", file_name);
	scanf("%c", &ch1);
	// Check if there is the 'ascii' parameter
	if (ch1 == ' ') {
		scanf("%c", &ch2);
		if (ch2 == '\n')
			strcpy(type, "0");
		else
			scanf("%s", type);
	}
	FILE *file = fopen(file_name, "wb");
	// Image is greyscale
	if (strcmp(img->format, "P2") == 0 || strcmp(img->format, "P5") == 0) {
		if (strcmp(type, "scii") == 0 && ch2 == 'a') {
		// Saving it in ascii format
			fprintf(file, "%s\n", "P2");
			fprintf(file, "%d %d\n", img->width, img->height);
			fprintf(file, "%d\n", img->maxval);
			for (int i = 0; i < img->height; i++) {
				for (int j = 0; j < img->width; j++)
					fprintf(file, "%d ", img->mat_grey[i][j]);
				fprintf(file, "\n");
			}
		} else {	// Saving it in binary format
			fprintf(file, "%s\n", "P5");
			fprintf(file, "%d %d\n", img->width, img->height);
			fprintf(file, "%d\n", img->maxval);
			for (int i = 0; i < img->height; i++)
				for (int j = 0; j < img->width; j++) {
					unsigned char ch;
					ch = (unsigned char)(img->mat_grey[i][j]);
					fwrite(&ch, sizeof(unsigned char), 1, file);
				}
		}
	} else {	// Image is color
		if (strcmp(type, "scii") == 0 && ch2 == 'a') {
		// Saving it in ascii format
			fprintf(file, "%s\n", "P3");
			fprintf(file, "%d %d\n", img->width, img->height);
			fprintf(file, "%d\n", img->maxval);
			for (int i = 0; i < img->height; i++) {
				for (int j = 0; j < img->width; j++) {
					fprintf(file, "%d ", img->mat_r[i][j]);
					fprintf(file, "%d ", img->mat_g[i][j]);
					fprintf(file, "%d ", img->mat_b[i][j]);
				}
				fprintf(file, "\n");
			}
		} else {		// Saving it in binary format
			fprintf(file, "%s\n", "P6");
			fprintf(file, "%d %d\n", img->width, img->height);
			fprintf(file, "%d\n", img->maxval);
			for (int i = 0; i < img->height; i++)
				for (int j = 0; j < img->width; j++) {
					unsigned char ch_r, ch_g, ch_b;
					ch_r = (unsigned char)(img->mat_r[i][j]);
					ch_g = (unsigned char)(img->mat_g[i][j]);
					ch_b = (unsigned char)(img->mat_b[i][j]);
					fwrite(&ch_r, sizeof(unsigned char), 1, file);
					fwrite(&ch_g, sizeof(unsigned char), 1, file);
					fwrite(&ch_b, sizeof(unsigned char), 1, file);
				}
		}
	}
	printf("Saved %s\n", file_name);
	fclose(file);
}

// Check if the number of arguments in the command is correct + extract
// the arguments
// Used in SELECT with 4 arguments and in HISTOGRAM with 2 arguments
int check_string(char s[], int val[], int num)
{
	char *p, del[3] = "\n ";
	int i = 0;
	p = strtok(s, del);
	while (p) {
		if (check_num(p))
			val[i++] = atoi(p);
		else
			return 0;
		p = strtok(NULL, del);
	}
	if (i != num)
		return 0;
	return 1;
}

// Check if the inputed coordinates verify the matrix dimensions
int check_coord(image *img, int x1, int x2, int y1, int y2)
{
	if (x1 < 0 || x2 < 0 || y1 < 0 || y2 < 0)
		return 0;
	if (x1 > img->width || x2 > img->width || y1 > img->height ||
		y2 > img->height)
		return 0;
	if (x1 == x2 || y1 == y2)
		return 0;
	return 1;
}

// Make a selection in the current image
void select_image(image *img)
{
	if (img->loaded == 0) {
		char junk[50];
		fgets(junk, 50, stdin);
		printf("No image loaded\n");
			return;
	}
	// Check for the "ALL" argument
	char s[50];
	scanf("%s", s);
	if (strcmp(s, "ALL") == 0) {
		img->x1 = 0;
		img->y1 = 0;
		img->x2 = img->width;
		img->y2 = img->height;
		printf("Selected ALL\n");
		return;
	}
	int coords[4];
	char t[50];
	fgets(t, 50, stdin);
	// Check the number of arguments
	if (check_string(t, coords, 3) == 1) {
		int x1, x2, y1, y2;
		x1 = atoi(s);			// transformation to int
		y1 = coords[0];
		x2 = coords[1];
		y2 = coords[2];
		if (x1 > x2)
			switch_int(&x1, &x2);
		if (y1 > y2)
			switch_int(&y1, &y2);
		// Check if the coordinates are correct
		if (check_coord(img, x1, x2, y1, y2)) {
			img->x1 = x1;
			img->y1 = y1;
			img->x2 = x2;
			img->y2 = y2;
			printf("Selected %d %d %d %d\n", x1, y1, x2, y2);
		} else {
			printf("Invalid set of coordinates\n");
		}
	} else {
		printf("Invalid command\n");
	}
}

// Crop the current image
void crop_image(image *img)
{
	if (img->loaded == 0) {
		printf("No image loaded\n");
		return;
	}
	// If there are no pixels selected, then there is no cropping to be done
	if (img->x1 == -1) {
		printf("Image cropped\n");
		return;
	}
	int x1, x2, y1, y2, new_height, new_width;
	coords(img, &x1, &y1, &x2, &y2);
	new_height = y2 - y1;
	new_width = x2 - x1;
	if (strcmp(img->format, "P2") == 0 || strcmp(img->format, "P5") == 0) {
		int **aux;
		alloc_int_matrix(&aux, new_height, new_width);
		for (int i = 0 ; i < new_height; i++)
			for (int j = 0; j < new_width; j++)
				aux[i][j] = img->mat_grey[i + y1][j + x1];
		free_int_matrix(img->mat_grey, img->height);
		img->mat_grey = aux;
	} else {
		int **aux_r, **aux_g, **aux_b;
		alloc_int_matrix(&aux_r, new_height, new_width);
		alloc_int_matrix(&aux_g, new_height, new_width);
		alloc_int_matrix(&aux_b, new_height, new_width);
		for (int i = 0 ; i < new_height; i++)
			for (int j = 0; j < new_width; j++)
				aux_r[i][j] = img->mat_r[i + y1][j + x1];
		for (int i = 0 ; i < new_height; i++)
			for (int j = 0; j < new_width; j++)
				aux_g[i][j] = img->mat_g[i + y1][j + x1];
		for (int i = 0 ; i < new_height; i++)
			for (int j = 0; j < new_width; j++)
				aux_b[i][j] = img->mat_b[i + y1][j + x1];
		free_int_matrix(img->mat_r, img->height);
		free_int_matrix(img->mat_g, img->height);
		free_int_matrix(img->mat_b, img->height);
		img->mat_r = aux_r;
		img->mat_g = aux_g;
		img->mat_b = aux_b;
	}
	img->width = new_width;
	img->height = new_height;
	// Cropping an image also means selecting all of the new image
	img->x1 = 0;
	img->y1 = 0;
	img->x2 = img->width;
	img->y2 = img->height;
	printf("Image cropped\n");
}

// "Clamp" function using MIN_VALUE and MAX_VALUE
double clamp(double c)
{
	if (c < MIN_VAL)
		return MIN_VAL;
	if (c > MAX_VAL)
		return MAX_VAL;
	return c;
}

// Function for applying the "EDGE" filter
void apply_filter_edge(image *img)
{
	int x1, x2, y1, y2, new_height, new_width;
	double sum_r = 0, sum_g = 0, sum_b = 0;
	double edge[3][3] = {{-1, -1, -1}, {-1, 8, -1}, {-1, -1, -1}};
	if (check_select(img) == 0) {
		x1 = 0;
		y1 = 0;
		x2 = img->width;
		y2 = img->height;
	} else {
		coords(img, &x1, &y1, &x2, &y2);
	}
	new_height = y2 - y1;
	new_width = x2 - x1;
	double **aux_r, **aux_g, **aux_b;
	alloc_double_matrix(&aux_r, new_height, new_width);
	alloc_double_matrix(&aux_g, new_height, new_width);
	alloc_double_matrix(&aux_b, new_height, new_width);
	for (int i = y1; i < y2; i++)						// [y1, y2)
		for (int j = x1; j < x2; j++) {					// [x1, x2)
			sum_r = 0;
			sum_g = 0;
			sum_b = 0;
			if (i != 0 && j != 0 && i != img->height - 1 &&
				j != img->width - 1) {
				for (int k = 0; k < 3; k++)
					for (int l = 0; l < 3; l++) {
						sum_r = sum_r + img->mat_r[i + k - 1][j + l - 1] *
								edge[k][l];
						sum_g = sum_g + img->mat_g[i + k - 1][j + l - 1] *
								edge[k][l];
						sum_b = sum_b + img->mat_b[i + k - 1][j + l - 1] *
								edge[k][l];
					}
				aux_r[i - y1][j - x1] = clamp(sum_r);
				aux_g[i - y1][j - x1] = clamp(sum_g);
				aux_b[i - y1][j - x1] = clamp(sum_b);
			} else {
				aux_r[i - y1][j - x1] = img->mat_r[i][j];
				aux_g[i - y1][j - x1] = img->mat_g[i][j];
				aux_b[i - y1][j - x1] = img->mat_b[i][j];
			}
		}
	for (int i = y1; i < y2; i++)
		for (int j = x1; j < x2; j++) {
			img->mat_r[i][j] = aux_r[i - y1][j - x1];
			img->mat_g[i][j] = aux_g[i - y1][j - x1];
			img->mat_b[i][j] = aux_b[i - y1][j - x1];
		}
	free_double_matrix(aux_r, new_height);
	free_double_matrix(aux_g, new_height);
	free_double_matrix(aux_b, new_height);
}

// Function for applying the "SHARPEN" filter
void apply_filter_sharpen(image *img)
{
	int x1, x2, y1, y2, new_height, new_width;
	double sum_r = 0, sum_g = 0, sum_b = 0;
	double sharpen[3][3] = {{0, -1, 0}, {-1, 5, -1}, {0, -1, 0}};
	if (check_select(img) == 0) {
		x1 = 0;
		y1 = 0;
		x2 = img->width;
		y2 = img->height;
	} else {
		x1 = img->x1;
		y1 = img->y1;
		x2 = img->x2;
		y2 = img->y2;
	}
	new_height = y2 - y1;
	new_width = x2 - x1;
	double **aux_r, **aux_g, **aux_b;
	alloc_double_matrix(&aux_r, new_height, new_width);
	alloc_double_matrix(&aux_g, new_height, new_width);
	alloc_double_matrix(&aux_b, new_height, new_width);
	for (int i = y1; i < y2; i++)						// [y1, y2)
		for (int j = x1; j < x2; j++) {					// [x1, x2)
			sum_r = 0;
			sum_g = 0;
			sum_b = 0;
			if (i != 0 && j != 0 && i != img->height - 1 &&
				j != img->width - 1) {
				for (int k = 0; k < 3; k++)
					for (int l = 0; l < 3; l++) {
						sum_r = sum_r + img->mat_r[i + k - 1][j + l - 1] *
								sharpen[k][l];
						sum_g = sum_g + img->mat_g[i + k - 1][j + l - 1] *
								sharpen[k][l];
						sum_b = sum_b + img->mat_b[i + k - 1][j + l - 1] *
								sharpen[k][l];
					}
				aux_r[i - y1][j - x1] = clamp(sum_r);
				aux_g[i - y1][j - x1] = clamp(sum_g);
				aux_b[i - y1][j - x1] = clamp(sum_b);
			} else {
				aux_r[i - y1][j - x1] = img->mat_r[i][j];
				aux_g[i - y1][j - x1] = img->mat_g[i][j];
				aux_b[i - y1][j - x1] = img->mat_b[i][j];
			}
		}
	for (int i = y1; i < y2; i++)
		for (int j = x1; j < x2; j++) {
			img->mat_r[i][j] = aux_r[i - y1][j - x1];
			img->mat_g[i][j] = aux_g[i - y1][j - x1];
			img->mat_b[i][j] = aux_b[i - y1][j - x1];
		}
	free_double_matrix(aux_r, new_height);
	free_double_matrix(aux_g, new_height);
	free_double_matrix(aux_b, new_height);
}

// Function for applying the "BLUR" filter
void apply_filter_blur(image *img)
{
	int x1, x2, y1, y2, new_height, new_width;
	double sum_r = 0, sum_g = 0, sum_b = 0;
	double blur[3][3] = {{1.0 / 9.0, 1.0 / 9.0, 1.0 / 9.0},
						{1.0 / 9.0, 1.0 / 9.0, 1.0 / 9.0},
						{1.0 / 9.0, 1.0 / 9.0, 1.0 / 9.0}};
	if (check_select(img) == 0) {
		x1 = 0;
		y1 = 0;
		x2 = img->width;
		y2 = img->height;
	} else {
		coords(img, &x1, &y1, &x2, &y2);
	}
	new_height = y2 - y1;
	new_width = x2 - x1;
	double **aux_r, **aux_g, **aux_b;
	alloc_double_matrix(&aux_r, new_height, new_width);
	alloc_double_matrix(&aux_g, new_height, new_width);
	alloc_double_matrix(&aux_b, new_height, new_width);
	for (int i = y1; i < y2; i++)						// [y1, y2)
		for (int j = x1; j < x2; j++) {					// [x1, x2)
			sum_r = 0;
			sum_g = 0;
			sum_b = 0;
			if (i != 0 && j != 0 && i != img->height - 1 &&
				j != img->width - 1) {
				for (int k = 0; k < 3; k++)
					for (int l = 0; l < 3; l++) {
						sum_r = sum_r + img->mat_r[i + k - 1][j + l - 1] *
								blur[k][l];
						sum_g = sum_g + img->mat_g[i + k - 1][j + l - 1] *
								blur[k][l];
						sum_b = sum_b + img->mat_b[i + k - 1][j + l - 1] *
								blur[k][l];
					}
				aux_r[i - y1][j - x1] = sum_r;
				aux_g[i - y1][j - x1] = sum_g;
				aux_b[i - y1][j - x1] = sum_b;
			} else {
			// The "round" function is used to get the nearest int value
				aux_r[i - y1][j - x1] = round(img->mat_r[i][j]);
				aux_g[i - y1][j - x1] = round(img->mat_g[i][j]);
				aux_b[i - y1][j - x1] = round(img->mat_b[i][j]);
			}
		}
	for (int i = y1; i < y2; i++)
		for (int j = x1; j < x2; j++) {
			img->mat_r[i][j] = (int)aux_r[i - y1][j - x1];
			img->mat_g[i][j] = (int)aux_g[i - y1][j - x1];
			img->mat_b[i][j] = (int)aux_b[i - y1][j - x1];
		}
	free_double_matrix(aux_r, new_height);
	free_double_matrix(aux_g, new_height);
	free_double_matrix(aux_b, new_height);
}

// Function for applying the "GAUSSIAN BLUR" filter
void apply_filter_gauss(image *img)
{
	int x1, x2, y1, y2, new_height, new_width;
	double sum_r = 0, sum_g = 0, sum_b = 0;
	double gauss[3][3] = {{1.0 / 16.0, 2.0 / 16.0, 1.0 / 16.0},
						{2.0 / 16.0, 4.0 / 16.0, 2.0 / 16.0},
						{1.0 / 16.0, 2.0 / 16.0, 1.0 / 16.0}};
	if (check_select(img) == 0) {
		x1 = 0;
		y1 = 0;
		x2 = img->width;
		y2 = img->height;
	} else {
		coords(img, &x1, &y1, &x2, &y2);
	}
	new_height = y2 - y1;
	new_width = x2 - x1;
	double **aux_r, **aux_g, **aux_b;
	alloc_double_matrix(&aux_r, new_height, new_width);
	alloc_double_matrix(&aux_g, new_height, new_width);
	alloc_double_matrix(&aux_b, new_height, new_width);
	for (int i = y1; i < y2; i++)						// [y1, y2)
		for (int j = x1; j < x2; j++) {					// [x1, x2)
			sum_r = 0;
			sum_g = 0;
			sum_b = 0;
			if (i != 0 && j != 0 && i != img->height - 1 &&
				j != img->width - 1) {
				for (int k = 0; k < 3; k++)
					for (int l = 0; l < 3; l++) {
						sum_r = sum_r + img->mat_r[i + k - 1][j + l - 1] *
								gauss[k][l];
						sum_g = sum_g + img->mat_g[i + k - 1][j + l - 1] *
								gauss[k][l];
						sum_b = sum_b + img->mat_b[i + k - 1][j + l - 1] *
								gauss[k][l];
					}
				aux_r[i - y1][j - x1] = sum_r;
				aux_g[i - y1][j - x1] = sum_g;
				aux_b[i - y1][j - x1] = sum_b;
			} else {
				aux_r[i - y1][j - x1] = img->mat_r[i][j];
				aux_g[i - y1][j - x1] = img->mat_g[i][j];
				aux_b[i - y1][j - x1] = img->mat_b[i][j];
			}
		}
	for (int i = y1; i < y2; i++)
		for (int j = x1; j < x2; j++) {
		// The "round" function is used to get the nearest int value
			img->mat_r[i][j] = round(aux_r[i - y1][j - x1]);
			img->mat_g[i][j] = round(aux_g[i - y1][j - x1]);
			img->mat_b[i][j] = round(aux_b[i - y1][j - x1]);
		}
	free_double_matrix(aux_r, new_height);
	free_double_matrix(aux_g, new_height);
	free_double_matrix(aux_b, new_height);
}

// Calling the right function for applying the efect
void apply_filter(image *img, char filter[50])
{
	if (strcmp(filter, "EDGE") == 0)
		apply_filter_edge(img);
	else if (strcmp(filter, "SHARPEN") == 0)
		apply_filter_sharpen(img);
	else if (strcmp(filter, "BLUR") == 0)
		apply_filter_blur(img);
	else if (strcmp(filter, "GAUSSIAN_BLUR") == 0)
		apply_filter_gauss(img);
}

// Apply the filter to the current image
void apply_to_image(image *img)
{
	if (img->loaded == 0) {
		printf("No image loaded\n");
		char junk[50];
		fgets(junk, 50, stdin);
		return;
	}
	char ch;
	scanf("%c", &ch);
	if (ch == '\n') {
		printf("Invalid command\n");
		return;
	}
	// Check if the image is in PMG format
	if (strcmp(img->format, "P2") == 0 || strcmp(img->format, "P5") == 0) {
		printf("Easy, Charlie Chaplin\n");
		char junk[50];
		fgets(junk, 50, stdin);
		return;
	}
	char filter[50];
	scanf("%s", filter);
	if (strcmp(filter, "EDGE") != 0 && strcmp(filter, "SHARPEN") != 0 &&
		strcmp(filter, "BLUR") != 0 && strcmp(filter, "GAUSSIAN_BLUR") != 0) {
		printf("APPLY parameter invalid\n");
		return;
	}
	apply_filter(img, filter);
	printf("APPLY %s done\n", filter);
}

// Calculate and print the image's histogram
void histogram_image(image *img)
{
	if (img->loaded == 0) {
		char junk[50];
		fgets(junk, 50, stdin);
		printf("No image loaded\n");
		return;
	}
	char t[50];
	int vals[5];
	fgets(t, 50, stdin);
	if (check_string(t, vals, 2) != 1) {
		printf("Invalid command\n");
		return;
	}
	if (strcmp(img->format, "P3") == 0 || strcmp(img->format, "P6") == 0) {
		printf("Black and white image needed\n");
		return;
	}
	int max_star, bin;
	max_star = vals[0];
	bin = vals[1];
	if (check_div_2(bin) == 0) {
		printf("Invalid set of parameters\n");
		return;
	}
	int freq[256] = {0}, max = -1, nrofval, new_freq[256] = {0};
	nrofval = 256 / bin;	// nrofval = number of values in an interval
	// Calculating the frequency of every pixel value
	for (int i = 0; i < img->height; i++)
		for (int j = 0; j < img->width; j++)
			freq[img->mat_grey[i][j]]++;
	// Calculating the value of every bin
	for (int i = 0; i < 256; i++)
		new_freq[i / nrofval] = new_freq[i / nrofval] + freq[i];
	// Calculating the max value
	for (int i = 0; i < bin; i++)
		if (new_freq[i] > max)
			max = new_freq[i];
	// Calculating the number of stars + printing the histogram
	for (int i = 0; i < bin; i++) {
		int star;
		star = max_star * new_freq[i] / max;
		printf("%d\t|\t", star);
		for (int j = 0; j < star; j++)
			printf("*");
		printf("\n");
	}
}

// Equalize the current image
void equalize_image(image *img)
{
	if (img->loaded == 0) {
		printf("No image loaded\n");
		return;
	}
	if (strcmp(img->format, "P3") == 0 || strcmp(img->format, "P6") == 0) {
		printf("Black and white image needed\n");
		return;
	}
	double area;
	int pix, freq[256] = {0}, sum;
	area = img->height * img->width * 1.0;
	area = 255.0 / area;
	// Calculating the frequency of every pixel value
	for (int i = 0; i < img->height; i++)
		for (int j = 0; j < img->width; j++) {
			pix = img->mat_grey[i][j];
			freq[pix]++;
	}
	// Calculate the new pixel value
	for (int i = 0; i < img->height; i++)
		for (int j = 0; j < img->width; j++) {
			sum = 0;
			pix = img->mat_grey[i][j];
			for (int k = 0; k <= pix; k++)
				sum = sum + freq[k];
			pix = area * sum;
			pix = round(pix);
			pix = clamp(pix);
			img->mat_grey[i][j] = pix;
	}
	printf("Equalize done\n");
}

// Used when rotating an image
void switch_all(image *img)
{
	switch_int(&img->height, &img->width);
	if (img->x1 != -1) {
		switch_int(&img->x1, &img->y1);
		switch_int(&img->x2, &img->y2);
	}
}

void rotate_90(image *img, int **mat)
{
	int x1, x2, y1, y2, N;	// N = height = width
	coords(img, &x1, &y1, &x2, &y2);
	N = y2 - y1;
	int **aux;
	alloc_int_matrix(&aux, N, N);
	for (int i = y1; i < y2; i++)
		for (int j = x1; j < x2; j++)
			aux[i - y1][j - x1] = mat[i][j];
	for (int i = 0; i < N; i++) {
		for (int j = i + 1; j < N; j++) {
			// Swap mat[i][j] with mat[j][i]
			int temp = aux[i][j];
			aux[i][j] = aux[j][i];
			aux[j][i] = temp;
		}
	}
    // Reverse the columns
	for (int i = 0; i < N; i++) {
		for (int j = 0; j < N / 2; j++) {
			// Swap mat[i][j] with mat[i][N-j-1]
			int temp = aux[i][j];
			aux[i][j] = aux[i][N - j - 1];
			aux[i][N - j - 1] = temp;
		}
	}
	for (int i = 0; i < N; i++)
		for (int j = 0; j < N; j++)
			mat[i + y1][j + x1] = aux[i][j];
	free_int_matrix(aux, N);
}

void rotate_180(image *img, int **mat)
{
	int x1, x2, y1, y2, N;	// N = height = width
	coords(img, &x1, &y1, &x2, &y2);
	N = y2 - y1;
	int **aux1, **aux2;
	alloc_int_matrix(&aux1, N, N);
	alloc_int_matrix(&aux2, N, N);
	for (int i = y1; i < y2; i++)
		for (int j = x1; j < x2; j++)
			aux1[i - y1][j - x1] = mat[i][j];
	for (int i = N - 1; i >= 0; i--)
		for (int j = N - 1; j >= 0; j--)
			aux2[N - i - 1][N - j - 1] = aux1[i][j];
	for (int i = 0; i < N; i++)
		for (int j = 0; j < N; j++)
			mat[i + y1][j + x1] = aux2[i][j];
	free_int_matrix(aux1, N);
	free_int_matrix(aux2, N);
}

void rotate_270(image *img, int **mat)
{
	int x1, x2, y1, y2, N;	// N = height = width
	coords(img, &x1, &y1, &x2, &y2);
	N = y2 - y1;
	int **aux;
	alloc_int_matrix(&aux, N, N);
	for (int i = y1; i < y2; i++)
		for (int j = x1; j < x2; j++)
			aux[i - y1][j - x1] = mat[i][j];
	for (int i = 0; i < N; i++) {
		for (int j = i + 1; j < N; j++) {
			// Swap mat[i][j] with mat[j][i]
			int temp = aux[i][j];
			aux[i][j] = aux[j][i];
			aux[j][i] = temp;
		}
	}
    // Reverse the rows
	for (int i = 0; i < N / 2; i++) {
		for (int j = 0; j < N; j++) {
			// Swap mat[i][j] with mat[N-i-1][j]
			int temp = aux[i][j];
			aux[i][j] = aux[N - i - 1][j];
			aux[N - i - 1][j] = temp;
		}
	}
	for (int i = 0; i < N; i++)
		for (int j = 0; j < N; j++)
			mat[i + y1][j + x1] = aux[i][j];
	free_int_matrix(aux, N);
}

void rotate_whole_90(image *img, int ***mat)
{
	int **aux;
	alloc_int_matrix(&aux, img->width, img->height);
	for (int j = 0; j < img->width; j++)
		for (int i = img->height - 1; i >= 0; i--)
			aux[j][img->height - i - 1] = (*mat)[i][j];
	free_int_matrix((*mat), img->height);
	(*mat) = aux;
}

void rotate_whole_180(image *img, int ***mat)
{
	int **aux;
	alloc_int_matrix(&aux, img->height, img->width);
	for (int i = img->height - 1; i >= 0; i--)
		for (int j = img->width - 1; j >= 0; j--)
			aux[img->height - i - 1][img->width - j - 1] = (*mat)[i][j];
	for (int i = 0; i < img->height; i++)
		for (int j = 0; j < img->width; j++)
			(*mat)[i][j] = aux[i][j];
	free_int_matrix(aux, img->height);
}

void rotate_whole_270(image *img, int ***mat)
{
	int **aux;
	alloc_int_matrix(&aux, img->width, img->height);
	for (int j = img->width - 1; j >= 0; j--)
		for (int i = 0; i < img->height; i++)
			aux[img->width - j - 1][i] = (*mat)[i][j];
	free_int_matrix((*mat), img->height);
	(*mat) = aux;
}

// Rotate the selection/the image
void rotate_image(image *img)
{
	if (img->loaded == 0) {
		char junk[50];
		fgets(junk, 50, stdin);
		printf("No image loaded\n");
		return;
	}
	int angle;
	scanf("%d", &angle);
	if (abs(angle) % 90 != 0 || angle > 360 || angle < -360) {
		printf("Unsupported rotation angle\n");
		return;
	}
	if ((img->x1 != -1) && ((img->x2 - img->x1) != (img->y2 - img->y1)) &&
		check_select(img) == 2) {
		printf("The selection must be square\n");
		return;
	}
	if (abs(angle) == 360 || angle == 0) {
		printf("Rotated %d\n", angle);
		return;
	}
	if (strcmp(img->format, "P2") == 0 || strcmp(img->format, "P5") == 0) {
		if (check_select(img) == 2) {			// a selection was made
			if (angle == 270 || angle == -90)
				rotate_270(img, img->mat_grey);
			else if (angle == 180 || angle == -180)
				rotate_180(img, img->mat_grey);
			else if (angle == 90 || angle == -270)
				rotate_90(img, img->mat_grey);
			printf("Rotated %d\n", angle);
		} else {					// the whole image needs to be rotated
			if (angle == 270 || angle == -90) {
				rotate_whole_270(img, &img->mat_grey);
				switch_all(img);
			} else if (angle == 180 || angle == -180) {
				rotate_whole_180(img, &img->mat_grey);
			} else if (angle == 90 || angle == -270) {
				rotate_whole_90(img, &img->mat_grey);
				switch_all(img);
			}
			printf("Rotated %d\n", angle);
			return;
		}
	} else {
		if (check_select(img) == 2) {	// a selection was made
			if (angle == 270 || angle == -90) {
				rotate_270(img, img->mat_r);
				rotate_270(img, img->mat_g);
				rotate_270(img, img->mat_b);
			} else if (angle == 180 || angle == -180) {
				rotate_180(img, img->mat_r);
				rotate_180(img, img->mat_g);
				rotate_180(img, img->mat_b);
			} else if (angle == 90 || angle == -270) {
				rotate_90(img, img->mat_r);
				rotate_90(img, img->mat_g);
				rotate_90(img, img->mat_b);
			}
			printf("Rotated %d\n", angle);
		} else {				// the whole image needs to be rotated
			if (angle == 270 || angle == -90) {
				rotate_whole_270(img, &img->mat_r);
				rotate_whole_270(img, &img->mat_g);
				rotate_whole_270(img, &img->mat_b);
				switch_all(img);
			} else if (angle == 180 || angle == -180) {
				rotate_whole_180(img, &img->mat_r);
				rotate_whole_180(img, &img->mat_g);
				rotate_whole_180(img, &img->mat_b);
			} else if (angle == 90 || angle == -270) {
				rotate_whole_90(img, &img->mat_r);
				rotate_whole_90(img, &img->mat_g);
				rotate_whole_90(img, &img->mat_b);
				switch_all(img);
			}
			printf("Rotated %d\n", angle);
			return;
		}
	}
}

int main(void)
{
	char command[50], filename[50];
	image img = {.loaded = 0, .x1 = -1, .y1 = -1};
	int ok = 1;
	while (ok) {
		scanf("%s", command);
		if (strcmp(command, "LOAD") == 0) {
			scanf("%s", filename);
			load_image(filename, &img);
		} else if (strcmp(command, "SAVE") == 0) {
			save_image(&img);
		} else if (strcmp(command, "SELECT") == 0) {
			select_image(&img);
		} else if (strcmp(command, "CROP") == 0) {
			crop_image(&img);
		} else if (strcmp(command, "APPLY") == 0) {
			apply_to_image(&img);
		} else if (strcmp(command, "EQUALIZE") == 0) {
			equalize_image(&img);
		} else if (strcmp(command, "HISTOGRAM") == 0) {
			histogram_image(&img);
		} else if (strcmp(command, "ROTATE") == 0) {
			rotate_image(&img);
		} else if (strcmp(command, "EXIT") == 0) {
			if (img.loaded == 1)
				free_image(&img);
			else
				printf("No image loaded\n");
			ok = 0;
		} else {
			printf("Invalid command\n");
			char junk[50];
			fgets(junk, 50, stdin);
		}
	}
	return 0;
}
