#include "contour.h"
#include "types.h"
#include <stdlib.h>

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
