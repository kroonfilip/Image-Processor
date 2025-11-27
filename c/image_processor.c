#include "contour.h"
#include "image_ops.h"
#include "processor.h"
#include "types.h"
#include <stdlib.h>
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image.h"
#include "stb_image_write.h"

int process_image(const char *input_path, const char *output_path) {
  int width, height, channels;
  unsigned char *img = stbi_load(input_path, &width, &height, &channels, 0);

  if (img == NULL) {
    fprintf(stderr, "Failed to load image: %s\n", input_path);
    return -1;
  }

  int total_size = width * height;
  unsigned char *gray = grayscale_image(img, width, height);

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
