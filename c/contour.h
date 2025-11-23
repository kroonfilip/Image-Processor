#ifndef CONTOUR_H
#define CONTOUR_H

#include "types.h"

Contour *find_contours(unsigned char *img, int width, int height,
                       int *num_contours);

BoundingBox get_bounding_box(Contour *contour);

unsigned char *crop_image(unsigned char *img, int width, int height,
                          int channels, BoundingBox box);

#endif
