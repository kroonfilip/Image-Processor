#ifndef IMAGE_OPS_H
#define IMAGE_OPS_H

unsigned char *grayscale_image(unsigned char *img, int width, int height);

unsigned char *blur_image(unsigned char *img, int width, int height);

unsigned char *detect_edges(unsigned char *img, int width, int height);

#endif
