#ifndef CAMERA_H
#define CAMERA_H

#include "hittable.h"
#include "material.h"

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

class camera
{
public:
    double aspect_ratio = 1.0;
    int image_width = 100;
    int sample_per_pixel = 10; // Count of random samples for each pixel
    int max_depth = 10;

    double vfov = 90;                   // Vertical FOV
    point3 look_from = point3(0, 0, 0); // Point the camera is looking from
    point3 look_at = point3(0, 0, -1);  // Point the camera is looking at
    vec3 vup = vec3(0, 1, 0);           // Camera-Relative "up" direction

    double defocus_angle = 0; // Variation angle of rays through each pixel
    double focus_dist = 10;   // Distance from camera look_from point to plane of perfect focus

    void
    render(const hittable &world)
    {
        initialize();
        int size = image_width * image_height;
        color_storage.resize(size);

        rows_done = 0;

        std::vector<std::thread> thread_pool;

        std::cout << "P3\n"
                  << image_width << ' ' << image_height << "\n255\n";

        for (int i = 0; i < image_height; i++)
        {

            thread_pool.push_back(std::thread(&camera::scan_width, this, i, std::cref(world)));
        }

        while (rows_done < image_height)
        {
            std::clog << "\rScanlines remaining: " << (image_height - rows_done) << ' ' << std::flush;
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        std::clog << "\rScanlines remaining: 0" << std::flush;

        for (auto &th : thread_pool)
        {
            th.join();
        }

        for (int n = 0; n < size; n++)
        {
            write_color(std::cout, color_storage[n]);
        }

        std::clog << "\nDone.       \n";
    }

    void scan_width(int i, const hittable &world)
    {
        for (int j = 0; j < image_width; j++)
        {
            color pixel_color(0, 0, 0);
            for (int sample = 0; sample < sample_per_pixel; sample++)
            {
                ray r = get_ray(j, i);
                pixel_color += ray_color(r, max_depth, world);
            }

            color_storage[(i * image_width) + j] = pixel_samples_scale * pixel_color;
        }
        rows_done++;
    }

private:
    int image_height;
    double pixel_samples_scale; // Color scale factor for a sum of pixel samples
    point3 camera_center;
    point3 pixel00_loc;
    vec3 pixel_delta_u;
    vec3 pixel_delta_v;
    vec3 u, v, w; // Camera frame basis vec3
    vec3 defocus_disk_u;
    vec3 defocus_disk_v;
    std::vector<color> color_storage;
    std::atomic<int> rows_done{0};

    void initialize()
    {
        // Calculate image height, while enforce 1 minimum
        image_height = int(image_width / aspect_ratio);
        image_height = (image_height < 1) ? 1 : image_height;

        pixel_samples_scale = 1.0 / sample_per_pixel;

        camera_center = look_from;

        // Calculate viewport dimension
        auto theta = degrees_to_radians(vfov);
        auto h = std::tan(theta / 2);
        auto viewport_height = 2 * h * focus_dist;
        auto viewport_width = viewport_height * (double(image_width) / image_height);

        // Calculate the u, v, w unit basis vectors for the camera coordinate frame.
        w = unit_vector(look_from - look_at);
        u = unit_vector(cross(vup, w));
        v = cross(w, u);

        // Calculate vectors across the horizontal and down the vertical viewport edges
        auto viewport_u = viewport_width * u;
        auto viewport_v = viewport_height * -v;

        // Calculate horizontal & vertical delta vectors from pixel to pixel
        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;

        // Calculate the local of the upper left pixel
        auto viewport_upper_left = camera_center - (focus_dist * w) - (viewport_u / 2) - (viewport_v / 2);
        pixel00_loc = viewport_upper_left + (0.5 * (pixel_delta_u + pixel_delta_v));

        // Calculate the camera defocus disk basis vectors
        auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
        defocus_disk_u = u * defocus_radius;
        defocus_disk_v = v * defocus_radius;
    }

    ray get_ray(int i, int j)
    {
        // Construct a camera ray originating from the defocus disk and directed at a randomly
        // sampled point around the pixel location i, j

        auto offset = sample_square();
        auto pixel_sample = pixel00_loc + ((i + offset.x()) * pixel_delta_u) + ((j + offset.y()) * pixel_delta_v);

        auto ray_origin = (defocus_angle <= 0) ? camera_center : defocus_disk_sample();
        auto ray_direction = pixel_sample - ray_origin;

        return ray(ray_origin, ray_direction);
    }

    vec3 sample_square() const
    {
        return vec3(random_double() - 0.5, random_double() - 0.5, 0);
    }

    point3 defocus_disk_sample() const
    {
        // Return a random point in the camera defocus disk
        auto p = random_in_unit_disk();
        return camera_center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
    }

    color ray_color(const ray &r, int depth, const hittable &world) const
    {
        if (depth <= 0)
            return color(0, 0, 0);

        hit_record rec;

        if (world.hit(r, interval(0.001, infinity), rec))
        {
            ray scattered;
            color attenuation;

            if (rec.mat->scatter(r, rec, attenuation, scattered))
                return attenuation * ray_color(scattered, depth - 1, world);
            return color(0, 0, 0);
        }

        vec3 unit_direction = unit_vector(r.direction());
        auto a = 0.5 * (unit_direction.y() + 1.0);

        // Blue color background
        return (1.0 - a) * color(1.0, 1.0, 1.0) + a * color(0.5, 0.7, 1.0);
    }
};

#endif