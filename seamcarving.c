#include "seamcarving.h"
#include "c_img.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

void calc_energy(struct rgb_img *im, struct rgb_img **grad) {
    //if high energy, then it's an important pixel which needs to be protected
    int h = im->height;
    int w = im->width;

    create_img(grad, h, w);

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            //ensure that if it's an edge pixel, it gets wrapped to the other side's edge
            int x_left  = (x - 1 + w) % w;
            int x_right = (x + 1) % w;
            int y_up    = (y - 1 + h) % h;
            int y_down  = (y + 1) % h;

            double Rx = (double)get_pixel(im, y, x_right, 0) - get_pixel(im, y, x_left, 0);
            double Gx = (double)get_pixel(im, y, x_right, 1) - get_pixel(im, y, x_left, 1);
            double Bx = (double)get_pixel(im, y, x_right, 2) - get_pixel(im, y, x_left, 2);

            double Ry = (double)get_pixel(im, y_down, x, 0) - get_pixel(im, y_up, x, 0);
            double Gy = (double)get_pixel(im, y_down, x, 1) - get_pixel(im, y_up, x, 1);
            double By = (double)get_pixel(im, y_down, x, 2) - get_pixel(im, y_up, x, 2);

            double delta_x2 = Rx*Rx + Gx*Gx + Bx*Bx;
            double delta_y2 = Ry*Ry + Gy*Gy + By*By;

            uint8_t energy = (uint8_t)(sqrt(delta_x2 + delta_y2) / 10.0);
            set_pixel(*grad, y, x, energy, energy, energy);
        }
    }
}

void dynamic_seam(struct rgb_img *grad, double **cheap_arr) {
    int h = grad->height;
    int w = grad->width;

    *cheap_arr = (double *)malloc(h * w * sizeof(double));

    //row 0's energy cost is just it's own
    for (int x = 0; x < w; x++) {
        (*cheap_arr)[0 * w + x] = (double)get_pixel(grad, 0, x, 0);
    }

    //the below for-loop considers not just the row's own energy, but also the minimal energy from the rows above
    //kinda like memo from last lab
    for (int y = 1; y < h; y++) {
        for (int x = 0; x < w; x++) {
            double energy = (double)get_pixel(grad, y, x, 0);

            double min_above = (*cheap_arr)[(y-1) * w + x]; 

            if (x > 0) {
                double left = (*cheap_arr)[(y-1) * w + (x-1)];
                if (left < min_above) min_above = left;
            }
            if (x < w - 1) {
                double right = (*cheap_arr)[(y-1) * w + (x+1)];
                if (right < min_above) min_above = right;
            }

            (*cheap_arr)[y * w + x] = energy + min_above;
        }
    }
}

void recover_path(double *cheapest, int height, int width, int **path) {
    *path = (int *)malloc(height * sizeof(int));

    int min_x = 0;
    //find the pixel in the bottom row that belongs to the minimal cost path
    double min_val = cheapest[(height - 1) * width + 0];

    for (int x = 1; x < width; x++) {
        double val = cheapest[(height - 1) * width + x];
        if (val < min_val) {
            min_val = val;
            min_x = x;
        }
    }
    (*path)[height - 1] = min_x;

    //go from bottom and check the pixels in the row above which could be the parent
    //pick the one with the least energy cost 
    for (int y = height - 2; y >= 0; y--) {
        int prev_x = (*path)[y + 1];

        int best_x = prev_x;
        double best_val = cheapest[y * width + prev_x];

        if (prev_x > 0) {
            double left = cheapest[y * width + (prev_x - 1)];
            if (left < best_val) {
                best_val = left;
                best_x = prev_x - 1;
            }
        }
        if (prev_x < width - 1) {
            double right = cheapest[y * width + (prev_x + 1)];
            if (right < best_val) {
                best_val = right;
                best_x = prev_x + 1;
            }
        }
        //in the array, the index refers to the pixel's row and the element refers to its column
        (*path)[y] = best_x;
    }
}

void remove_seam(struct rgb_img *src, struct rgb_img **dest, int *path) {
    int h = src->height;
    int w = src->width;

    create_img(dest, h, w - 1); 

    for (int y = 0; y < h; y++) {
        int seam_x = path[y];
        int dest_x = 0;

        for (int x = 0; x < w; x++) {
            //the new image with the seam removed
            if (x == seam_x) {
                continue;
            }
            uint8_t r = get_pixel(src, y, x, 0);
            uint8_t g = get_pixel(src, y, x, 1);
            uint8_t b = get_pixel(src, y, x, 2);
            set_pixel(*dest, y, dest_x, r, g, b);
            dest_x++;
        }
    }
}