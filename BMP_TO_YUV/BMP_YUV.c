#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#pragma pack(push, 1)

typedef struct {
	uint16_t bfType;
	uint32_t bfSize;
	uint16_t bfReserved1;
	uint16_t bfReserved2;
	uint32_t bfOffBits;
} BMPFileHeader;

typedef struct {
	uint32_t biSize;
	int32_t  biWidth;
	int32_t  biHeight;
	uint16_t biPlanes;
	uint16_t biBitCount;
	uint32_t biCompression;
	uint32_t biSizeImage;
	int32_t  biXPelsPerMeter;
	int32_t  biYPelsPerMeter;
	uint32_t biClrUsed;
	uint32_t biClrImportant;
} BMPInfoHeader;

#pragma pack(pop)

/* Clamp helper */
static inline uint8_t clamp(int v)
{
	if (v < 0) return 0;
	if (v > 255) return 255;
	return (uint8_t)v;
}

/* Convert BMP to YUYV */
int bmp_to_yuyv(const char *bmp_file, const char *yuv_file)
{
	FILE *fbmp = fopen(bmp_file, "rb");

	if (!fbmp) {
		perror("File open failed");
		return -1;
	}

	BMPFileHeader file_header;
	BMPInfoHeader info_header;

	fread(&file_header, sizeof(file_header), 1, fbmp);
	fread(&info_header, sizeof(info_header), 1, fbmp);

	if (file_header.bfType != 0x4D42 || info_header.biBitCount != 24) {
		printf("Only 24-bit BMP supported\n");
		return -1;
	}

	int width = info_header.biWidth;
	int height = info_header.biHeight;

	int row_padded = (width * 3 + 3) & (~3);
	uint8_t *row = malloc(row_padded);

	FILE *fyuv = fopen(yuv_file, "wb");
	if (!fyuv) {
		perror("File open failed");
		return -1;
	}
	for (int y = height - 1; y >= 0; y--) {
		fread(row, 1, row_padded, fbmp);

		for (int x = 0; x < width; x += 2) {
			int b0 = row[x * 3 + 0];
			int g0 = row[x * 3 + 1];
			int r0 = row[x * 3 + 2];

			int b1 = row[(x + 1) * 3 + 0];
			int g1 = row[(x + 1) * 3 + 1];
			int r1 = row[(x + 1) * 3 + 2];

			int y0 = clamp(0.299*r0 + 0.587*g0 + 0.114*b0);
			int y1 = clamp(0.299*r1 + 0.587*g1 + 0.114*b1);

			int u  = clamp((-0.169*r0 - 0.331*g0 + 0.500*b0) + 128);
			int v  = clamp(( 0.500*r0 - 0.419*g0 - 0.081*b0) + 128);

			fputc(y0, fyuv);
			fputc(u,  fyuv);
			fputc(y1, fyuv);
			fputc(v,  fyuv);
		}
	}

	free(row);
	fclose(fbmp);
	fclose(fyuv);

	return 0;
}

/* Main */
int main()
{
	if (bmp_to_yuyv("Watermellon.bmp", "output.yuv") == 0)
	printf("BMP converted to YUYV successfully\n");
	return 0;
}

