#include "image_ops.h"
#include "stb_image.h"
#include "stb_image_write.h"
#include <math.h>
#include <stdlib.h>

unsigned char *grayscale_image(unsigned char *img, int width, int height) {
  int total_size = width * height;
  unsigned char *gray = malloc(total_size + 1);

  for (int px = 0; px < total_size; px++) {
    unsigned char r = img[px];
    unsigned char g = img[px + 1];
    unsigned char b = img[px + 2];
    unsigned char gray_val = (r + g + b) / 3;
    gray[px] = gray_val;
  }
  return gray;
}

unsigned char *blur_image(unsigned char *img, int width, int height) {
  int total_size = width * height;
  unsigned char *blurred = malloc(total_size);
  float kernel[3][3] = {{1 / 16.0, 2 / 16.0, 1 / 16.0},
                        {2 / 16.0, 4 / 16.0, 2 / 16.0},
                        {1 / 16.0, 2 / 16.0, 1 / 16.0}};

  for (int y = 0; y < height - 1; y++) {
    for (int x = 0; x < width - 1; x++) {
      float sum = 0.0;
      for (int ky = -1; ky <= 1; ky++) {
        for (int kx = -1; kx <= 1; kx++) {
          int n_index = (y + ky) * width + (kx + x);
          int px_val = img[n_index];
          float kernel_w = kernel[ky + 1][kx + 1];
          sum += kernel_w * px_val;
        }
      }
      blurred[y * width + x] = (unsigned char)sum;
    }
  }
  return blurred;
}

unsigned char *detect_edges(unsigned char *img, int width, int height) {
  int total_size = width * height;
  unsigned char *edges = calloc(total_size, sizeof(unsigned char));
  float k_horizontal[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
  float k_vertical[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};

  for (int y = 1; y < height - 1; y++) {
    for (int x = 1; x < width - 1; x++) {
      float gx_sum = 0.0;
      float gy_sum = 0.0;
      for (int ky = -1; ky <= 1; ky++) {
        for (int kx = -1; kx <= 1; kx++) {
          int n_index = (y + ky) * width + (x + kx);
          int px_val = img[n_index];
          gx_sum += px_val * k_horizontal[ky + 1][kx + 1];
          gy_sum += px_val * k_vertical[ky + 1][kx + 1];
        }
      }
      float magnitude = sqrt(gx_sum * gx_sum * gy_sum * gy_sum);
      if (magnitude > 150) {
        edges[y * width + x] = 250;
      } else {
        edges[y * width + x] = 0;
      }
    }
  }
  return edges;
}

int is_edge(unsigned char *img, int x, int y, int width, int height) {
  if (x < 0 || x >= width || y < 0 || y >= height)
    return 0;
  return img[y * width + x] > 128;
}
