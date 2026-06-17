#include <math.h>
#include <stdio.h>

#define IMAGE_HEIGHT 1080
#define IMAGE_WIDTH 1920
#define SEGMENTS 500 // Увеличено для плавности толстой линии

struct point_f { float x_; float y_; };
struct color { float r_, g_, b_; };
struct cube_bezier_curve { struct color curve_color_; struct point_f point_[4]; };

struct point_f get_bezier_point(float t, const struct cube_bezier_curve *curve) {
    float a = 1.0f - t;
    float a2 = a * a;
    float a3 = a2 * a;
    float t2 = t * t;
    float t3 = t2 * t;

    struct point_f point;
    point.x_ = a3 * curve->point_[0].x_ + 3 * a2 * t * curve->point_[1].x_ + 
               3 * a * t2 * curve->point_[2].x_ + t3 * curve->point_[3].x_;
    point.y_ = a3 * curve->point_[0].y_ + 3 * a2 * t * curve->point_[1].y_ + 
               3 * a * t2 * curve->point_[2].y_ + t3 * curve->point_[3].y_;
    return point;
}

float distance_sq(const struct point_f *p1, const struct point_f *p2) {
    float dx = p1->x_ - p2->x_;
    float dy = p1->y_ - p2->y_;
    return dx * dx + dy * dy;
}

struct color get_color(const struct point_f *point, const struct point_f segments_pts[], 
                        const struct color *curve_clr, int count) {
    float min_dist_sq = 1e10f;
    for (int i = 0; i < count; ++i) {
        float d2 = distance_sq(point, &segments_pts[i]);
        if (d2 < min_dist_sq) min_dist_sq = d2;
    }
    
    float dist = sqrtf(min_dist_sq);
    struct color background = {0.95f, 0.92f, 0.88f};
    
    // Параметры толщины
    float sigma = 0.05f; 
    float weight = expf(-dist * dist / (2.0f * sigma * sigma));
    
    if (weight < 0.001f) return background;

    struct color pixel_color = {
        background.r_ * (1.0f - weight) + curve_clr->r_ * weight, 
        background.g_ * (1.0f - weight) + curve_clr->g_ * weight, 
        background.b_ * (1.0f - weight) + curve_clr->b_ * weight
    };
    return pixel_color;
}

int main() {
    FILE *file = fopen("output.ppm", "wb");
    if (!file) return 1;

    struct point_f bezier_curve_point_segments[SEGMENTS];

    // Координаты: P0(0,0) - верхний левый, P3(1,1) - нижний правый
    struct cube_bezier_curve curve = {
        {1.0f, 0.0f, 0.0f}, // Красный
        {
            {0.0f, 0.0f},   // P0: Top-Left
            {0.8f, 0.0f},   // P1: Control 1
            {0.2f, 1.0f},   // P2: Control 2
            {1.0f, 1.0f}    // P3: Bottom-Right
        }
    };
    
    for (int i = 0; i < SEGMENTS; ++i) {
        bezier_curve_point_segments[i] = get_bezier_point((float)i / (SEGMENTS - 1), &curve);
    }

    fprintf(file, "P3\n%d %d\n255\n", IMAGE_WIDTH, IMAGE_HEIGHT);
    
    for (int j = 0; j < IMAGE_HEIGHT; ++j) {
        for (int i = 0; i < IMAGE_WIDTH; ++i) {
            struct point_f current_p = { (float)i / IMAGE_WIDTH, (float)j / IMAGE_HEIGHT };
            struct color clr = get_color(&current_p, bezier_curve_point_segments, &curve.curve_color_, SEGMENTS);
            
            fprintf(file, "%d %d %d ", (int)(clr.r_ * 255), (int)(clr.g_ * 255), (int)(clr.b_ * 255));
        }
        fprintf(file, "\n");
    }
    
    fclose(file);
    return 0;
}