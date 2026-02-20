#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define WIDTH  640
#define HEIGHT 480

/* Function to write BMP file header (14 bytes) */
void write_bmp_header(FILE *fp, int file_size)
{
	uint8_t header[14] = {
		'B','M',        // Signature
		0,0,0,0,        // File size
		0,0,0,0,        // Reserved
		54,0,0,0        // Pixel data offset
	};

	header[2] = (uint8_t)(file_size);
	header[3] = (uint8_t)(file_size >> 8);
	header[4] = (uint8_t)(file_size >> 16);
	header[5] = (uint8_t)(file_size >> 24);

	fwrite(header, 1, 14, fp);
}

/* Function to write DIB header (40 bytes) */
void write_dib_header(FILE *fp, int width, int height, int image_size)
{
	uint8_t dib[40] = {0};

	dib[0] = 40;   // DIB header size

	// Width
	dib[4] = (uint8_t)(width);
	dib[5] = (uint8_t)(width >> 8);
	dib[6] = (uint8_t)(width >> 16);
	dib[7] = (uint8_t)(width >> 24);

	// Height
	dib[8]  = (uint8_t)(height);
	dib[9]  = (uint8_t)(height >> 8);
	dib[10] = (uint8_t)(height >> 16);
	dib[11] = (uint8_t)(height >> 24);

	dib[12] = 1;   // Planes
	dib[14] = 24;  // Bits per pixel (24-bit)

	// Image size
	dib[20] = (uint8_t)(image_size);
	dib[21] = (uint8_t)(image_size >> 8);
	dib[22] = (uint8_t)(image_size >> 16);
	dib[23] = (uint8_t)(image_size >> 24);

	fwrite(dib, 1, 40, fp);
}

/* Function to write pixel data */
void write_pixel_data(FILE *fp, int width, int height)
{
	int row_padded = (width * 3 + 3) & (~3);
	uint8_t *row = malloc(row_padded);

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {

			int index = x * 3;

			row[index + 0] = 0;    // Blue
			row[index + 1] = 0;    // Green
			row[index + 2] = 255;  // Red (full red image)
		}

		// Padding
		for (int p = width * 3; p < row_padded; p++)
			row[p] = 0;

		fwrite(row, 1, row_padded, fp);
	}

	free(row);
}

/* Function to create BMP file */
void create_bmp(const char *filename, int width, int height)
{
	FILE *fp = fopen(filename, "wb");
	if (!fp) {
		perror("File creation failed");
		return;
	}

	int row_padded = (width * 3 + 3) & (~3);
	int image_size = row_padded * height;
	int file_size  = 54 + image_size;

	write_bmp_header(fp, file_size);
	write_dib_header(fp, width, height, image_size);
	write_pixel_data(fp, width, height);

	fclose(fp);
	printf("BMP file created successfully: %s\n", filename);
}

/* Main function */
int main()
{
	create_bmp("output.bmp", WIDTH, HEIGHT);
	return 0;
}

