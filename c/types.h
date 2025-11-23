#ifndef TYPES_H
#define TYPES_H

typedef struct {
  int x;
  int y;

} Point;

typedef struct {
  Point *points;
  int count;
} Contour;

typedef struct {
  int x, y, width, height;
} BoundingBox;

#endif // !TYPES_H
