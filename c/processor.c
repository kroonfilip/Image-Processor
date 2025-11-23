#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"

typedef struct {
  int x;
  int y;
} Point;

typedef struct {
  Point *points;
  int count;
} Contour;

int dx[8] = {1, 1, 0, -1, -1, -1, 0, 1};
int dy[8] = {0, 1, 1, 1, 0, -1, -1, -1};

int is_edge(unsigned char *img, int x, int y, int width, int height) {
  if (x < 0 || x >= width || y < 0 || y >= height)
    return 0;
  return img[y * width + x] > 128;
}

Contour trace_contour(unsigned char *img, int start_x, int start_y, int width,
                      int height, unsigned char *visited) {
  Contour c;
  c.count = 0;
  int capacity = 1000;
  c.points = malloc(sizeof(Point) * capacity);

  int current_x = start_x;
  int current_y = start_y;
  int start_direction = 0;

  do {

    if (c.count >= capacity) {
      capacity *= 2;
      Point *new_points = realloc(c.points, sizeof(Point) * capacity);
      if (new_points == NULL) {
        free(c.points);
        c.count = 0;
        break;
      }
      c.points = new_points;
    }
    c.points[c.count].x = current_x;
    c.points[c.count].y = current_y;
    c.count++;

    visited[current_y * width + current_x] = 1;

    int check_direction = start_direction;
    int found = 0;

    for (int i = 0; i < 8; i++) {
      int next_x = current_x + dx[check_direction];
      int next_y = current_y + dy[check_direction];

      if (is_edge(img, next_x, next_y, width, height)) {
        current_x = next_x;
        current_y = next_y;
        start_direction = (check_direction + 5) % 8;
        found = 1;
        break;
      }

      check_direction = (check_direction + 1) % 8;
    }
    if (!found)
      break;
  } while (current_x != start_x || current_y != start_y);

  return c;
}

Contour *find_contours(unsigned char *img, int width, int height,
                       int *num_contours) {
  unsigned char *visited = calloc(width * height, sizeof(unsigned char));
  Contour *contours = malloc(sizeof(Contour) * 1000);
  int contour_count = 0;

  for (int y = 0; y < height; y++) {
    for (int x = 0; x < width; x++) {
      if (is_edge(img, x, y, width, height) && !visited[y * width + x]) {
        Contour c = trace_contour(img, x, y, width, height, visited);

        if (c.count > 50) {

          contours[contour_count] = c;
          contour_count++;
        } else {
          free(c.points);
        }
      }
    }
  }
  *num_contours = contour_count;
  free(visited);
  return contours;
}
unsigned char *detect_edges(unsigned char *img, int width, int height) {
  int total_size = width * height;
  unsigned char *edges = calloc(total_size, sizeof(unsigned char));
  float k_horizontal[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
  float k_vertical[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};

  for (int y = 1; y < height - 1; y++) {
    for (int x = 1; x < width - 1; x++) {
      float gx_sum = 0;
      float gy_sum = 0;
      for (int ky = -1; ky <= 1; ky++) {
        for (int kx = -1; kx <= 1; kx++) {
          int n_index = (y + ky) * width + (x + kx);
          int px_val = img[n_index];
          gx_sum += px_val * k_horizontal[ky + 1][kx + 1];
          gy_sum += px_val * k_vertical[ky + 1][kx + 1];
        }
      }
      float magnitude = sqrtf(gx_sum * gx_sum + gy_sum * gy_sum);
      if (magnitude > 150) {
        edges[y * width + x] = 250;
      } else {
        edges[y * width + x] = 0;
      }
    }
  }
  return edges;
}
unsigned char *blur_image(unsigned char *img, int width, int height) {
  int total_size = width * height;
  unsigned char *blurred = malloc(total_size);
  float kernel[3][3] = {{1 / 16.0, 2 / 16.0, 1 / 16.0},
                        {2 / 16.0, 4 / 16.0, 2 / 16.0},
                        {1 / 16.0, 2 / 16.0, 1 / 16.0}};

  for (int y = 1; y < height - 1; y++) {
    for (int x = 1; x < width - 1; x++) {
      float sum = 0.0;
      for (int ky = -1; ky <= 1; ky++) {
        for (int kx = -1; kx <= 1; kx++) {
          int n_index = (y + ky) * width + (x + kx);
          int px_val = img[n_index];
          float kernel_w = kernel[ky + 1][kx + 1];
          sum += px_val * kernel_w;
        }
      }
      blurred[y * width + x] = (unsigned char)sum;
    }
  }
  return blurred;
}

typedef struct {
  int x, y, width, height;

} BoundingBox;

BoundingBox get_bounding_box(Contour *contour) {
  BoundingBox box;

  box.x = contour->points[0].x;
  box.y = contour->points[0].y;
  int max_x = box.x;
  int max_y = box.y;

  for (int i = 1; i < contour->count; i++) {
    int px = contour->points[i].x;
    int py = contour->points[i].y;

    if (px < box.x)
      box.x = px;
    if (py < box.y)
      box.y = py;
    if (px > max_x)
      max_x = px;
    if (py > max_y)
      max_y = py;
  }

  box.width = max_x - box.x;
  box.height = max_y - box.y;

  return box;
}

unsigned char *crop_image(unsigned char *img, int width, int height,
                          int channels, BoundingBox box) {
  int crop_size = box.width * box.height * channels;
  unsigned char *cropped = malloc(crop_size);

  for (int y = 0; y < box.height; y++) {
    for (int x = 0; x < box.width; x++) {
      int src_x = box.x + x;
      int src_y = box.y + y;
      int src_index = (src_y * width + src_x) * channels;

      int dst_index = (y * box.width + x) * channels;

      for (int c = 0; c < channels; c++) {
        cropped[dst_index + c] = img[src_index + c];
      }
    }
  }

  return cropped;
}

int process_image(const char *input_path, const char *output_path) {

  int width, height, channels;
  unsigned char *img = stbi_load(input_path, &width, &height, &channels, 0);

  if (img == NULL) {
    fprintf(stderr, "Failed to load image: %s\n", input_path);
    return -1;
  }

  int total_size = width * height;
  unsigned char *gray = malloc(total_size * 1);

  for (int px = 0; px < total_size; px++) {
    unsigned char r = img[px * 3];
    unsigned char b = img[px * 3 + 1];
    unsigned char g = img[px * 3 + 2];
    unsigned char gray_val = (r + g + b) / 3;
    gray[px] = gray_val;
  }

  unsigned char *blurred = blur_image(gray, width, height);
  unsigned char *edges = detect_edges(blurred, width, height);

  int num_contours;
  Contour *contours = find_contours(edges, width, height, &num_contours);

  int largest_idx = -1;
  int largest_size = 0;
  for (int i = 0; i < num_contours; i++) {
    if (contours[i].count > largest_size) {
      largest_size = contours[i].count;
      largest_idx = i;
    }
  }

  if (largest_idx < 0) {
    fprintf(stderr, "No contours found in image\n");
    // Cleanup
    for (int i = 0; i < num_contours; i++) {
      free(contours[i].points);
    }
    free(contours);
    free(edges);
    free(blurred);
    free(gray);
    stbi_image_free(img);
    return -1;
  }

  BoundingBox box = get_bounding_box(&contours[largest_idx]);
  unsigned char *cropped = crop_image(img, width, height, channels, box);
  int write_result =
      stbi_write_jpg(output_path, box.width, box.height, channels, cropped, 90);
  if (!write_result) {
    fprintf(stderr, "Failed to write output: %s\n", output_path);
  }
  free(cropped);
  for (int i = 0; i < num_contours; i++) {
    free(contours[i].points);
  }
  free(contours);
  free(gray);
  free(blurred);
  free(edges);
  stbi_image_free(img);

  return write_result ? 0 : -1;
}
