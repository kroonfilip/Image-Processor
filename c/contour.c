#include "contour.h"
#include "image_ops.h"
#include "stb_image.h"
#include "stb_image_write.h"
#include "types.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

Contour trace_contour(unsigned char *img, int start_x, int start_y, int width,
                      int height, unsigned char *visited) {
  Contour c;
  c.count = 0;
  int capacity = 1000;
  c.points = malloc(sizeof(Point) * capacity);

  int current_x = start_x;
  int current_y = start_y;
  int start_direction = 0;
}
