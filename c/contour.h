#ifndef CONTOUR_H
#define CONTOUR_H

#include "types.h"

Contour *find_contours(unsigned char *img, int width, int height,
                       int *num_contours);

BoundingBox get_bounding_box(Contour *contour);

unsigned char *crop_image(unsigned char *img, int width, int height,
                          int channels, BoundingBox box);

Contour trace_contour(unsigned char *img, int start_x, int start_y, int width,
                      int height, unsigned char *visited);
#endif
