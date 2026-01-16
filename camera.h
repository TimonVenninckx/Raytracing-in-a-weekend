#pragma once


#include "hittable.h"
#include "material.h"

class camera {
public:

    double aspectRatio{ 1.0 };
    int image_width{ 100 };
    int samples_per_pixel = 10;
    int max_depth = 10;

    void render(const hittable& world) {
        initialize();
    
        std::cout << "P3\n" << image_width << ' ' << image_height << "\n255\n";

        for (int y{ 0 }; y < image_height; y++) {
            std::clog << "\rScalines remaining: " << image_height - y << ' ' << std::flush;
            for (int x{ 0 }; x < image_width; x++) {
                color pixel_color{ 0,0,0 };

                for (int sample{ 0 }; sample < samples_per_pixel; sample++) {
                    ray r = get_ray(x, y);
                    pixel_color += ray_color(r,max_depth, world);
                }
                
                write_color(std::cout, pixel_color * pixel_samples_scale);
            }
        }
        std::clog << "\rDone.         \n";
    }

private:
    int image_height;
    double pixel_samples_scale;
    point3 center;
    point3 pixel00_loc;
    vec3 pixel_delta_u;
    vec3 pixel_delta_v;

    void initialize() {

        // calculate height atleast 1
        image_height = int(image_width / aspectRatio);
        image_height = (image_height < 1) ? 1 : image_height;


        double focal_length = 1.0;
        double viewport_height = 2.0;                 // actual ratio
        double viewport_width = viewport_height * (double(image_width) / image_height);

        pixel_samples_scale = 1.0 / samples_per_pixel;

        center = point3(0, 0, 0);

        // calculate vector across horizontal and vertical viewport edges
        vec3 viewport_u = vec3(viewport_width, 0, 0);
        vec3 viewport_v = vec3(0, -viewport_height, 0);

        // delta between each pixel
        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;

        // uper left pixel
        point3 viewport_upper_left = center
            - vec3(0, 0, focal_length) - viewport_u / 2 - viewport_v / 2;

        pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);
    }

    ray get_ray(int x, int y)const {
        // construct a camera originating from origin directed at random sample
        // point around pixel location x,y
        point3 offset = sample_square();
        point3 pixel_sample = pixel00_loc
                            + ((x + offset.x) * pixel_delta_u)
                            + ((y + offset.y) * pixel_delta_v);

        point3 ray_origin = center;
        vec3 ray_direction = pixel_sample - ray_origin;

        return ray(ray_origin, ray_direction);
    }

    vec3 sample_square() const {
        // return vector of point between [-.5,-.5] - [+.5,+.5];
        return vec3(random_double() - 0.5, random_double() - 0.5, 0);
    }

    color ray_color(const ray& r,int depth, const hittable& world) {
        hit_record rec;
        if (depth <= 0)
            return color(0, 0, 0);

        if (world.hit(r, interval(0.001, infinity), rec)) {
            ray scattered;
            color attenuation;
            if (rec.mat->scatter(r, rec, attenuation, scattered))
                return attenuation * ray_color(scattered, depth - 1, world);

            return color(0, 0, 0);
        }

        vec3 unit_direction = unit_vector(r.direction());
        auto a = 0.5 * (unit_direction.y + 1.0); // 0.0 - 1.0 range
        return (1.0 - a) * color(1.0, 1.0, 1.0) + a * color(0.5, 0.7, 1.0);
    }
};