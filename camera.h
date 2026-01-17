#pragma once


#include "hittable.h"
#include "material.h"

#include <array>

class camera {
public:

    double aspect_ratio{ 1.0 };
    int image_width{ 100 };
    int samples_per_pixel = 10;
    int max_depth = 10;

    double vfov = 90; // vertical view angle
    point3 lookfrom { 0, 0, 0 }; // camera position
    point3 lookat   { 0, 0,-1 }; // point we are looking at
    vec3   vup      { 0, 1, 0 }; // camera up

    double defocus_angle = 0; // variation angle of rays through each pixel
    double focus_dist = 10;   // distance from camera lookfrom to plane of perfect focus


    void render(const hittable& world) {
        initialize();
    
        std::cout << "P3\n" << image_width << ' ' << image_height << "\n255\n";

        std::size_t pixelCount = image_width * image_height;
        std::vector<color> screen(pixelCount);
        
        #pragma omp parallel for collapse(2)
        for (int y{ 0 }; y < image_height; y++) {
            //std::clog << "\rScalines remaining: " << image_height - y << ' ' << std::flush;
            for (int x{ 0 }; x < image_width; x++) {
                color pixel_color{ 0,0,0 };

                for (int sample{ 0 }; sample < samples_per_pixel; sample++) {
                    ray r = get_ray(x, y);
                    pixel_color += ray_color(r,max_depth, world);
                }
                
                screen[y * image_width + x] = pixel_color;
                //write_color(std::cout, pixel_color * pixel_samples_scale);
            }
        }
        std::clog << "\rDone.         \n";

        for (std::size_t i{ 0 }; i < pixelCount; i++) {
            write_color(std::cout, screen[i] * pixel_samples_scale);
        }
    }

private:
    int image_height;
    double pixel_samples_scale;
    point3 center;
    point3 pixel00_loc; // location of pixel [0,0]
    vec3 pixel_delta_u; // offset between pixel X-AXIS
    vec3 pixel_delta_v; // offset between pixel Y-AXIS
    vec3 u, v, w;       // camera basis vectors right-up-intocamera
    vec3 defocus_disk_u;// defocus disk horizontal radius
    vec3 defocus_disk_v;// defocus disk vertical radius

    void initialize() {

        // calculate height atleast 1
        image_height = int(image_width / aspect_ratio);
        image_height = (image_height < 1) ? 1 : image_height;

        pixel_samples_scale = 1.0 / samples_per_pixel;

        center = lookfrom;

        double theta = degrees_to_radians(vfov);
        double h = std::tan(theta / 2);
        double viewport_height = 2 * h * focus_dist;                 // actual ratio
        double viewport_width = viewport_height * (double(image_width) / image_height);

        // calculate basis vectors for camera space
        w = unit_vector(lookfrom - lookat); // ray into camera from point
        u = unit_vector(cross(vup, w));
        v = cross(w, u);


        // calculate vector across horizontal and vertical viewport edges
        vec3 viewport_u = viewport_width * u;
        vec3 viewport_v = viewport_height * -v;

        // delta between each pixel
        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;

        // upper left pixel
        point3 viewport_upper_left = center - (focus_dist * w) - viewport_u / 2 - viewport_v / 2;
        pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);

        // calculate camera defocus disk basis vectors
        auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
        defocus_disk_u = u * defocus_radius;
        defocus_disk_v = v * defocus_radius;
    }

    ray get_ray(int x, int y)const {
        // construct a camera originating from the defocus disk directed at random sample
        // point around pixel location x,y
        point3 offset = sample_square();
        point3 pixel_sample = pixel00_loc
                            + ((x + offset.x) * pixel_delta_u)
                            + ((y + offset.y) * pixel_delta_v);

        point3 ray_origin = defocus_angle <= 0? center : defocus_disk_sample();
        vec3 ray_direction = pixel_sample - ray_origin;

        return ray(ray_origin, ray_direction);
    }

    vec3 sample_square() const {
        // return vector of point between [-.5,-.5] - [+.5,+.5];
        return vec3(random_double() - 0.5, random_double() - 0.5, 0);
    }

    point3 defocus_disk_sample() const {
        // return a random point in the camera defocus disk.
        auto p = random_in_unit_disk();
        return center + (p[0]*defocus_disk_u) + (p[1]*defocus_disk_v);
    }

    color ray_color(const ray& r,int depth, const hittable& world)const {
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